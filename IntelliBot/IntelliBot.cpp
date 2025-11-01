#include <iostream>
#include "RocketChatAPI.h"
#include <conio.h>
#include "BotBrains.h"

int main()
{
	RocketChatAPI rc("localhost", "3000", "/websocket");

	std::unique_ptr<BotBrains> botBrain = std::make_unique<BotBrains>();	
	//rc.getRoomsList();
	rc.subscribeNotifications();
	rc.listenForMessages(std::ref(botBrain));
	_getch();


	return 0;
}
