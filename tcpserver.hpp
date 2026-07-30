#pragma once
#include "Acceptor.hpp"
#include "TcpConnection.hpp"
#include <unordered_map>
using MessageCallback = function<void(TcpConnection* conn, const std::string& msg)>;

using namespace std;

class TcpServer
{
public:
    TcpServer(int port, EventLoop* loop)
        : loop_(loop) //智能指针问题
        , acceptor_(make_unique<Acceptor>(port, loop_))
    {
        acceptor_->setnewConnectionCallback(
            [this](int fd)
            {
                TcpConnection* clientConnection = new TcpConnection(fd, this->loop_);
                clientConnection->setCloseCallback(
                    [this, clientConnection]()
                    {
                        this->loop_->deleteChannel(clientConnection->getChannel());
                        clientConnection->onClose();
                    });

                clientConnection->setMessageCallback(
                    [this, clientConnection](char* buffer, ssize_t bytesRead)
                    {
                        std::cout.write(buffer, bytesRead);

                        this->messagecallback_(clientConnection, std::string(buffer, bytesRead));
                    });
                clientConnection->setonConnection([]() { logMessage("连接建立"); });
                clientConnection->setonClose(
                    [clientConnection, this]()
                    {
                        int fd = clientConnection->fd();
                        this->loop_->SetRemoveCallBack(
                            [fd, this]()
                            {
                                auto it = this->tcpconns_.find(fd);
                                if (it != tcpconns_.end())
                                {
                                    delete it->second;
                                    this->tcpconns_.erase(it); // 从 map 移除
                                }
                            });
                    });
                //注册

                clientConnection->onConnection();
                this->loop_->addChannel(clientConnection->getChannel()); //先这样
                this->tcpconns_[fd] = clientConnection;
            }

        );
    }

    void Start() { loop_->Loop(); }
    void SetMessageCallback(MessageCallback messagecallback) { messagecallback_ = messagecallback; }

private:
    EventLoop* loop_;
    unique_ptr<Acceptor> acceptor_;
    unordered_map<int, TcpConnection*> tcpconns_;
    MessageCallback messagecallback_;
};