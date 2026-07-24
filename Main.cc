
#include "Epoll.hpp"
#include <memory>
int main()
{
    int port = 8080; // 你想监听的端口
    std::unique_ptr<Epoll> epollInstance = std::make_unique<Epoll>(port);
    epollInstance->run();
    return 0;
}