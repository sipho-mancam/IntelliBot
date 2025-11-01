#pragma once
#include <string>
#include <map>
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>

struct HttpResponse
{
    long statusCode;
    std::string body;
    std::string error;
    bool success;

    HttpResponse() : statusCode(0), success(false) {}
};

class HttpClient
{
public:
    HttpClient();
    ~HttpClient();

    // Prevent copying
    HttpClient(const HttpClient&) = delete;
    HttpClient& operator=(const HttpClient&) = delete;

    // HTTP methods
    HttpResponse post(const std::string& url,
        const std::string& jsonBody,
        const std::map<std::string, std::string>& headers = {});

    void setTimeout(long timeoutSeconds);

private:
    boost::asio::io_context io_context_;
    long timeout_;

    // Helper methods
    HttpResponse sendHttpRequest(const std::string& host,
        const std::string& port,
        const std::string& target,
        const std::string& jsonBody,
        const std::map<std::string, std::string>& headers,
        bool useSSL);

    HttpResponse sendPlainRequest(const std::string& host,
        const std::string& port,
        const std::string& target,
        const std::string& jsonBody,
        const std::map<std::string, std::string>& headers);

    HttpResponse sendSSLRequest(const std::string& host,
        const std::string& port,
        const std::string& target,
        const std::string& jsonBody,
        const std::map<std::string, std::string>& headers);

    std::string buildHttpRequest(const std::string& host,
        const std::string& target,
        const std::string& jsonBody,
        const std::map<std::string, std::string>& headers);

    HttpResponse parseHttpResponse(const std::string& response);

    struct UrlComponents
    {
        std::string protocol;
        std::string host;
        std::string port;
        std::string path;
        bool isSSL;
    };

    UrlComponents parseUrl(const std::string& url);
};