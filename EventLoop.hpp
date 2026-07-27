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
    EventLoop(int port = 8080)
        : _port(port)
        , sock(std::make_unique<Sock>(port))
        , poller_(std::make_unique<Poller>())
    {

        listenChannel = make_unique<Channel>(sock->getSockfd());

        listenChannel->setReadCallback(
            [this]()
            {
                // accept 逻辑，创建 clientChannel，调用 enableReading
                int fd = this->sock->Accept();
                if (fd < 0)
                {
                    logMessage("Failed to accept new connection");
                    return;
                }
                SetNonBlock(fd); // 设置新连接为非阻塞模式

                Channel* clientChannel = new Channel(fd);
                clientChannels[clientChannel->fd()] = clientChannel;
                clientChannel->setReadCallback(
                    [&, clientChannel]()
                    {
                        int fd = clientChannel->fd();
                        char bufffer[1024] = {0};
                        ssize_t bytesRead = recv(fd, bufffer, sizeof(bufffer) - 1, 0);
                        if (bytesRead < 0)
                        {
                            if (!(errno == EAGAIN || errno == EWOULDBLOCK))
                            {
                                removeChannel(clientChannel);
                                return;
                            }
                        }
                        else if (bytesRead == 0)
                        {
                            // 客户端关闭连接
                            logMessage("Client disconnected");
                            removeChannel(clientChannel);
                            return;
                        }
                        else
                        {
                            // 处理接收到的数据
                            std::cout.write(bufffer, bytesRead);
                            std::cout << std::endl;

                            //写入
                            std::string response = "server received: " + std::string(bufffer);

                            int len = send(fd, response.c_str(), response.length(), 0);
                            if (len < 0)
                            {
                                if (!(errno == EAGAIN || errno == EWOULDBLOCK))
                                {
                                    removeChannel(clientChannel);
                                    return;
                                }
                            }
                            else if ((size_t)len < response.length())
                            {

                                logMessage("Partial send: sent " + std::to_string(len) + " of " +
                                           std::to_string(response.length()));
                            }
                        }
                    });
                this->poller_->addChannel(clientChannel);
            });

        poller_->addChannel(listenChannel.get());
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
    void remove()
    {
        for (auto e : pendingRemovals)
        {
            int fd = e->fd();
            poller_->removeChannel(e);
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
    void removeChannel(Channel* Channel) { pendingRemovals.push_back(Channel); }

private:
    int _port;
    unique_ptr<Sock> sock;
    unique_ptr<Channel> listenChannel;
    vector<Channel*> pendingRemovals;
    unordered_map<int, my_server::Channel*> clientChannels;

    unique_ptr<Poller> poller_;
};