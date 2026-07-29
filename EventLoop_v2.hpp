#pragma once

#include "Channel.h"
#include "Poller.hpp"
#include "Sock.hpp"
#include "TcpConnection.hpp"
#include <memory>
#include <sys/epoll.h>
#include <unordered_map>
#include <vector>
using RemoveCallBack = function<void()>;
using PendingFunctor = function<void()>;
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

    void addChannel(Channel* ch)
    {
        clientConnections[ch->fd()] = ch;
        poller_->addChannel(ch);
    }
    void updateChannel(Channel* ch) { poller_->updateChannel(ch); }
    void removeChannel(Channel* ch) { poller_->removeChannel(ch); }
    void remove()
    {
        for (auto e : pendingRemovals)
        {
            int fd = e->fd();
            removeChannel(e);
            auto it = clientConnections.find(fd);
            if (it != clientConnections.end())
            {
                clientConnections.erase(it); // 从 map 移除
            }
        }
        pendingRemovals.clear();

        for (auto e : pendingfunctors_)
        {
            e();
        }
        pendingfunctors_.clear();
    }
    void deleteChannel(Channel* ch) { pendingRemovals.push_back(ch); }
    void SetRemoveCallBack(RemoveCallBack cb) { pendingfunctors_.push_back(cb); }

private:
    vector<Channel*> pendingRemovals;
    unordered_map<int, Channel*> clientConnections;

    unique_ptr<Poller> poller_;
    // RemoveCallBack removecallback_;
    vector<PendingFunctor> pendingfunctors_;
};