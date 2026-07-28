#pragma once

#include "Channel.h"
#include "Poller.hpp"
#include "Sock.hpp"

#include <memory>
#include <sys/epoll.h>
#include <unordered_map>
#include <vector>
using namespace my_server;
using namespace std;
class EventLoop
{
public:
    EventLoop()
        : poller_(std::make_unique<Poller>())
    {
    }

    ~EventLoop() { remove(); }

    void HandleEvents(int n)
    {
        for (int i = 0; i < n; ++i)
        {
            Channel* ch = static_cast<Channel*>(poller_->getEvents()[i].data.ptr);
            ch->setRevents(poller_->getEvents()[i].events);
            ch->handleEvent();
        }
    }
    void Start(int timeout)
    {
        int n = poller_->poll(timeout);

        if (n == -1)
        {
            logMessage("epoll_wait failed");
            exit(EPOLL_WAIT_ERROR);
        }
        switch (n)
        {
        case 0:
            // 没有事件发生，继续等待
            break;
        case -1:
            // 处理错误或超时
            break;
        default:
            HandleEvents(n);
            break;
        }
    }
    void Loop()
    {
        int timeout = -1; // 无限等待

        while (true)
        {
            Start(timeout);
            remove();
        }
    }
    // void updateChannel(Channel* channel) {}

    void addChannel(Channel* ch) { poller_->addChannel(ch); }
    void updateChannel(Channel* ch) { poller_->updateChannel(ch); }
    void removeChannel(Channel* ch) { poller_->removeChannel(ch); }
    void remove()
    {
        for (auto e : pendingRemovals)
        {
            int fd = e->fd();
            removeChannel(e);
            auto it = clientChannels.find(fd);
            if (it != clientChannels.end())
            {
                delete it->second;        // 释放 Channel 对象
                clientChannels.erase(it); // 从 map 移除
            }
            close(fd);
        }
        pendingRemovals.clear();
    }
    void deleteChannel(Channel* Channel) { pendingRemovals.push_back(Channel); }

private:
    vector<Channel*> pendingRemovals;
    unordered_map<int, my_server::Channel*> clientChannels;

    unique_ptr<Poller> poller_;
};