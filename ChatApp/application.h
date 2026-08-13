#pragma once
#include <iostream>
#include <Winsock2.h>
#include <expected>
#include <optional>

class ChatClient {
public:
    static std::expected<ChatClient, std::string> create_client(sockaddr_storage addrRemoteAddress) {
        SOCKET socketClientSocket = socket(AF_INET6, SOCK_STREAM, 0);

        // Check socket validity
        if (socketClientSocket == INVALID_SOCKET) {
            return std::unexpected(std::format("Failed to bind to local address: {}", WSAGetLastError()));
        }

        // Connect to remote
        int iConnectionResult = connect(socketClientSocket, reinterpret_cast<const sockaddr*>(&addrRemoteAddress), static_cast<int>(sizeof(addrRemoteAddress)));

        if (iConnectionResult == SOCKET_ERROR) {
            return std::unexpected(std::format("Failed to connect to remote address: {}", WSAGetLastError()));
        }

        // Create instance and initalize it
        ChatClient client;

        client.addrRemoteAddress = addrRemoteAddress;
        client.socketClientSocket = socketClientSocket;

        return client;
    }
private:
    sockaddr_storage addrRemoteAddress;
    SOCKET socketClientSocket;
};

struct Application {
    std::string szUsername = "Username";
    sockaddr_storage addrRemoteAddr;
    std::optional<ChatClient> ChatClient = std::nullopt;
};

struct Ui {
    char szRemoteAddr[128] = "::1";
    int iPort = 300;
    float flTopBarHeight = 100.f;
    std::string szLastError = "";
};