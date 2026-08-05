#pragma once

#include "channel.hpp"
#include "common.hpp"
#include "poller.hpp"

#include <cerrno>
#include <cstdint>
#include <functional>
#include <memory>
#include <sys/eventfd.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace codex_net
{
class EventLoop
{
public:
    using Task = std::function<void()>;

    EventLoop()
        : quit_event_fd_(::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC))
    {
        if (quit_event_fd_ == -1)
        {
            ThrowSystemError("eventfd");
        }

        quit_channel_ = std::make_unique<Channel>(quit_event_fd_);
        quit_channel_->setReadCallback([this]() { handleQuitEvent(); });
        quit_channel_->enableReading();
        poller_.addChannel(*quit_channel_);
    }

    ~EventLoop()
    {
        if (quit_channel_)
        {
            poller_.removeChannel(*quit_channel_);
        }
        if (quit_event_fd_ >= 0)
        {
            ::close(quit_event_fd_);
        }
    }

    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    void run()
    {
        while (!quit_requested_)
        {
            const auto active_channels = poller_.poll(-1);
            for (Channel* channel : active_channels)
            {
                channel->handleEvent();
            }
            runDeferredTasks();
        }
    }

    void requestQuit() noexcept
    {
        const uint64_t one = 1;
        const ssize_t ignored = ::write(quit_event_fd_, &one, sizeof(one));
        (void)ignored;
    }

    int quitEventFd() const noexcept { return quit_event_fd_; }

    void addChannel(Channel& channel) { poller_.addChannel(channel); }
    void updateChannel(Channel& channel) { poller_.updateChannel(channel); }
    void removeChannel(Channel& channel) noexcept { poller_.removeChannel(channel); }

    void defer(Task task) { deferred_tasks_.push_back(std::move(task)); }

private:
    void handleQuitEvent() noexcept
    {
        uint64_t value;
        while (::read(quit_event_fd_, &value, sizeof(value)) == sizeof(value))
        {
        }
        quit_requested_ = true;
    }

    void runDeferredTasks()
    {
        std::vector<Task> tasks;
        tasks.swap(deferred_tasks_);
        for (auto& task : tasks)
        {
            task();
        }
    }

    Poller poller_;
    int quit_event_fd_;
    std::unique_ptr<Channel> quit_channel_;
    bool quit_requested_ = false;
    std::vector<Task> deferred_tasks_;
};
} // namespace codex_net
