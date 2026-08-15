#pragma once
#include <iostream>
#include <Winsock2.h>
#include <expected>
#include <optional>
#include <variant>
#include <thread>
#include <chrono>
#include <memory>
#include "Dependencies/msd/channel.hpp"

struct ChatMessage {
    std::string text;
    std::string author;
    std::time_t date;
};

template <typename T>
class ChatClient {
public:
    ChatClient() = default;
    ~ChatClient() {
        if (handler.joinable()) {
            if (_handler_channel) {
                _handler_channel->close();   // wake up the blocked read() so the thread can exit — check msd::channel's actual API for the close method name
            }
            handler.join();
        }
    }

    // thread member makes this non-copyable — say so explicitly
    ChatClient(const ChatClient&) = delete;
    ChatClient& operator=(const ChatClient&) = delete;

    // explicitly restore move support (destructor suppressed the implicit ones)
    ChatClient(ChatClient&&) = default;
    ChatClient& operator=(ChatClient&&) = default;


    struct SendData {
        T message;
    };

    struct ProvideReceiveBuffer {
        std::shared_ptr<msd::channel<T>> buffer;
    };

    // Message variants that the handler thread can receive
    using HandlerMessage = std::variant<int, SendData, ProvideReceiveBuffer>;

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

        // Create a channel pair which will be used to communicate with this thread.
        std::shared_ptr<msd::channel<HandlerMessage>> channel = std::make_shared<msd::channel<HandlerMessage>>(256);

        // Save shared ptr in the ChatClient instance
        client._handler_channel = channel;

        // Create a thread so that the blocking communication is ran on a different thread.
        // We should provide ways to communicate with this thread.
        std::thread handler(communication_handler, socketClientSocket, addrRemoteAddress, channel);
           
        client.handler = std::move(handler);
        
        return client;
    }

    bool send_msg_to_handler(HandlerMessage msg) {
        return _handler_channel.get()->write(msg);
    }
private:
    std::shared_ptr<msd::channel<HandlerMessage>> _handler_channel;
    std::thread handler;

    static void communication_handler(SOCKET socketClientSocket, sockaddr_storage addrRemoteAddress, std::shared_ptr<msd::channel<HandlerMessage>> handler) {
        // Message buffer
        HandlerMessage msg{};

        // Create an infinite loop which will receive messages forever.
        while (true) {
            // Block thread if empty
            // Close thread if channel is closed
            if (!handler.get()->read(msg)) {
                break;
            }

            
            if (auto* m = std::get_if<SendData>(&msg)) {
                std::cout << "Move to " << m->x << "," << m->y << "\n";
            }
            else if (auto* w = std::get_if<ProvideReceiveBuffer>(&msg)) {
                std::cout << "Write: " << w->text << "\n";
            }
        }
    }
};

struct Application {
    std::string szUsername = "Username";
    sockaddr_storage addrRemoteAddr;
    std::optional<ChatClient<ChatMessage>> ChatClient = std::nullopt;
};

struct Ui {
    char szRemoteAddr[128] = "::1";
    int iPort = 300;
    float flTopBarHeight = 100.f;
    std::string szLastError = "";
};