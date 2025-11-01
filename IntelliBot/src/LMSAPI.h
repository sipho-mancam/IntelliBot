#pragma once
#include <BotBrains.h>
#include <string>
#include <memory>
#include <functional>
#include <thread>
#include <atomic>

// Forward declarations
class HttpClient;
class LMSRequestBuilder;

class LMSAPI : public IntelliBase
{
public:
    LMSAPI(const std::string& baseUrl = "http://localhost:1234/v1",
        const std::string& model = "local-model");
    virtual ~LMSAPI();

    // IntelliBase interface implementation
    virtual json prompt(json message) override;
    virtual void promptAsync(json message, std::function<void(json)> callback) override;

    // Configuration methods
    void setBaseUrl(const std::string& url);
    void setModel(const std::string& model);
    void setTimeout(long timeoutSeconds);
    void setTemperature(float temp);
    void setMaxTokens(int tokens);

private:
    std::string baseUrl_;
    std::string model_;
    long timeout_;
    float temperature_;
    int maxTokens_;

    std::unique_ptr<HttpClient> httpClient_;
    std::unique_ptr<LMSRequestBuilder> requestBuilder_;

    // Thread management for async operations
    std::atomic<bool> shuttingDown_;

    // Internal helper methods
    json sendRequest(const json& requestBody);
    void asyncWorker(json requestBody, std::function<void(json)> callback);
};