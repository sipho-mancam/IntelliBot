#include "LMSRequestBuilder.h"
#include <stdexcept>

LMSRequestBuilder::LMSRequestBuilder(const std::string& model)
    : model_(model)
{
}

json LMSRequestBuilder::extractMessagesArray(const json& message)
{
    json messages = json::array();

    // Handle your custom format: {"content": "...", "count": 0, "roomId": "...", "type": 0}
    if (message.contains("content") && !message.contains("role"))
    {
        json userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = message["content"];
        messages.push_back(userMsg);
        return messages;
    }

    // If message already has a "messages" array, use it
    if (message.contains("messages") && message["messages"].is_array())
    {
        return message["messages"];
    }

    // If message is already an array, use it directly
    if (message.is_array())
    {
        return message;
    }

    // If message is a single message object with role and content
    if (message.contains("role") && message.contains("content"))
    {
        messages.push_back(message);
        return messages;
    }

    // If message is just a string, create a user message
    if (message.is_string())
    {
        json userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = message.get<std::string>();
        messages.push_back(userMsg);
        return messages;
    }

    // If message has a "prompt" field, convert it
    if (message.contains("prompt"))
    {
        json userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = message["prompt"];
        messages.push_back(userMsg);
        return messages;
    }

    // If message has "text" field
    if (message.contains("text"))
    {
        json userMsg;
        userMsg["role"] = "user";
        userMsg["content"] = message["text"];
        messages.push_back(userMsg);
        return messages;
    }

    throw std::invalid_argument("Invalid message format: missing 'content', 'messages', 'role', 'prompt', or 'text' field");
}

json LMSRequestBuilder::buildChatRequest(const json& message,
    float temperature,
    int maxTokens)
{
    json request;

    // Required fields
    request["model"] = model_;

    try
    {
        request["messages"] = extractMessagesArray(message);
		request["rId"] = message.contains("roomId") ? message["roomId"] : nullptr;
		request["count"] = message.contains("count") ? message["count"] : nullptr;
    }
    catch (const std::exception& e)
    {
        // If extraction fails, provide more details
        throw std::invalid_argument(std::string("Failed to extract messages: ") + e.what() +
            ". Message content: " + message.dump());
    }

    // Optional parameters
    request["temperature"] = temperature;
    request["stream"] = false;

    if (maxTokens > 0)
    {
        request["max_tokens"] = maxTokens;
    }

    // Add any additional parameters from the original message
    if (message.is_object())
    {
        // Copy over other parameters if they exist
        if (message.contains("top_p"))
            request["top_p"] = message["top_p"];

        if (message.contains("frequency_penalty"))
            request["frequency_penalty"] = message["frequency_penalty"];

        if (message.contains("presence_penalty"))
            request["presence_penalty"] = message["presence_penalty"];

        if (message.contains("stop"))
            request["stop"] = message["stop"];
    }

    return request;
}

json LMSRequestBuilder::parseResponse(const std::string& responseBody)
{
    // Parse JSON response
    json parsedResponse;

    try
    {
        parsedResponse = json::parse(responseBody);
    }
    catch (const json::exception& e)
    {
        throw std::runtime_error(std::string("JSON parse error: ") + e.what());
    }

    // Check for API error
    if (parsedResponse.contains("error"))
    {
        json errorResponse;
        errorResponse["error"] = true;

        // Handle different error formats
        if (parsedResponse["error"].is_string())
        {
            errorResponse["message"] = parsedResponse["error"];
        }
        else if (parsedResponse["error"].is_object())
        {
            errorResponse["message"] = parsedResponse["error"];
        }
        else
        {
            errorResponse["message"] = "Unknown error occurred";
        }

        return errorResponse;
    }

    // Extract the assistant's message from the response
    json result;
    result["error"] = false;

    // LM Studio API returns OpenAI-compatible format
    if (parsedResponse.contains("choices") &&
        parsedResponse["choices"].is_array() &&
        !parsedResponse["choices"].empty())
    {
        const auto& firstChoice = parsedResponse["choices"][0];

        if (firstChoice.contains("message"))
        {
            result["message"] = firstChoice["message"];

            // Extract just the content for convenience
            if (firstChoice["message"].contains("content"))
            {
                result["content"] = firstChoice["message"]["content"];
            }
        }

        // Add finish reason if available
        if (firstChoice.contains("finish_reason"))
        {
            result["finish_reason"] = firstChoice["finish_reason"];
        }
    }

    // Include usage statistics if available
    if (parsedResponse.contains("usage"))
    {
        result["usage"] = parsedResponse["usage"];
    }

    // Include model info
    if (parsedResponse.contains("model"))
    {
        result["model"] = parsedResponse["model"];
    }

    // Store the full response for advanced use cases
    result["raw_response"] = parsedResponse;

    return result;
}