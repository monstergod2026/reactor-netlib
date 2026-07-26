#include "Channel.h"

using namespace my_server;

Channel::Channel(int fd)
    : _fd(fd)
    , _events(0)
    , _revents(0)
    , _isRegistered(false)
    , _readCallback(nullptr)
{
}
Channel::~Channel() = default;

void Channel::setReadCallback(funt_t cb)
{
    _readCallback = std::move(cb);
}
void Channel::enableReading(int epollFd)
{
    _events |= EPOLLIN;
    epoll_event event;
    event.events = _events;
    event.data.ptr = this;
    int op = _isRegistered ? EPOLL_CTL_MOD : EPOLL_CTL_ADD;
    if (epoll_ctl(epollFd, op, _fd, &event) == -1)
    {
        logMessage("Failed to add fd to epoll");
        exit(EPOLL_CTL_ERROR);
    }
    _isRegistered = true;
}

void Channel::disableReading(int epollFd)
{
    _events &= ~EPOLLIN; // 清除 EPOLLIN 标志
    epoll_event event;
    event.events = _events;
    event.data.ptr = this;
    if (epoll_ctl(epollFd, EPOLL_CTL_MOD, _fd, &event) == -1)
    {
        logMessage("Failed to disable reading");
    }
}

void Channel::handleEvent()
{
    if (_revents & EPOLLIN)
    {
        if (_readCallback)
            _readCallback();
    }
    // 后续可以扩展处理 EPOLLOUT、EPOLLERR 等
}

int Channel::fd() const
{
    return _fd;
}
void Channel::setRevents(int revents)
{
    _revents = revents;
}