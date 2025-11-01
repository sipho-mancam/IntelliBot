#include <iostream>
#include "RocketChatAPI.h"
#include <conio.h>
#include "BotBrains.h"
#include "LMSAPI.h"

int main()
{
	RocketChatAPI rc("localhost", "3000", "/websocket");


	std::shared_ptr<LMSAPI> lmsApi = std::make_unique<LMSAPI>("http://192.168.1.107:9099", "google/gemma-3-12b");

	std::unique_ptr<BotBrains> botBrain = std::make_unique<BotBrains>(lmsApi);	
	//rc.getRoomsList();
	rc.subscribeNotifications();
	rc.listenForMessages(std::ref(botBrain));


	return 0;
}
