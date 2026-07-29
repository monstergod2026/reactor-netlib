#include "Channel.h"
#include "EventLoop_v2.hpp"
#include <functional>
#include <memory>
class EventLoop;

using namespace my_server;
using func_msg = function<void(char*, ssize_t)>;
using func_close = function<void()>;
class TcpConnection
{
public:
    TcpConnection(int fd)
        : fd_(fd)
        , clientChannel_(new Channel(fd))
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
    }

    void Send(const string& response)
    {
        int len = send(fd_, response.c_str(), response.length(), 0);
        if (len < 0)
        {
            if (!(errno == EAGAIN || errno == EWOULDBLOCK))
            {
                CloseCallback_();
                return;
            }
        }
        else if ((size_t)len < response.length())
        {

            logMessage("Partial send: sent " + std::to_string(len) + " of " + std::to_string(response.length()));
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
    func_msg MessageCallback_;
    func_close CloseCallback_;
    func_close onConnection_;
    func_close onClose_;
};