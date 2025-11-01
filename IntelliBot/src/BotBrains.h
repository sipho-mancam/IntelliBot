#pragma once
#include <nlohmann/json.hpp>
#include <queue>
#include "ProjectManager.h"

using json = nlohmann::json;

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


class BotBrains
{
public:
	BotBrains(std::shared_ptr<IntelliBase> agent);
	virtual ~BotBrains() = default;
	virtual void processMessage(const json& message);
	virtual bool isMessageReady();
	virtual json getResponseMessage();

private:
	std::queue<json> messageQueue;
	std::shared_ptr<IntelliBase> agent;
	std::unique_ptr<ProjectManager> pm;
};



