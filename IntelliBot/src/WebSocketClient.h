#pragma once
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <queue>

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;
using json = nlohmann::json;


class Lock {
public:

    Lock();
    ~Lock();

    void wait();
    void wait_until(std::chrono::milliseconds ms);
    void notify();
    void notifyAll();
    void reset();

private:
    std::mutex mtx;
    std::condition_variable cv;
    std::atomic<bool> cond;
};


class WebSocketClient {
private:
    net::io_context ioc;
    tcp::resolver resolver;
    websocket::stream<tcp::socket> ws;
    std::string host;
    std::string port;
    std::string path;
    std::atomic<bool> exit;
	std::queue<json> message_queue;
    Lock lck;
    std::mutex mtx;

public:
    WebSocketClient(const std::string& host, const std::string& port, const std::string& path = "/");
  
    void connect();
    void send(const json& msg);
    void listen();

    json getResponse();
    void stop();
    void close();
    ~WebSocketClient();
};