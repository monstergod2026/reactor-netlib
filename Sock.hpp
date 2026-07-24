#pragma once
#include "comm.hpp"
#include "err.hpp"
#include "log.hpp"
#include <arpa/inet.h>
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

const int backlog = 64;
class Sock
{
public:
    Sock(int port = 8080)
        : sockfd(-1)
        , _port(port)
    {
        //绑定套接字
        sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0)
        {
            logMessage("Failed to create socket");
            exit(SOCKET_CREATE_ERROR);
        }

        // 设置套接字选项，允许地址重用 ai辅助填写
        int opt = 1;
        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        {
            // 这里打印错误并退出，或者用你的 logMessage 记录
            logMessage("Failed to setsockopt");
            exit(SOCKET_OPT_ERROR); // 如果有定义这个错误码的话
        }

        SetNonBlock(sockfd); // 设置非阻塞模式

        //绑定端口
        sockaddr_in addr;
        addr.sin_family = AF_INET;
        addr.sin_port = htons(_port);
        addr.sin_addr.s_addr = INADDR_ANY;
        if (bind(sockfd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
        {
            logMessage("Failed to bind socket");
            exit(SOCKET_BIND_ERROR);
        }
        //监听套接字
        if (listen(sockfd, backlog) < 0)
        {
            logMessage("Failed to listen on socket");
            exit(SOCKET_LISTEN_ERROR);
        }
    }
    int Accept()
    {

        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(sockfd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0)
        {
            logMessage("Failed to accept connection");
            return -1; // 返回 -1 表示接受连接失败
        }
        return client_fd;
    }

    ~Sock()
    {
        if (sockfd != -1)
        {
            close(sockfd);
        }
    }

    int getSockfd() const { return sockfd; }

private:
    int sockfd;
    int _port;
};