#pragma once
#include <BotBrains.h>
#include <string>
#include <vector>

class LMSRequestBuilder
{
public:
    LMSRequestBuilder(const std::string& model);

    // Build request body for LM Studio API
    json buildChatRequest(const json& message,
        float temperature = 0.7f,
        int maxTokens = -1);

    // Parse LM Studio response
    json parseResponse(const std::string& responseBody);

private:
    std::string model_;

    // Helper to convert message format
    json convertMessageFormat(const json& message);
    json extractMessagesArray(const json& message);
};