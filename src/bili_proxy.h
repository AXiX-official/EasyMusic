#pragma once

#include <string>
#include <thread>
#include <atomic>

static std::pair<int, std::string> GetUrl(const std::string &bv);

struct ParsedURL {
    std::string host;
    std::string port;
    std::string path;
};

void run_proxy_server(int port);

class ProxyServer {
private:
    std::thread server_thread;
    std::atomic<bool> running{false};
    int port;

    void server_loop();

public:
    ProxyServer(int port = 8089) : port(port) {}

    ~ProxyServer() {
        stop();
    }

    void start();

    void stop();
};