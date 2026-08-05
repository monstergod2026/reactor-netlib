#pragma once

#include <arpa/inet.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace codex_net
{
enum class DecodeStatus
{
    kNeedMoreData,
    kFrameReady,
    kProtocolError
};

struct DecodeResult
{
    DecodeStatus status;
    std::string payload;
};

class LengthFieldCodec
{
public:
    static constexpr std::size_t kHeaderSize = sizeof(uint32_t);
    static constexpr std::size_t kMaxPayloadSize = 64 * 1024;

    DecodeResult tryDecode(std::string& buffer) const
    {
        if (buffer.size() < kHeaderSize)
        {
            return {DecodeStatus::kNeedMoreData, {}};
        }

        uint32_t network_length = 0;
        std::memcpy(&network_length, buffer.data(), kHeaderSize);
        const std::size_t payload_size = ntohl(network_length);
        if (payload_size > kMaxPayloadSize)
        {
            return {DecodeStatus::kProtocolError, {}};
        }

        const std::size_t frame_size = kHeaderSize + payload_size;
        if (buffer.size() < frame_size)
        {
            return {DecodeStatus::kNeedMoreData, {}};
        }

        std::string payload = buffer.substr(kHeaderSize, payload_size);
        buffer.erase(0, frame_size);
        return {DecodeStatus::kFrameReady, std::move(payload)};
    }

    std::string encode(std::string_view payload) const
    {
        if (payload.size() > kMaxPayloadSize)
        {
            throw std::length_error("payload exceeds LengthFieldCodec limit");
        }

        const uint32_t network_length = htonl(static_cast<uint32_t>(payload.size()));
        std::string frame(kHeaderSize, '\0');
        std::memcpy(frame.data(), &network_length, kHeaderSize);
        frame.append(payload.data(), payload.size());
        return frame;
    }
};
} // namespace codex_net
