#pragma once
#include "Sock.hpp"
#include <memory>
#include <sys/epoll.h>

const int MAX_EVENTS = 10;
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

        epoll_event event = {};
        event.events = EPOLLIN;            // 监听可读事件
        event.data.fd = sock->getSockfd(); // sockfd 是你监听的套接字
        if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, sock->getSockfd(), &event) == -1)
        {
            logMessage("Failed to add socket to epoll");
            exit(EPOLL_CTL_ERROR);
        }
    }

    ~Epoll() { close(epoll_fd); }

    void HandleEvents(int n)
    {
        for (int i = 0; i < n; ++i)
        {
            if (events[i].data.fd == sock->getSockfd())
            {
                // 处理新连接

                int fd = sock->Accept();
                if (fd < 0)
                {
                    logMessage("Failed to accept new connection");
                    continue;
                }
                SetNonBlock(fd); // 设置新连接为非阻塞模式

                // 将新连接的 fd 添加到 epoll 实例中
                epoll_event event = {};
                event.events = EPOLLIN; // 监听可读事件
                event.data.fd = fd;
                if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, fd, &event) == -1)
                {
                    logMessage("Failed to add new connection to epoll");
                    exit(EPOLL_CTL_ERROR);
                }
            }
            else
            {
                int fd = events[i].data.fd;

                char bufffer[1024] = {0};
                ssize_t bytesRead = recv(fd, bufffer, sizeof(bufffer) - 1, 0);
                if (bytesRead < 0)
                {
                    if (errno == EAGAIN || errno == EWOULDBLOCK)
                    {
                        continue;
                    }

                    logMessage("Failed to read from socket");
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                    close(fd);
                }
                else if (bytesRead == 0)
                {
                    // 客户端关闭连接
                    logMessage("Client disconnected");
                    epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                    close(fd);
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
                        if (errno == EAGAIN || errno == EWOULDBLOCK)
                        {
                            continue;
                        }
                        logMessage("Failed to send to socket");
                        epoll_ctl(epoll_fd, EPOLL_CTL_DEL, fd, nullptr);
                        close(fd);
                    }
                    else if ((size_t)len < response.length())
                    {

                        logMessage("Partial send: sent " + std::to_string(len) + " of " +
                                   std::to_string(response.length()));
                    }
                }
            }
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

private:
    int epoll_fd;
    int port;
    std::unique_ptr<Sock> sock;
    epoll_event events[MAX_EVENTS];
};