#pragma once

#include <functional>
#include <sys/epoll.h>
#include <utility>

namespace codex_net
{
class Channel
{
public:
    using EventCallback = std::function<void()>;

    explicit Channel(int fd) noexcept
        : fd_(fd)
    {
    }

    int fd() const noexcept { return fd_; }
    uint32_t events() const noexcept { return events_; }
    bool isRegistered() const noexcept { return registered_; }

    void setReadyEvents(uint32_t events) noexcept { ready_events_ = events; }
    void setRegistered(bool registered) noexcept { registered_ = registered; }

    void setReadCallback(EventCallback callback) { read_callback_ = std::move(callback); }
    void setWriteCallback(EventCallback callback) { write_callback_ = std::move(callback); }
    void setCloseCallback(EventCallback callback) { close_callback_ = std::move(callback); }
    void setErrorCallback(EventCallback callback) { error_callback_ = std::move(callback); }

    void enableReading() noexcept { events_ |= EPOLLIN | EPOLLRDHUP; }
    void enableWriting() noexcept { events_ |= EPOLLOUT; }
    void disableWriting() noexcept { events_ &= ~static_cast<uint32_t>(EPOLLOUT); }
    void disableAll() noexcept { events_ = 0; }

    void handleEvent()
    {
        if (ready_events_ & EPOLLERR)
        {
            if (error_callback_)
            {
                error_callback_();
            }
            return;
        }

        if ((ready_events_ & EPOLLHUP) && !(ready_events_ & EPOLLIN))
        {
            if (close_callback_)
            {
                close_callback_();
            }
            return;
        }

        if (ready_events_ & (EPOLLIN | EPOLLPRI | EPOLLRDHUP))
        {
            if (read_callback_)
            {
                read_callback_();
            }
        }

        if (ready_events_ & EPOLLOUT)
        {
            if (write_callback_)
            {
                write_callback_();
            }
        }
    }

private:
    int fd_;
    uint32_t events_ = 0;
    uint32_t ready_events_ = 0;
    bool registered_ = false;
    EventCallback read_callback_;
    EventCallback write_callback_;
    EventCallback close_callback_;
    EventCallback error_callback_;
};
} // namespace codex_net
