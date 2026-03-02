#pragma once

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <iostream>
#include <regex>

#include "bili_proxy.h"
#include "bili_sdk/biliapi.h"

static std::pair<int, std::string> GetUrl(const std::string &bv){
	//const std::string keyword = "BV1LdQPYkETg";
	auto [code, songresult] = biliapi::search::SearchVideo(bv);
	if (code) {
		std::cerr << "Failed to search video: " << code << std::endl;
		return {code, ""};
	}
	auto bvid = songresult->videos[0].bvid;
	auto cidlist = biliapi::GetCidListFromBvid(bvid);
	auto [code3, videoInfo] = biliapi::GetDashInfo(bvid, cidlist[0]);
	if (code3) {
		std::cerr << "Failed to get video info: " << code3 << std::endl;
		return {code3, ""};
	}
	return {0, videoInfo->audioInfos[0].baseUrl};
}

static bool parse_url(const std::string& url, ParsedURL& parsed) {
    std::regex url_regex(R"(^(https?)://([^:/]+)(?::(\d+))?(/.*)?$)");
    std::smatch match;
    
    if (!std::regex_match(url, match, url_regex)) {
        return false;
    }

    parsed.host = match[2].str();
    parsed.port = match[3].str();
    parsed.path = match[4].str();

    if (parsed.port.empty()) {
        parsed.port = "80";  // 强制使用HTTP默认端口
    }
    if (parsed.path.empty()) {
        parsed.path = "/";
    }

    return true;
}

static bool stream_proxy(SOCKET client_sock, SOCKET backend_sock) {
    fd_set readfds;
    int max_fd = max(client_sock, backend_sock) + 1;
    char buffer[8192];

    while (true) {
        FD_ZERO(&readfds);
        FD_SET(client_sock, &readfds);
        FD_SET(backend_sock, &readfds);

        int activity = select(max_fd, &readfds, nullptr, nullptr, nullptr);
        if (activity <= 0) break;

        // 后端服务器 -> 客户端
        if (FD_ISSET(backend_sock, &readfds)) {
            int bytes = recv(backend_sock, buffer, sizeof(buffer), 0);
            if (bytes <= 0) break;
            send(client_sock, buffer, bytes, 0); // 实时转发
        }

        // 客户端 -> 后端服务器
        if (FD_ISSET(client_sock, &readfds)) {
            int bytes = recv(client_sock, buffer, sizeof(buffer), 0);
            if (bytes <= 0) break;
            send(backend_sock, buffer, bytes, 0);
        }
    }
    return true;
}


static bool fetch_http(SOCKET client_sock, const ParsedURL& url) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* result = nullptr;

    if (getaddrinfo(url.host.c_str(), url.port.c_str(), &hints, &result)) {
        return false;
    }

    SOCKET sock = INVALID_SOCKET;
    for (auto p = result; p != nullptr; p = p->ai_next) {
        sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sock == INVALID_SOCKET) continue;
        if (connect(sock, p->ai_addr, (int)p->ai_addrlen) != SOCKET_ERROR) break;
        closesocket(sock);
        sock = INVALID_SOCKET;
    }
    freeaddrinfo(result);

    if (sock == INVALID_SOCKET) {
        return false;
    }

    std::string request = 
        "GET " + url.path + " HTTP/1.1\r\n"
        "Host: " + url.host + "\r\n"
        "User-Agent: Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/129.0.0.0 Safari/537.36\r\n"
        "Referer: https://www.bilibili.com/\r\n"
        "Connection: close\r\n\r\n";

    send(sock, request.c_str(), request.size(), 0);

    // 建立双向流式管道
    return stream_proxy(client_sock, sock);
}

static void handle_request(SOCKET client_sock) {
    char buffer[4096];
    int bytes_received = recv(client_sock, buffer, sizeof(buffer), 0);
    if (bytes_received <= 0) {
        closesocket(client_sock);
        return;
    }

    std::string request(buffer, bytes_received);
    std::regex path_regex(R"(GET /proxy/(\w+) HTTP/1.1)");
    std::smatch match;

    if (!std::regex_search(request, match, path_regex)) {
        const char* response = "HTTP/1.1 404 Not Found\r\n\r\n";
        send(client_sock, response, (int)strlen(response), 0);
        closesocket(client_sock);
        return;
    }

    // 获取原始URL并强制转换为HTTP
    auto [code, target_url] = GetUrl(match[1]);
    if (code) {
        const char* response = "HTTP/1.1 502 Bad Gateway\r\n\r\n";
        send(client_sock, response, (int)strlen(response), 0);
        closesocket(client_sock);
        return;
    }
    size_t pos = target_url.find("https://");
    if (pos != std::string::npos) {
        target_url.replace(pos, 5, "http"); // https:// -> http://
    }

    ParsedURL target;
    if (!parse_url(target_url, target)) {
        const char* response = "HTTP/1.1 502 Bad Gateway\r\n\r\n";
        send(client_sock, response, (int)strlen(response), 0);
        closesocket(client_sock);
        return;
    }

    if (!fetch_http(client_sock, target)) {
        const char* response = "HTTP/1.1 504 Gateway Timeout\r\n\r\n";
        send(client_sock, response, (int)strlen(response), 0);
    }
    closesocket(client_sock);
}

void run_proxy_server(int port) {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, SOMAXCONN);

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        handle_request(client);
    }

    closesocket(server);
    WSACleanup();
}

void ProxyServer::server_loop() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);

    bind(server, (sockaddr*)&addr, sizeof(addr));
    listen(server, SOMAXCONN);

    while (running) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) continue;
        
        // 每个客户端连接也放在单独线程中处理
        std::thread client_thread([client]() {
            handle_request(client);
        });
        client_thread.detach();
    }

    closesocket(server);
    WSACleanup();
}

void ProxyServer::start() {
    if (running) return;
    running = true;
    server_thread = std::thread(&ProxyServer::server_loop, this);
}

void ProxyServer::stop() {
    if (!running) return;
    running = false;
    
    // 创建一个临时连接来打破accept阻塞
    SOCKET temp = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(port);
    connect(temp, (sockaddr*)&addr, sizeof(addr));
    closesocket(temp);
    
    if (server_thread.joinable()) {
        server_thread.join();
    }
}