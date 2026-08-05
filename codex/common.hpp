#pragma once

#include <cerrno>
#include <fcntl.h>
#include <system_error>

namespace codex_net
{
inline void ThrowSystemError(const char* operation)
{
    throw std::system_error(errno, std::generic_category(), operation);
}

inline void SetNonBlocking(int fd)
{
    const int flags = ::fcntl(fd, F_GETFL, 0);
    if (flags == -1)
    {
        ThrowSystemError("fcntl(F_GETFL)");
    }
    if (::fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        ThrowSystemError("fcntl(F_SETFL)");
    }
}
} // namespace codex_net
