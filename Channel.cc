#include "Channel.h"

using namespace my_server;

Channel::Channel(int fd)
    : _fd(fd)
    , _events(EPOLLIN)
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