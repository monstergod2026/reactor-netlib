
#include "Channel.h"
#include "Epoll.hpp"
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
    std::unique_ptr<Epoll> epollInstance = std::make_unique<Epoll>(port);
    epollInstance->run();
    return 0;
}

// //// 监听 fd 的 Channel
// Channel listenChannel(listenFd);
// listenChannel.setReadCallback([&]() {
//     // accept 逻辑，创建 clientChannel，调用 enableReading
// });

// listenChannel.enableReading(epollFd);  // 传入 epollFd

// // epoll_wait 循环中
// for (int i = 0; i < n; ++i) {
//     Channel* ch = static_cast<Channel*>(events[i].data.ptr);
//     ch->setRevents(events[i].events);
//     ch->handleEvent();
// }