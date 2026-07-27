#pragma once
#include "err.hpp"
#include "log.hpp"
#include <functional>
#include <sys/epoll.h>

namespace my_server
{
using funt_t = std::function<void()>;
class Channel
{
public:
    Channel(int fd);
    ~Channel();

    void setReadCallback(funt_t cb);
    void disableReading();
    void handleEvent();
    int fd() const;
    void setRevents(int revents);
    int events() const { return _events; }
    void setRegistered(bool registered) { _isRegistered = registered; }
    bool isRegistered() const { return _isRegistered; }

private:
    int _fd;
    int _events;
    int _revents;
    bool _isRegistered;
    funt_t _readCallback;
};
} // namespace my_server