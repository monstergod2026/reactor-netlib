# reactor-netlib

基于 Reactor 模式的 C++ TCP 网络库。Linux + epoll，header-only，零第三方依赖。

## 功能

- Reactor 事件循环，epoll 边缘触发
- 4 字节网络序长度头协议编解码
- 多连接并发收发回显
- 延迟任务队列，安全处理回调中 delete this
- SIGINT 优雅退出，析构链完整执行，端口立即释放

## 编译运行

```
g++ -std=c++17 -Wall main.cc -o reactor_server && ./reactor_server
```

监听 8080 端口。Ctrl+C 退出，日志打印释放的连接数。

## 架构

```
main.cc
 └── TcpServer
      ├── Acceptor
      ├── TcpConnection (×N)
      │    ├── Channel
      │    └── LengthFieldCodec
      └── EventLoop
           └── Poller
```

main.cc 创建 EventLoop 和 TcpServer。

TcpServer 组装全部组件，持有 Acceptor 和所有 TcpConnection，是连接所有权的最终持有者。

Acceptor 监听 socket 并批量 accept，回调 TcpServer 创建连接。

TcpConnection 管理一条连接的全生命周期——收数据、拆包、回调业务、发送响应。持有 Channel 和 fd 所有权，fd 由析构走 RAII 关闭。

Channel 封装 fd 和事件回调，事件就绪时分派到上层。

EventLoop 事件循环主驱动——收事件、分派、执行延迟任务。只管理 epoll 注册，不持有 fd 或 Channel 所有权。

Poller 封装 epoll 增删查，对上暴露统一 Channel 接口。

LengthFieldCodec 4 字节网络序长度头编解码，htonl/ntohl 转换，memcpy 避对齐。

## 核心设计

**所有权链。** TcpServer → TcpConnection → Channel + fd，三级单向持有。EventLoop 不参与所有权。fd 关闭集中在 TcpConnection 析构，避免二次 close 误关复用 fd。

**延迟删除。** 回调中不能原地 delete this。删除操作推入 pendingFunctors_ 队列，本轮事件处理完毕后统一执行。

**优雅退出。** atomic<bool> quit_ 加 SIGINT handler。handler 仅 store 标志位（async-signal-safe），epoll_wait 被 EINTR 打断后 Loop 检查退出，~TcpServer() 遍历清理全部连接。

## 协议

`[4 字节 body 长度（网络序）][body]`。发送端 htonl 编码，接收端 ntohl 解码后等齐 body 再提交。示例——发送 "hello"（5 字节）：\x00\x00\x00\x05hello。