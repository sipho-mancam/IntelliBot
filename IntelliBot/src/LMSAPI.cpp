#include "LMSAPI.h"
#include "HttpClient.h"
#include "LMSRequestBuilder.h"
#include <thread>
#include <iostream>

LMSAPI::LMSAPI(const std::string& baseUrl, const std::string& model)
    : baseUrl_(baseUrl)
    , model_(model)
    , timeout_(120)
    , temperature_(0.7f)
    , maxTokens_(-1)
    , shuttingDown_(false)
{
    httpClient_ = std::make_unique<HttpClient>();
    requestBuilder_ = std::make_unique<LMSRequestBuilder>(model_);
}

LMSAPI::~LMSAPI()
{
    shuttingDown_ = true;
    // Give async threads a moment to finish
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

void LMSAPI::setBaseUrl(const std::string& url)
{
    baseUrl_ = url;
}

void LMSAPI::setModel(const std::string& model)
{
    model_ = model;
    requestBuilder_ = std::make_unique<LMSRequestBuilder>(model_);
}

void LMSAPI::setTimeout(long timeoutSeconds)
{
    timeout_ = timeoutSeconds;
    httpClient_->setTimeout(timeoutSeconds);
}

void LMSAPI::setTemperature(float temp)
{
    temperature_ = temp;
}

void LMSAPI::setMaxTokens(int tokens)
{
    maxTokens_ = tokens;
}

json LMSAPI::prompt(json message)
{
    try
    {
        // Build the request body
        json requestBody = requestBuilder_->buildChatRequest(
            message, temperature_, maxTokens_);

        // Send synchronous request
        return sendRequest(requestBody);
    }
    catch (const std::exception& e)
    {
        json errorResponse;
        errorResponse["error"] = true;
        errorResponse["message"] = e.what();
        return errorResponse;
    }
}

void LMSAPI::promptAsync(json message, std::function<void(json)> callback)
{
    try
    {
        // Build the request body
        json requestBody = requestBuilder_->buildChatRequest(
            message, temperature_, maxTokens_);

        // Launch async worker thread
        std::thread worker(&LMSAPI::asyncWorker, this,
            requestBody, callback);
        worker.detach();
    }
    catch (const std::exception& e)
    {
        json errorResponse;
        errorResponse["error"] = true;
        errorResponse["message"] = e.what();
        callback(errorResponse);
    }
}

json LMSAPI::sendRequest(const json& requestBody)
{
    // Prepare the endpoint URL
    std::string endpoint = baseUrl_ + "/v1/chat/completions";

    // Set headers
    std::map<std::string, std::string> headers;
    headers["Content-Type"] = "application/json";
    headers["Accept"] = "application/json";

    // Convert request body to string
    std::string requestStr = requestBody.dump();

    // Send HTTP POST request
    HttpResponse response = httpClient_->post(endpoint, requestStr, headers);

    // Handle response
    if (!response.success)
    {
        json errorResponse;
        errorResponse["error"] = true;
        errorResponse["message"] = response.error.empty() ?
            "HTTP request failed" : response.error;
        errorResponse["status_code"] = response.statusCode;
        return errorResponse;
    }

    // Parse the response
    try
    {
        return requestBuilder_->parseResponse(response.body);
    }
    catch (const std::exception& e)
    {
        json errorResponse;
        errorResponse["error"] = true;
        errorResponse["message"] = std::string("Failed to parse response: ") + e.what();
        errorResponse["raw_response"] = response.body;
        return errorResponse;
    }
}

void LMSAPI::asyncWorker(json requestBody, std::function<void(json)> callback)
{
    if (shuttingDown_)
        return;

    try
    {
        json response = sendRequest(requestBody);
        if (!shuttingDown_ && callback)
        {
			response["rId"] = requestBody.contains("rId") ? requestBody["rId"] : nullptr;
			response["count"] = requestBody.contains("count") ? requestBody["count"] : nullptr;
			response["message_id"] = requestBody.contains("rId") && requestBody.contains("count") ? requestBody["rId"].get<std::string>() + "_" + std::to_string(requestBody["count"].get<int>()) : std::to_string(std::rand());
            callback(response);
        }
    }
    catch (const std::exception& e)
    {
        if (!shuttingDown_ && callback)
        {
            json errorResponse;
            errorResponse["error"] = true;
            errorResponse["message"] = e.what();
            callback(errorResponse);
        }
    }
}