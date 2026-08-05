#pragma once

#include "acceptor.hpp"
#include "event_loop.hpp"
#include "tcp_connection.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>

namespace codex_net
{
class TcpServer
{
public:
    using ConnectionPointer = TcpConnection::Pointer;
    using ConnectionCallback = TcpConnection::ConnectionCallback;
    using MessageCallback = TcpConnection::MessageCallback;

    TcpServer(EventLoop& loop, uint16_t port)
        : loop_(loop)
        , acceptor_(std::make_unique<Acceptor>(loop, port))
    {
        acceptor_->setNewConnectionCallback(
            [this](int fd) { addConnection(fd); });
    }

    ~TcpServer()
    {
        for (auto& entry : connections_)
        {
            entry.second->detachFromLoop();
        }
        connections_.clear();
    }

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    void setConnectionCallback(ConnectionCallback callback)
    {
        connection_callback_ = std::move(callback);
    }

    void setMessageCallback(MessageCallback callback)
    {
        message_callback_ = std::move(callback);
    }

    void run() { loop_.run(); }

private:
    void addConnection(int fd)
    {
        auto connection = std::make_shared<TcpConnection>(loop_, fd);
        connections_.emplace(fd, connection);

        connection->setConnectionCallback(connection_callback_);
        connection->setMessageCallback(message_callback_);
        connection->setCloseCallback(
            [this](const ConnectionPointer& closed_connection)
            {
                removeConnectionLater(closed_connection->fd());
            });
        connection->establish();
    }

    void removeConnectionLater(int fd)
    {
        loop_.defer(
            [this, fd]()
            {
                connections_.erase(fd);
            });
    }

    EventLoop& loop_;
    std::unique_ptr<Acceptor> acceptor_;
    std::unordered_map<int, ConnectionPointer> connections_;
    ConnectionCallback connection_callback_;
    MessageCallback message_callback_;
};
} // namespace codex_net
