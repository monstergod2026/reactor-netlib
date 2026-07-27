#pragma once
#include "Channel.h"
#include "err.hpp"
#include "log.hpp"
#include <sys/epoll.h>
#include <unistd.h>
using namespace std;
const int MAX_EVENTS = 10;
using my_server::Channel;
class Channel;
class Poller
{
public:
    Poller()
        : epoll_fd(epoll_create1(0))
    {
        if (epoll_fd == -1)
        {
            logMessage("Failed to create epoll instance");
            exit(EPOLL_CREATE_ERROR);
        }
    }
    ~Poller() { close(epoll_fd); }

    void addChannel(Channel* ch)
    {
        int fd = ch->fd();
        epoll_event event;
        event.events = ch->events();
        event.data.ptr = ch;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) == -1)
        {
            logMessage("Failed to add fd to epoll");
            exit(EPOLL_CTL_ERROR);
        }
        ch->setRegistered(true);
    }
    void updateChannel(Channel* ch)
    {

        int fd = ch->fd();
        epoll_event event;
        event.events = ch->events();
        event.data.ptr = ch;
        if (epoll_ctl(epoll_fd, EPOLL_CTL_MOD, fd, &event) == -1)
        {
            logMessage("Failed to add fd to epoll");
            exit(EPOLL_CTL_ERROR);
        }
    }
    void removeChannel(Channel* ch)
    {
        int fd = ch->fd();
        if (epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr) == -1)
        {
            logMessage("Failed to remove fd from epoll");
        }
    }

    // 返回就绪事件数量，就绪事件列表存在内部 events_ 里
    int poll(int timeout) { return epoll_wait(epoll_fd, events, MAX_EVENTS, timeout); }

    epoll_event* getEvents() { return events; }

private:
    int epoll_fd;
    epoll_event events[MAX_EVENTS];
};