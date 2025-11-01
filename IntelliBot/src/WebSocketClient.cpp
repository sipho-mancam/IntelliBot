#include "WebSocketClient.h"
#include <condition_variable>
#include <mutex>
#include <chrono>



Lock::Lock()
    : cond(false)
{

}

Lock::~Lock()
{
    cond = true;
    cv.notify_all();
}


void Lock::wait()
{
    std::unique_lock<std::mutex> lck(mtx);
    cv.wait(lck, [&]() {
        return cond? true : false;
    });
    cond = false;
}

void Lock::wait_until(std::chrono::milliseconds ms)
{
    auto time_n = std::chrono::high_resolution_clock::now() + ms;
    std::unique_lock<std::mutex> lck(mtx);
    cv.wait_until(lck, time_n, [&]() {
        return cond ? true : false;
        });
    cond = false;
}

void Lock::notify()
{
    cond = true;
    cv.notify_one();
}

void Lock::notifyAll()
{
    cond = true;
    cv.notify_all();
}

void Lock::reset()
{
    cond = false;
}


WebSocketClient::WebSocketClient(const std::string& host, const std::string& port, const std::string& path)
		: resolver(ioc), 
    ws(ioc), 
    host(host), 
    port(port), 
    path(path),
    exit(false)
{
}


void WebSocketClient::connect() {
    try {
        // Resolve the host
        auto const results = resolver.resolve(host, port);

        // Connect to the server
        auto ep = net::connect(ws.next_layer(), results);

        // Set SNI Hostname (for SSL/TLS connections, optional for plain WS)
        ws.set_option(websocket::stream_base::decorator(
            [](websocket::request_type& req) {
                req.set(http::field::user_agent, "Boost.Beast WebSocket Client");
            }));

        // Perform the websocket handshake
        ws.handshake(host + ":" + std::to_string(ep.port()), path);
        std::cout << "Connected to " << host << ":" << port << path << std::endl;
		

    }
    catch (std::exception const& e) {
        std::cerr << "Error connecting: " << e.what() << std::endl;
        throw;
    }
}

void WebSocketClient::send(const json& msg) {
    try {
        std::string msg_str = msg.dump();
        ws.write(net::buffer(msg_str));
    }
    catch (std::exception const& e) {
        std::cerr << "Error sending: " << e.what() << std::endl;
    }
}

void WebSocketClient::listen() {
    try {
        while (!exit) {
            beast::flat_buffer buffer;

            // Read a message
            ws.read(buffer);

            // Convert buffer to string
            std::string received = beast::buffers_to_string(buffer.data());
           
            // Parse JSON
            try {
                json msg = json::parse(received);

                // Check if message contains "ping"
                if (msg.contains("msg") && msg["msg"] == "ping") {
                    std::cout << "Ping received, sending pong..." << std::endl;
                    // Send pong response
                    json response = { {"msg", "pong"} };
                    send(response);
                }
                else {
					std::lock_guard<std::mutex> guard(mtx);
					message_queue.push(msg);
                    lck.notifyAll();
                }
            }
            catch (json::parse_error& e) {
                std::cerr << "JSON parse error: " << e.what() << std::endl;
            }
        }
    }
    catch (beast::system_error const& se) {
        if (se.code() != websocket::error::closed) {
            std::cerr << "Error: " << se.code().message() << std::endl;
        }
        else {
            std::cout << "Connection closed" << std::endl;
        }
    }
}

json WebSocketClient::getResponse()
{
   
    if (message_queue.empty() || message_queue.size() == 0) {
        lck.reset();
        lck.wait();
    }
	
    std::lock_guard<std::mutex> guard(mtx);
    json message(message_queue.front());
	message_queue.pop();
    return message;
}

void WebSocketClient::stop()
{
    exit = true;
}

void WebSocketClient::close() {
    try {
        ws.close(websocket::close_code::normal);
    }
    catch (std::exception const& e) {
        std::cerr << "Error closing: " << e.what() << std::endl;
    }
}


WebSocketClient::~WebSocketClient() {
		close();
}
