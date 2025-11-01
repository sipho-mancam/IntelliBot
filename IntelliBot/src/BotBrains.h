#pragma once
#include <nlohmann/json.hpp>


using json = nlohmann::json;


class BotBrains
{
public:
	virtual ~BotBrains() = default;
	virtual void processMessage(const json& message);
	virtual bool isMessageReady();
};

/*
* Different Agents implement their APIs differently, 
* So Bot Brains will only expect this signature in an Agent
*/

class IntelliBase {
public:
	// The prompt sends a message and synchronously waits for a response
	virtual json prompt(json message) = 0;
	// The promptAsync sends a message and invokes the callback when a response is received
	virtual void promptAsync(json message, std::function<void(json)> callback) = 0;

};

