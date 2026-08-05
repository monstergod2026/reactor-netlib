#include "event_loop.hpp"
#include "tcp_server.hpp"

#include <cerrno>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>
#include <unistd.h>

namespace
{
volatile std::sig_atomic_t g_quit_event_fd = -1;

void HandleTerminationSignal(int) noexcept
{
    const int saved_errno = errno;
    const uint64_t one = 1;
    if (g_quit_event_fd >= 0)
    {
        const ssize_t ignored = ::write(g_quit_event_fd, &one, sizeof(one));
        (void)ignored;
    }
    errno = saved_errno;
}

void InstallSignalHandlers()
{
    struct sigaction action
    {
    };
    action.sa_handler = HandleTerminationSignal;
    ::sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (::sigaction(SIGINT, &action, nullptr) == -1 ||
        ::sigaction(SIGTERM, &action, nullptr) == -1)
    {
        codex_net::ThrowSystemError("sigaction");
    }
}
} // namespace

int main()
{
    try
    {
        InstallSignalHandlers();

        codex_net::EventLoop loop;
        g_quit_event_fd = loop.quitEventFd();

        codex_net::TcpServer server(loop, 8080);
        server.setConnectionCallback(
            [](const codex_net::TcpConnection::Pointer& connection)
            {
                std::cout << "connected: fd=" << connection->fd() << '\n';
            });
        server.setMessageCallback(
            [](const codex_net::TcpConnection::Pointer& connection,
               const std::string& message)
            {
                connection->send("server received: " + message);
            });

        std::cout << "reactor server listening on 0.0.0.0:8080\n";
        server.run();
        g_quit_event_fd = -1;
        std::cout << "reactor server stopped gracefully\n";
    }
    catch (const std::exception& error)
    {
        std::cerr << "fatal: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
