#include "HttpClient.h"
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/version.hpp>
#include <stdexcept>
#include <sstream>
#include <regex>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
namespace ssl = boost::asio::ssl;
using tcp = boost::asio::ip::tcp;

HttpClient::HttpClient()
    : timeout_(120)
{
}

HttpClient::~HttpClient()
{
}

void HttpClient::setTimeout(long timeoutSeconds)
{
    timeout_ = timeoutSeconds;
}

HttpClient::UrlComponents HttpClient::parseUrl(const std::string& url)
{
    UrlComponents components;

    // Regex to parse URL: protocol://host:port/path
    std::regex urlRegex(R"(^(https?://)?([^:/]+)(?::(\d+))?(/.*)?$)");
    std::smatch matches;

    if (!std::regex_match(url, matches, urlRegex))
    {
        throw std::invalid_argument("Invalid URL format: " + url);
    }

    // Extract protocol
    components.protocol = matches[1].str();
    if (components.protocol.empty())
    {
        components.protocol = "http://";
    }

    components.isSSL = (components.protocol == "https://");

    // Extract host
    components.host = matches[2].str();

    // Extract port
    if (matches[3].matched)
    {
        components.port = matches[3].str();
    }
    else
    {
        components.port = components.isSSL ? "443" : "80";
    }

    // Extract path
    components.path = matches[4].str();
    if (components.path.empty())
    {
        components.path = "/";
    }

    return components;
}

std::string HttpClient::buildHttpRequest(const std::string& host,
    const std::string& target,
    const std::string& jsonBody,
    const std::map<std::string, std::string>& headers)
{
    std::ostringstream request;

    // Request line
    request << "POST " << target << " HTTP/1.1\r\n";

    // Host header
    request << "Host: " << host << "\r\n";

    // Content length
    request << "Content-Length: " << jsonBody.size() << "\r\n";

    // Custom headers
    for (const auto& header : headers)
    {
        request << header.first << ": " << header.second << "\r\n";
    }

    // Connection header
    request << "Connection: close\r\n";

    // End of headers
    request << "\r\n";

    // Body
    request << jsonBody;

    return request.str();
}

HttpResponse HttpClient::parseHttpResponse(const std::string& response)
{
    HttpResponse result;

    // Find the end of headers
    size_t headerEnd = response.find("\r\n\r\n");
    if (headerEnd == std::string::npos)
    {
        result.success = false;
        result.error = "Invalid HTTP response format";
        return result;
    }

    // Extract headers
    std::string headers = response.substr(0, headerEnd);

    // Extract body
    result.body = response.substr(headerEnd + 4);

    // Parse status line
    size_t firstLine = headers.find("\r\n");
    std::string statusLine = headers.substr(0, firstLine);

    // Extract status code (HTTP/1.1 200 OK)
    std::regex statusRegex(R"(HTTP/\d+\.\d+ (\d+))");
    std::smatch statusMatch;

    if (std::regex_search(statusLine, statusMatch, statusRegex))
    {
        result.statusCode = std::stol(statusMatch[1].str());
        result.success = (result.statusCode >= 200 && result.statusCode < 300);

        if (!result.success)
        {
            result.error = "HTTP error: " + std::to_string(result.statusCode);
        }
    }
    else
    {
        result.success = false;
        result.error = "Failed to parse status code";
    }

    return result;
}

HttpResponse HttpClient::sendPlainRequest(const std::string& host,
    const std::string& port,
    const std::string& target,
    const std::string& jsonBody,
    const std::map<std::string, std::string>& headers)
{
    HttpResponse result;

    try
    {
        // Resolve the host
        tcp::resolver resolver(io_context_);
        auto const results = resolver.resolve(host, port);

        // Create and connect socket
        beast::tcp_stream stream(io_context_);

        // Set timeout
        stream.expires_after(std::chrono::seconds(timeout_));

        // Connect
        stream.connect(results);

        // Build and send request
        std::string requestStr = buildHttpRequest(host, target, jsonBody, headers);
        beast::flat_buffer buffer;
        buffer.commit(net::buffer_copy(buffer.prepare(requestStr.size()),
            net::buffer(requestStr)));

        http::request<http::string_body> req{ http::verb::post, target, 11 };
        req.set(http::field::host, host);
        req.set(http::field::content_type, "application/json");
        req.body() = jsonBody;
        req.prepare_payload();

        // Add custom headers
        for (const auto& header : headers)
        {
            req.set(header.first, header.second);
        }

        // Send the request
        http::write(stream, req);

        // Receive the response
        beast::flat_buffer responseBuffer;
        http::response<http::string_body> res;
        http::read(stream, responseBuffer, res);

        // Extract response data
        result.statusCode = res.result_int();
        result.body = res.body();
        result.success = (result.statusCode >= 200 && result.statusCode < 300);

        if (!result.success)
        {
            result.error = "HTTP error: " + std::to_string(result.statusCode);
        }

        // Gracefully close the socket
        beast::error_code ec;
        stream.socket().shutdown(tcp::socket::shutdown_both, ec);
    }
    catch (const std::exception& e)
    {
        result.success = false;
        result.error = std::string("Exception: ") + e.what();
    }

    return result;
}

HttpResponse HttpClient::sendSSLRequest(const std::string& host,
    const std::string& port,
    const std::string& target,
    const std::string& jsonBody,
    const std::map<std::string, std::string>& headers)
{
    HttpResponse result;

    try
    {
        // SSL context
        ssl::context ctx(ssl::context::tlsv12_client);

        // Don't verify the certificate (for development)
        // For production, use: ctx.set_verify_mode(ssl::verify_peer);
        ctx.set_verify_mode(ssl::verify_none);

        // Resolve the host
        tcp::resolver resolver(io_context_);
        auto const results = resolver.resolve(host, port);

        // Create SSL stream
        beast::ssl_stream<beast::tcp_stream> stream(io_context_, ctx);

        // Set SNI Hostname
        if (!SSL_set_tlsext_host_name(stream.native_handle(), host.c_str()))
        {
            beast::error_code ec{ static_cast<int>(::ERR_get_error()),
                               net::error::get_ssl_category() };
            throw beast::system_error{ ec };
        }

        // Set timeout
        beast::get_lowest_layer(stream).expires_after(std::chrono::seconds(timeout_));

        // Connect
        beast::get_lowest_layer(stream).connect(results);

        // Perform SSL handshake
        stream.handshake(ssl::stream_base::client);

        // Build HTTP request
        http::request<http::string_body> req{ http::verb::post, target, 11 };
        req.set(http::field::host, host);
        req.set(http::field::content_type, "application/json");
        req.body() = jsonBody;
        req.prepare_payload();

        // Add custom headers
        for (const auto& header : headers)
        {
            req.set(header.first, header.second);
        }

        // Send the request
        http::write(stream, req);

        // Receive the response
        beast::flat_buffer responseBuffer;
        http::response<http::string_body> res;
        http::read(stream, responseBuffer, res);

        // Extract response data
        result.statusCode = res.result_int();
        result.body = res.body();
        result.success = (result.statusCode >= 200 && result.statusCode < 300);

        if (!result.success)
        {
            result.error = "HTTP error: " + std::to_string(result.statusCode);
        }

        // Gracefully close the stream
        beast::error_code ec;
        stream.shutdown(ec);
    }
    catch (const std::exception& e)
    {
        result.success = false;
        result.error = std::string("Exception: ") + e.what();
    }

    return result;
}

HttpResponse HttpClient::post(const std::string& url,
    const std::string& jsonBody,
    const std::map<std::string, std::string>& headers)
{
    try
    {
        // Parse the URL
        UrlComponents components = parseUrl(url);

        // Send request based on protocol
        if (components.isSSL)
        {
            return sendSSLRequest(components.host, components.port,
                components.path, jsonBody, headers);
        }
        else
        {
            return sendPlainRequest(components.host, components.port,
                components.path, jsonBody, headers);
        }
    }
    catch (const std::exception& e)
    {
        HttpResponse result;
        result.success = false;
        result.error = std::string("Exception: ") + e.what();
        return result;
    }
}