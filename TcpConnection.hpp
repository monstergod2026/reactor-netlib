#include "Channel.h"
#include "EventLoop_v2.hpp"
#include <functional>
#include <memory>
class EventLoop;

using namespace my_server;
using func_msg = function<void(char*, ssize_t)>;
using func_close = function<void(Channel*)>;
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
                        CloseCallback_(this->clientChannel_);
                        return;
                    }
                }
                else if (bytesRead == 0)
                {
                    // 客户端关闭连接
                    logMessage("Client disconnected");
                    CloseCallback_(this->clientChannel_);
                    return;
                }
                else
                {
                    // 处理接收到的数据

                    MessageCallback_(buffer, bytesRead);
                }
                // std::cout << std::endl;
                // std::cout.write(buffer, bytesRead);

                // 写入
                // std::string response = "server received: " + std::string(buffer);

                // int len = send(fd, response.c_str(), response.length(), 0);
                // if (len < 0)
                // {
                //     if (!(errno == EAGAIN || errno == EWOULDBLOCK))
                //     {
                //         CloseCallback_(this->clientChannel_);
                //         return;
                //     }
                // }
                // else if ((size_t)len < response.length())
                // {

                //     logMessage("Partial send: sent " + std::to_string(len) + " of " +
                //                std::to_string(response.length()));
                // }
            });
    }

    void Send(string& response)
    {
        int len = send(fd_, response.c_str(), response.length(), 0);
        if (len < 0)
        {
            if (!(errno == EAGAIN || errno == EWOULDBLOCK))
            {
                CloseCallback_(this->clientChannel_);
                return;
            }
        }
        else if ((size_t)len < response.length())
        {

            logMessage("Partial send: sent " + std::to_string(len) + " of " + std::to_string(response.length()));
        }
    }
    void setMessageCallback(func_msg cb) { MessageCallback_ = cb; }
    void setCloseCallback(func_close cb) { CloseCallback_ = cb; }

    // private
public:
    int fd_;
    Channel* clientChannel_;
    func_msg MessageCallback_;
    func_close CloseCallback_;
};