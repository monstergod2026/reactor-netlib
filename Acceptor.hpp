
#pragma once
#include "Channel.h"
#include "EventLoop_v2.hpp"
#include "Sock.hpp"
#include <functional>
#include <memory>
using namespace my_server;
using func_t = std::function<void(int)>;

class Acceptor
{
public:
    Acceptor(int port, EventLoop* eventLoop)
        : sock_(std::make_unique<Sock>(port))
        , fd(sock_->getSockfd())
        , ListenChannel_(std::make_unique<Channel>(fd))
        , eventLoop_(eventLoop)
    {
        ListenChannel_->setReadCallback(
            [this]()
            {
                int fd = this->sock_->Accept();
                if (fd < 0)
                {
                    logMessage("Failed to accept new connection");
                    return;
                }
                SetNonBlock(fd); // 设置新连接为非阻塞模式
                this->onAccept(fd);
            }

        );

        eventLoop_->addChannel(ListenChannel_.get()); //完成注册
    }
    void setnewConnectionCallback(func_t cb) { newConnectionCallback_ = cb; }
    void onAccept(int fd)
    {
        if (newConnectionCallback_)
        {
            newConnectionCallback_(fd);
        }
    }

private:
    std::unique_ptr<Sock> sock_;
    int fd;
    std::unique_ptr<Channel> ListenChannel_;
    EventLoop* eventLoop_;
    func_t newConnectionCallback_;
};