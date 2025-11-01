#pragma once

#include "WebSocketClient.h"
#include <memory>
#include <unordered_map>
#include <queue>
#include "BotBrains.h"
#include <array>
#include <atomic>


class RocketChatAPI
{
public:
	RocketChatAPI(const std::string host, const std::string port, const std::string path);
	~RocketChatAPI();

	void initConnection();
	void authenticate(const std::string& username,
		const std::string& password_hash);

	void getAuthenticationToken();

	// Chat API Functions
	void getRoomsList();
	void subscribeNotifications();
	void listenForMessages(std::unique_ptr<BotBrains>& botBrain);
	void processIncomingMessages();


private:
	std::unique_ptr<WebSocketClient> ws;
	bool authenticated;
	std::unique_ptr<std::thread> worker;
	std::string host, port, path, auth_token, userId;
	std::unordered_map < std::string, std::array<long, 2>> roomsMap;
	std::queue<json> messageQueue;
	std::unique_ptr<BotBrains> botBrain;
	std::atomic<bool> exit;
	long messageCounter;
	std::thread* recvThread;
};

