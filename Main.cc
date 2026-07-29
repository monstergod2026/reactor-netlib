#include "Acceptor.hpp"
#include "EventLoop_v2.hpp"
#include "tcpserver.hpp"
#include <memory>

// int main()
// {
//     int port = 8080; // 你想监听的端口
//     std::unique_ptr<EventLoop> epollInstance = std::make_unique<EventLoop>();
//     std::unique_ptr<Acceptor> AcceptorInstance = std::make_unique<Acceptor>(port, epollInstance.get());
//     EventLoop* ev = epollInstance.get();
//     AcceptorInstance->setnewConnectionCallback(
//         [ev](int fd)
//         {
//             TcpConnection* clientConnection = new TcpConnection(fd);
//             clientConnection->setCloseCallback([ev, clientConnection]() { ev->deleteChannel(clientConnection); });
//             clientConnection->setMessageCallback(
//                 [clientConnection](char* buffer, ssize_t bytesRead)
//                 {
//                     std::cout.write(buffer, bytesRead);
//                     string response = "server received: " + std::string(buffer, bytesRead);
//                     clientConnection->Send(response); //发送
//                 });
//             clientConnection->setonConnection([]() { logMessage("连接建立"); });
//             clientConnection->setonClose([]() { logMessage("断开连接"); });
//             //注册

//             clientConnection->onConnection();
//             ev->addChannel(clientConnection); //先这样
//         }

//     );

//     epollInstance->Loop();
//     return 0;
// }

int main()
{
    std::unique_ptr<EventLoop> loop = std::make_unique<EventLoop>();
    TcpServer server(8080, loop.get());
    server.SetMessageCallback([](TcpConnection* conn, const std::string& msg)
                              { conn->Send("server received: " + msg); });
    server.Start();
}