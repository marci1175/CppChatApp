#pragma once
#include <iostream>
#include <Winsock2.h>
#include <expected>
#include <optional>
#include <variant>
#include <thread>
#include <chrono>
#include <memory>
#include <deque>
#include "Dependencies/msd/channel.hpp"
#include <msgpack.hpp>

const uint8_t APPLICATION_VERSION = 1;

struct ChatMessage {
    std::string text;
    std::string author;
    std::time_t date;

    MSGPACK_DEFINE(text, author, date);
};

template <typename T>
class ChatClient {
public:
    ChatClient() = default;
    ~ChatClient() {
        if (handler.joinable()) {
            if (handler_channel) {
                handler_channel->close();   // wake up the blocked read() so the thread can exit — check msd::channel's actual API for the close method name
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

    // Message variants that the handler thread can receive
    using HandlerMessage = std::variant<SendData>;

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

        // Create a channel pair which will be used to send information to the thread.
        std::shared_ptr<msd::channel<HandlerMessage>> channel_in = std::make_shared<msd::channel<HandlerMessage>>(256);
        
        // Create a channel pair which will be used to receive information from the thread.
        std::shared_ptr<msd::channel<T>> channel_out = std::make_shared<msd::channel<T>>(256);

        // Save shared ptr in the ChatClient instance
        client.handler_channel = channel_in;
        client.receive_channel = channel_out;

        // Create a thread so that the blocking communication is ran on a different thread.
        // We should provide ways to communicate with this thread.
        std::thread handler(communication_handler, socketClientSocket, addrRemoteAddress, channel_in);
           
        client.handler = std::move(handler);
        
        return client;
    }

    bool send_msg_to_handler(HandlerMessage msg) {
        return handler_channel.get()->write(msg);
    }
private:
    std::shared_ptr<msd::channel<HandlerMessage>> handler_channel;
    std::thread handler;
    std::shared_ptr<msd::channel<T>> receive_channel;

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

            // If we receive a SendData message handle it appropriately.
            if (auto* data = std::get_if<SendData>(&msg)) {
                // Create a buffer we will put or serialized info into
                msgpack::sbuffer packed;

                // Serialize the message we are sending
                msgpack::pack(packed, data->message);

                // Create a deque from the sbuffer so that we can easily append data to the front
                std::deque<uint8_t> buffer(packed.data(), packed.data() + packed.size());
                /*
                    Append additional information to the front of the buffer, such as total message length

                    The actual message's structure looks like this:
                    [len uint16_t][version_number uint16_t][serialized_data N]
                */
                buffer.push_front(APPLICATION_VERSION);
                buffer.push_front(buffer.size());

                // Create buffer that we can send
                std::vector<uint8_t> owned_buffer(buffer.begin(), buffer.end());

                // Send to remote
                send(socketClientSocket, reinterpret_cast<const char*>(owned_buffer.data()), owned_buffer.size(), 0);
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