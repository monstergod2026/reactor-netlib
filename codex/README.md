# Codex Reactor 对照实现

这是一份独立的对照版本，不替代项目根目录中的本人实现。它保持单线程 Reactor 和固定长度协议，但采用另一套组织与命名方式，方便比较设计取舍。

## 命名约定

- 类型：`PascalCase`；
- 方法和局部变量：`lowerCamelCase`；
- 私有成员：`lower_snake_case_`；
- 常量：`kPascalCase`；
- 文件：`snake_case.hpp`。

## 结构

- `Channel`：保存 fd、关注事件和回调；
- `Poller`：只封装 epoll；
- `EventLoop`：事件分发、延迟任务和退出唤醒；
- `Acceptor`：监听 socket 与批量 accept；
- `LengthFieldCodec`：4 字节网络序长度头的编码和解码；
- `TcpConnection`：连接状态、输入输出缓冲和收发；
- `TcpServer`：连接所有权和业务回调组装。

连接由 `TcpServer` 中的 `shared_ptr` 管理。关闭事件先从 epoll 移除 Channel，再通过 EventLoop 延迟删除连接，避免在回调栈中销毁自己。

`SIGINT` 和 `SIGTERM` 会向 `eventfd` 写入退出通知，唤醒阻塞在 `epoll_wait` 的 EventLoop。循环退出后，TcpServer、连接、Acceptor和Poller按所有权顺序释放。

## 编译与运行

```bash
make
./reactor_server_codex
```

按 `Ctrl+C` 可观察优雅退出。

协议的请求和响应均采用：

```text
4字节网络序消息长度 + 消息体
```

这份代码刻意保留了和本人版本相同的核心题目，但没有追求线程池、定时器、连接超时或生产级性能。
