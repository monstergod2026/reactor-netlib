#pragma once
#include "Channel.h"
#include "Sock.hpp"
#include <memory>
#include <sys/epoll.h>
#include <unordered_map>
const int MAX_EVENTS = 10;
using namespace my_server;
using namespace std;
class Epoll
{
public:
    Epoll(int port = 8080)
        : epoll_fd(-1)
        , sock(std::make_unique<Sock>(port))
        , port(port)
    {
        //新版写法 目前推荐写法
        epoll_fd = epoll_create1(0);

        //旧版写法 目前不推荐使用 因为已经放弃使用
        // epoll_fd = epoll_create(128);

        if (epoll_fd == -1)
        {
            logMessage("Failed to create epoll instance");
            exit(EPOLL_CREATE_ERROR);
        }

        listenChannel = std::make_unique<Channel>(sock->getSockfd());

        listenChannel->setReadCallback(
            [&]()
            {
                // accept 逻辑，创建 clientChannel，调用 enableReading
                int fd = sock->Accept();
                if (fd < 0)
                {
                    logMessage("Failed to accept new connection");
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
                                removeChannel(fd);
                            }
                        }
                        else if (bytesRead == 0)
                        {
                            // 客户端关闭连接
                            logMessage("Client disconnected");
                            removeChannel(fd);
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
                                    removeChannel(fd);
                                }
                            }
                            else if ((size_t)len < response.length())
                            {

                                logMessage("Partial send: sent " + std::to_string(len) + " of " +
                                           std::to_string(response.length()));
                            }
                        }
                    });
                clientChannel->enableReading(epoll_fd);
            });

        listenChannel->enableReading(epoll_fd);
    }

    ~Epoll() { close(epoll_fd); }

    void HandleEvents(int n)
    {
        for (int i = 0; i < n; ++i)
        {
            Channel* ch = static_cast<Channel*>(events[i].data.ptr);
            ch->setRevents(events[i].events);
            ch->handleEvent();
        }
    }

    void run()
    {
        int timeout = -1; // 无限等待
        while (true)
        {

            int n = epoll_wait(epoll_fd, events, MAX_EVENTS, timeout);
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
    }
    void removeChannel(int fd)
    {
        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
        close(fd);
        auto it = clientChannels.find(fd);
        if (it != clientChannels.end())
        {
            delete it->second;        // 释放 Channel 对象
            clientChannels.erase(it); // 从 map 移除
        }
    }

private:
    int epoll_fd;
    int port;
    std::unique_ptr<Sock> sock;
    std::unique_ptr<Channel> listenChannel;
    epoll_event events[MAX_EVENTS];

    std::unordered_map<int, my_server::Channel*> clientChannels;
};