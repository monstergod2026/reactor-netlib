#pragma once

#include "channel.hpp"
#include "event_loop.hpp"
#include "length_field_codec.hpp"

#include <array>
#include <cerrno>
#include <cstddef>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

namespace codex_net
{
class TcpConnection : public std::enable_shared_from_this<TcpConnection>
{
public:
    using Pointer = std::shared_ptr<TcpConnection>;
    using ConnectionCallback = std::function<void(const Pointer&)>;
    using MessageCallback = std::function<void(const Pointer&, const std::string&)>;
    using CloseCallback = std::function<void(const Pointer&)>;
    using WriteCompleteCallback = std::function<void(const Pointer&)>;

    TcpConnection(EventLoop& loop, int fd)
        : loop_(loop)
        , fd_(fd)
        , channel_(std::make_unique<Channel>(fd))
    {
        channel_->setReadCallback([this]() { handleRead(); });
        channel_->setWriteCallback([this]() { handleWrite(); });
        channel_->setCloseCallback([this]() { handleClose(); });
        channel_->setErrorCallback([this]() { handleError(); });
    }

    ~TcpConnection()
    {
        if (channel_ && channel_->isRegistered())
        {
            loop_.removeChannel(*channel_);
        }
        if (fd_ >= 0)
        {
            ::close(fd_);
        }
    }

    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    int fd() const noexcept { return fd_; }

    void setConnectionCallback(ConnectionCallback callback)
    {
        connection_callback_ = std::move(callback);
    }

    void setMessageCallback(MessageCallback callback)
    {
        message_callback_ = std::move(callback);
    }

    void setCloseCallback(CloseCallback callback)
    {
        close_callback_ = std::move(callback);
    }

    void setWriteCompleteCallback(WriteCompleteCallback callback)
    {
        write_complete_callback_ = std::move(callback);
    }

    void establish()
    {
        state_ = State::kConnected;
        channel_->enableReading();
        loop_.addChannel(*channel_);
        if (connection_callback_)
        {
            connection_callback_(shared_from_this());
        }
    }

    void send(std::string_view payload)
    {
        if (state_ != State::kConnected)
        {
            return;
        }

        std::string frame = codec_.encode(payload);
        if (pendingOutputBytes() > kMaxPendingOutputBytes - frame.size())
        {
            handleClose();
            return;
        }

        compactOutputBufferIfNeeded();
        output_buffer_.append(frame);
        handleWrite();
    }

    void detachFromLoop() noexcept
    {
        if (state_ == State::kDisconnected)
        {
            return;
        }
        state_ = State::kDisconnected;
        channel_->disableAll();
        loop_.removeChannel(*channel_);
    }

private:
    enum class State
    {
        kConnecting,
        kConnected,
        kDisconnected
    };

    void handleRead()
    {
        if (state_ != State::kConnected)
        {
            return;
        }

        std::array<char, kReadBufferSize> buffer{};
        while (true)
        {
            const ssize_t bytes_read = ::recv(fd_, buffer.data(), buffer.size(), 0);
            if (bytes_read > 0)
            {
                input_buffer_.append(buffer.data(), static_cast<std::size_t>(bytes_read));
                if (!dispatchCompleteFrames())
                {
                    return;
                }
                continue;
            }

            if (bytes_read == 0)
            {
                if (!input_buffer_.empty())
                {
                    std::cerr << "discarding incomplete frame on fd " << fd_ << '\n';
                    input_buffer_.clear();
                }
                handleClose();
                return;
            }

            if (errno == EINTR)
            {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                return;
            }
            handleError();
            return;
        }
    }

    bool dispatchCompleteFrames()
    {
        while (state_ == State::kConnected)
        {
            DecodeResult result = codec_.tryDecode(input_buffer_);
            if (result.status == DecodeStatus::kNeedMoreData)
            {
                return true;
            }
            if (result.status == DecodeStatus::kProtocolError)
            {
                std::cerr << "protocol error on fd " << fd_ << '\n';
                handleClose();
                return false;
            }
            if (message_callback_)
            {
                message_callback_(shared_from_this(), result.payload);
            }
        }
        return false;
    }

    void handleWrite()
    {
        if (state_ != State::kConnected)
        {
            return;
        }

        while (pendingOutputBytes() > 0)
        {
            const char* data = output_buffer_.data() + output_offset_;
            const ssize_t bytes_written = ::send(fd_, data, pendingOutputBytes(), MSG_NOSIGNAL);
            if (bytes_written > 0)
            {
                output_offset_ += static_cast<std::size_t>(bytes_written);
                continue;
            }
            if (bytes_written == -1 && errno == EINTR)
            {
                continue;
            }
            if (bytes_written == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))
            {
                channel_->enableWriting();
                loop_.updateChannel(*channel_);
                return;
            }
            handleError();
            return;
        }

        output_buffer_.clear();
        output_offset_ = 0;
        channel_->disableWriting();
        loop_.updateChannel(*channel_);
        if (write_complete_callback_)
        {
            write_complete_callback_(shared_from_this());
        }
    }

    void handleError() { handleClose(); }

    void handleClose()
    {
        if (state_ == State::kDisconnected)
        {
            return;
        }

        state_ = State::kDisconnected;
        channel_->disableAll();
        loop_.removeChannel(*channel_);
        if (close_callback_)
        {
            close_callback_(shared_from_this());
        }
    }

    std::size_t pendingOutputBytes() const noexcept
    {
        return output_buffer_.size() - output_offset_;
    }

    void compactOutputBufferIfNeeded()
    {
        if (output_offset_ == 0)
        {
            return;
        }
        output_buffer_.erase(0, output_offset_);
        output_offset_ = 0;
    }

    static constexpr std::size_t kReadBufferSize = 8192;
    static constexpr std::size_t kMaxPendingOutputBytes = 128 * 1024;

    EventLoop& loop_;
    int fd_;
    std::unique_ptr<Channel> channel_;
    State state_ = State::kConnecting;
    LengthFieldCodec codec_;
    std::string input_buffer_;
    std::string output_buffer_;
    std::size_t output_offset_ = 0;
    ConnectionCallback connection_callback_;
    MessageCallback message_callback_;
    CloseCallback close_callback_;
    WriteCompleteCallback write_complete_callback_;
};
} // namespace codex_net
