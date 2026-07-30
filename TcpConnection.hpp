#pragma once
#include "Channel.h"
#include "EventLoop_v2.hpp"
#include <functional>
#include <memory>

using namespace my_server;
using func_msg = function<void(char*, ssize_t)>;
using func_close = function<void()>;
class TcpConnection
{
public:
    TcpConnection(int fd, EventLoop* loop)
        : fd_(fd)
        , clientChannel_(new Channel(fd))
        , loop_(loop)
    {

        clientChannel_->setReadCallback(
            [this]()
            {
                int fd = this->clientChannel_->fd();
                char buffer[1024] = {0};
                ssize_t bytesRead = recv(fd, buffer, sizeof(buffer) - 1, 0);
                if (bytesRead < 0)
                {
                    if (!(errno == EAGAIN || errno == EWOULDBLOCK))
                    {
                        CloseCallback_();
                        return;
                    }
                }
                else if (bytesRead == 0)
                {
                    // 客户端关闭连接
                    logMessage("Client disconnected");
                    CloseCallback_();
                    return;
                }
                else
                {
                    // 处理接收到的数据

                    MessageCallback_(buffer, bytesRead);
                }
            });
        clientChannel_->SetWriteCallback([this]() { this->SendMessage(); }

        );
    }

    void Send(const string& response)
    {
        if (outputBuffer_.size() > 0)
        {
            outputBuffer_ += response;
        }
        else
        {
            outputBuffer_ += response;
            SendMessage();
        }
    }
    void SendMessage()
    {
        int len = send(fd_, outputBuffer_.c_str(), outputBuffer_.length(), MSG_NOSIGNAL);
        if (len < 0)
        {
            if (!(errno == EAGAIN || errno == EWOULDBLOCK))
            {
                CloseCallback_();
                return;
            }
            clientChannel_->enableWriting();
            loop_->updateChannel(clientChannel_);
        }
        else if ((size_t)len < outputBuffer_.length())
        {

            logMessage("Partial send: sent " + std::to_string(len) + " of " + std::to_string(outputBuffer_.length()));
            outputBuffer_ = outputBuffer_.substr(len);
            clientChannel_->enableWriting();
            loop_->updateChannel(clientChannel_);
        }
        else
        {
            outputBuffer_.clear();
            clientChannel_->disableWriting();
            loop_->updateChannel(clientChannel_);
        }
    }
    int fd() { return fd_; }
    Channel* getChannel() { return clientChannel_; }
    void setMessageCallback(func_msg cb) { MessageCallback_ = cb; }
    void setCloseCallback(func_close cb) { CloseCallback_ = cb; }
    void setonConnection(func_close cb) { onConnection_ = cb; }
    void setonClose(func_close cb) { onClose_ = cb; }
    void onClose()
    {
        if (onClose_)
        {
            onClose_();
        }
    }

    void onConnection()
    {
        if (onConnection_)
        {
            onConnection_();
        }
    }
    ~TcpConnection()
    {
        delete clientChannel_;
        close(fd_);
    }
    // private
private:
    int fd_;
    Channel* clientChannel_;
    EventLoop* loop_;
    std::string outputBuffer_;
    func_msg MessageCallback_;
    func_close CloseCallback_;
    func_close onConnection_;
    func_close onClose_;
};