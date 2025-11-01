#include "BotBrains.h"
#include <iostream>

void BotBrains::processMessage(const json& message)
{
	// process the message asynchronously
	std::cout << "BotBrains::processMessage called" << std::endl;
}

bool BotBrains::isMessageReady()
{
	return false;
}
