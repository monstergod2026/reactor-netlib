#include "acceptor.hpp"
#include "event_loop.hpp"
#include "tcp_server.hpp"
#include <memory>
#include <signal.h>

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
//             clientConnection->setonConnection([]() { LogMessage("连接建立"); });
//             clientConnection->setonClose([]() { LogMessage("断开连接"); });
//             //注册

//             clientConnection->onConnection();
//             ev->addChannel(clientConnection); //先这样
//         }

//     );

//     epollInstance->Loop();
//     return 0;
// }

namespace
{
EventLoop* g_main_loop = nullptr;
}
extern "C" void HandleSigInt(int)
{
    if (g_main_loop)
        g_main_loop->Quit();
}
int main()
{
    std::unique_ptr<EventLoop> loop = std::make_unique<EventLoop>();
    TcpServer server(8080, loop.get());
    server.SetMessageCallback([](TcpConnection* conn, const std::string& msg)
                              { conn->Send("server received: " + msg); });
    g_main_loop = loop.get();
    signal(SIGINT, HandleSigInt);

    server.Start();
}