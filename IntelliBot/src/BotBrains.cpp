#include "BotBrains.h"
#include <iostream>

BotBrains::BotBrains(std::shared_ptr<IntelliBase> agent)
	:agent(agent)
{
	pm = std::make_unique<ProjectManager>();
}

void BotBrains::processMessage(const json& message)
{
	// process the message asynchronously
	json mes = pm->getContext(const_cast<json&>(message));

	agent->promptAsync(mes, [this](json response) {
		// Push the response to the message queue
		
		if (response.contains("error") && response["error"].get<bool>() == true) {
			std::cerr << "Error in response: " << response["message"] << std::endl;
		}
		else {
			json message;
			message["roomId"] = response.contains("rId") ? response["rId"] : nullptr;
			message["content"] = response.contains("content") ? response["content"] : "";
			message["message_id"] = response.contains("message_id") ? response["message_id"] : "";
			message["count"] = response.contains("count") ? response["count"] : nullptr;
			messageQueue.push(message);
		}
		
	});
}

bool BotBrains::isMessageReady()
{
	return messageQueue.empty();
}

json BotBrains::getResponseMessage()
{
	if(!messageQueue.empty())
	{
		json message = messageQueue.front();
		messageQueue.pop();
		return message;
	}
}
