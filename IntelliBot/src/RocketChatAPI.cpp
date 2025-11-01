#include "RocketChatAPI.h"
#include <thread>


RocketChatAPI::RocketChatAPI(const std::string host, const std::string port, const std::string path)
    :worker(nullptr),
    host(host),
    port(port),
    path(path),
    authenticated(false),
    auth_token(""),
	exit(false)
{
	ws = std::make_unique<WebSocketClient>(host, port, path);
	ws->connect();

    worker = std::make_unique<std::thread>(&WebSocketClient::listen, ws.get());
    if (!worker)
    {
        std::cout << "Failed to create worker thread for listening to incoming data" << std::endl;
    }

    std::cout << "Starting Rocket Chat API C++ \n";
    // Initialize Rocket Chat WS connection
    initConnection();
    authenticate("group.leader", "9d74932bdb6f21dc7ab21d6fc5260f474e0d538571fba7a82b74ffe47e6f9a10");
    getAuthenticationToken();


	recvThread = new std::thread(&RocketChatAPI::processIncomingMessages, this);
}

RocketChatAPI::~RocketChatAPI()
{
    std::cout << "Closing Rocket Chat API .... \n";

	if (ws)
	{
		ws->stop();
	}

    if (worker && worker->joinable())
    {
        worker->join();
    }
}


void RocketChatAPI::initConnection()
{
    try {
        json connection_msg = {
            {"msg", "connect"},
            {"version", "1"},
            {"support", {"1"}}
        };
        ws->send(connection_msg);
    }
    catch (std::exception const& e) {
        std::cerr << "Error Initializing Connection\n" << "Error: " << e.what() << std::endl;
    }
    
}

void RocketChatAPI::authenticate(const std::string& username, const std::string& password_hash)
{
    try {
        json auth_msg = {
        {"msg", "method"},
        {"method", "login"},
        {"id", "42"},
        {"params", {{
            {"user", { {"username", username} }},
            {"password", { {"digest", password_hash}, {"algorithm", "sha-256"} }}
        }}}
        };
        ws->send(auth_msg);
    }
    catch (std::exception const& e)
    {
        std::cerr << "Failed to Authenticate!\n" << "Error: " << e.what() << std::endl;
    }
    
}

void RocketChatAPI::getAuthenticationToken()
{
    while (true)
    {
        json message = ws->getResponse();
        if(message.contains("id") && message["id"] == "42")
        {
            if (message.contains("result") && message["result"].contains("token"))
            {
                auth_token = message["result"]["token"];
				userId = message["result"]["id"];
				std::cout << "Authentication Token Received" << std::endl;
				authenticated = true;
                break;
            }
            else
            {
                authenticated = false;
                std::cerr << "Authentication failed or token not found in response." << std::endl;
                break;
            }
		}
    }
}

void RocketChatAPI::getRoomsList()
{
    if (!authenticated)
    {
        std::cerr << "Client not authenticated. Cannot fetch rooms list." << std::endl;
        return;
    }
    try {
        json rooms_msg = {
            {"msg", "method"},
            {"method", "rooms/get"},
            {"id", "43"},
            {"params", {{{"$date", "0"}}}}
        };
        ws->send(rooms_msg);

        while (true)
        {
            json message = ws->getResponse();
            if (message.contains("id") && message["id"] == "43")
            {
                if (message.contains("result"))
                {
                    std::cout << "Rooms List: " << message["result"].dump(4) << std::endl;
                    break;
                }
                else
                {
                    std::cerr << "Failed to retrieve rooms list." << std::endl;
                    break;
                }
            }
        }
    }
    catch (std::exception const& e)
    {
        std::cerr << "Error fetching rooms list!\n" << "Error: " << e.what() << std::endl;
	}
}

void RocketChatAPI::subscribeNotifications()
{
    try {
        json sub_msg;
		sub_msg["msg"] = "sub";
		sub_msg["id"] = "44";
		sub_msg["name"] = "stream-notify-user";
		json params = json::array();
		params.push_back(userId + "/rooms-changed");
		params.push_back(false);
		sub_msg["params"] = params;
	    ws->send(sub_msg);
    }catch(std::exception const& e){
        std::cerr << "Error subscribing to notifications!\n" << "Error: " << e.what() << std::endl;
	}
}

void RocketChatAPI::listenForMessages(std::unique_ptr<BotBrains>& botBrain)
{
	this->botBrain = std::move(botBrain);
    while (true)
    {
        json message = ws->getResponse();
		
        if (message.contains("collection") && message["collection"] == "stream-notify-user")
        {
            json payload = message["fields"]["args"][1];
            if (payload.contains("lastMessage"))
            {
                json lastMessage = payload["lastMessage"];

				json user = lastMessage["u"];
                if (user["_id"] == userId) {
                    // Skip processing messages sent by the bot itself
                    continue;
				}
				std::string rId = payload["_id"];
                
                /// the first element in the array tracks the outgoing count
				// the second element in the array tracks the incoming count
                if (!roomsMap.contains(rId))roomsMap[rId] = std::array<long, 2>({ 0, 0 });

                json messageObj;
                // check if it's an attachment or a text message
                if(lastMessage.contains("attachments"))
                {
                    messageObj["roomId"] = rId;
                    messageObj["type"] = 1;
                    messageObj["content"] = lastMessage["attachments"];
                    messageObj["count"] = roomsMap[rId][0];
					roomsMap[rId][0] += 1;

                }
                else if (lastMessage.contains("msg") && !lastMessage["msg"].empty())
                {
                    // The room ID will be used to identify the chat thread
                    messageObj["roomId"] = rId;
                    messageObj["content"] = lastMessage["msg"];
                    messageObj["type"] = 0; // 0 - Text Message
                    messageObj["count"] = roomsMap[rId][0];
                    roomsMap[rId][0] += 1;
                }
                else {
                    continue;
                }

				this->botBrain->processMessage(messageObj);

            }
        }
    }
}

void RocketChatAPI::processIncomingMessages()
{
    while (!exit)
    {
        if (botBrain && !botBrain->isMessageReady())
        {
            json response = botBrain->getResponseMessage();
            // Send response back to Rocket.Chat
            json send_msg = {
                {"msg", "method"},
                {"method", "sendMessage"},
                {"id", std::to_string(++messageCounter)},
                {"params", {{
                    {"rid", response["roomId"]},
                    {"msg", response["content"]}
                }}}
            };
            ws->send(send_msg);
        }
        else {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }
}
