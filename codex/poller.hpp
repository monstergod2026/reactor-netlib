#pragma once

#include "channel.hpp"
#include "common.hpp"

#include <array>
#include <cerrno>
#include <iostream>
#include <sys/epoll.h>
#include <unistd.h>
#include <vector>

namespace codex_net
{
class Poller
{
public:
    Poller()
        : epoll_fd_(::epoll_create1(EPOLL_CLOEXEC))
    {
        if (epoll_fd_ == -1)
        {
            ThrowSystemError("epoll_create1");
        }
    }

    ~Poller()
    {
        if (epoll_fd_ >= 0)
        {
            ::close(epoll_fd_);
        }
    }

    Poller(const Poller&) = delete;
    Poller& operator=(const Poller&) = delete;

    void addChannel(Channel& channel)
    {
        update(EPOLL_CTL_ADD, channel);
        channel.setRegistered(true);
    }

    void updateChannel(Channel& channel)
    {
        if (!channel.isRegistered())
        {
            addChannel(channel);
            return;
        }
        update(EPOLL_CTL_MOD, channel);
    }

    void removeChannel(Channel& channel) noexcept
    {
        if (!channel.isRegistered())
        {
            return;
        }

        if (::epoll_ctl(epoll_fd_, EPOLL_CTL_DEL, channel.fd(), nullptr) == -1 &&
            errno != ENOENT && errno != EBADF)
        {
            std::cerr << "epoll_ctl(DEL): " << errno << '\n';
        }
        channel.setRegistered(false);
    }

    std::vector<Channel*> poll(int timeout_ms)
    {
        int ready_count;
        do
        {
            ready_count = ::epoll_wait(epoll_fd_, events_.data(),
                                       static_cast<int>(events_.size()), timeout_ms);
        } while (ready_count == -1 && errno == EINTR);

        if (ready_count == -1)
        {
            ThrowSystemError("epoll_wait");
        }

        std::vector<Channel*> active_channels;
        active_channels.reserve(static_cast<std::size_t>(ready_count));
        for (int index = 0; index < ready_count; ++index)
        {
            auto* channel = static_cast<Channel*>(events_[index].data.ptr);
            channel->setReadyEvents(events_[index].events);
            active_channels.push_back(channel);
        }
        return active_channels;
    }

private:
    void update(int operation, Channel& channel)
    {
        epoll_event event{};
        event.events = channel.events();
        event.data.ptr = &channel;
        if (::epoll_ctl(epoll_fd_, operation, channel.fd(), &event) == -1)
        {
            ThrowSystemError("epoll_ctl");
        }
    }

    static constexpr std::size_t kMaxEvents = 64;
    int epoll_fd_;
    std::array<epoll_event, kMaxEvents> events_{};
};
} // namespace codex_net
