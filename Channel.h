#pragma once
#include "Epoll.hpp"
#include <functional>
namespace my_server
{
using funt_t = std::function<void()>;
class Channel
{
public:
    Channel(int fd);
    ~Channel();

    void setReadCallback(funt_t cb);
    void enableReading(int epollFd);
    void handleEvent();

private:
    int _fd;
    int _events;
    int _revents;
    bool _isRegistered;
    funt_t _readCallback;
};
} // namespace my_server