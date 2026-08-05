#pragma once

#include "channel.hpp"
#include "common.hpp"
#include "event_loop.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <functional>
#include <memory>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

namespace codex_net
{
class Acceptor
{
public:
    using NewConnectionCallback = std::function<void(int)>;

    Acceptor(EventLoop& loop, uint16_t port)
        : loop_(loop)
        , listen_fd_(createListeningSocket(port))
        , channel_(std::make_unique<Channel>(listen_fd_))
    {
        channel_->setReadCallback([this]() { handleRead(); });
        channel_->enableReading();
        loop_.addChannel(*channel_);
    }

    ~Acceptor()
    {
        if (channel_)
        {
            loop_.removeChannel(*channel_);
        }
        if (listen_fd_ >= 0)
        {
            ::close(listen_fd_);
        }
    }

    Acceptor(const Acceptor&) = delete;
    Acceptor& operator=(const Acceptor&) = delete;

    void setNewConnectionCallback(NewConnectionCallback callback)
    {
        new_connection_callback_ = std::move(callback);
    }

private:
    static int createListeningSocket(uint16_t port)
    {
        const int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
        if (fd == -1)
        {
            ThrowSystemError("socket");
        }

        const int reuse_address = 1;
        if (::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR,
                         &reuse_address, sizeof(reuse_address)) == -1)
        {
            const int saved_errno = errno;
            ::close(fd);
            errno = saved_errno;
            ThrowSystemError("setsockopt(SO_REUSEADDR)");
        }

        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_ANY);
        address.sin_port = htons(port);

        if (::bind(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == -1 ||
            ::listen(fd, kListenBacklog) == -1)
        {
            const int saved_errno = errno;
            ::close(fd);
            errno = saved_errno;
            ThrowSystemError("bind/listen");
        }
        return fd;
    }

    void handleRead()
    {
        while (true)
        {
            const int client_fd = ::accept4(listen_fd_, nullptr, nullptr,
                                            SOCK_NONBLOCK | SOCK_CLOEXEC);
            if (client_fd >= 0)
            {
                if (new_connection_callback_)
                {
                    try
                    {
                        new_connection_callback_(client_fd);
                    }
                    catch (...)
                    {
                        ::close(client_fd);
                        throw;
                    }
                }
                else
                {
                    ::close(client_fd);
                }
                continue;
            }

            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                return;
            }
            ThrowSystemError("accept4");
        }
    }

    static constexpr int kListenBacklog = 128;
    EventLoop& loop_;
    int listen_fd_;
    std::unique_ptr<Channel> channel_;
    NewConnectionCallback new_connection_callback_;
};
} // namespace codex_net
