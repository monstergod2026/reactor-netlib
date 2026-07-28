#include "Acceptor.hpp"
#include "EventLoop_v2.hpp"
#include "TcpConnection.hpp"
#include <memory>

// int main()
// {
//     int port = 8080; // 你想监听的端口
//     std::unique_ptr<Epoll> epollInstance = std::make_unique<Epoll>(port);
//     epollInstance->run();
//     return 0;
// }

int main()
{
    int port = 8080; // 你想监听的端口
    std::unique_ptr<EventLoop> epollInstance = std::make_unique<EventLoop>();
    std::unique_ptr<Acceptor> AcceptorInstance = std::make_unique<Acceptor>(port, epollInstance.get());
    EventLoop* ev = epollInstance.get();
    AcceptorInstance->setnewConnectionCallback(
        [ev](int fd)
        {
            TcpConnection* clientConnection = new TcpConnection(fd);
            clientConnection->setCloseCallback([ev, clientConnection](Channel* channel)
                                               { ev->deleteChannel(clientConnection->clientChannel_); });
            clientConnection->setMessageCallback(
                [clientConnection](char* buffer, ssize_t bytesRead)
                {
                    std::cout.write(buffer, bytesRead);
                    string response = "server received: " + std::string(buffer);
                    clientConnection->Send(response); //发送
                });

            //注册?
            ev->addChannel(clientConnection->clientChannel_); //先这样
        }

    );

    epollInstance->Loop();
    return 0;
}

// //// 监听 fd 的 Channel
