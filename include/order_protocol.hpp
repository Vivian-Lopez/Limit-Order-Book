#pragma once

#include "order_book.hpp"

#include <bit>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

inline constexpr std::size_t header_size = 4;
inline constexpr std::size_t order_id_offset = header_size;
inline constexpr std::size_t side_offset = order_id_offset + 8;
inline constexpr std::size_t price_offset = side_offset + 1;
inline constexpr std::size_t quantity_offset = price_offset + 8;
inline constexpr std::size_t new_order_frame_size = quantity_offset + 8;

enum class FrameStatus
{
    NeedMore,
    MalformedHeader,
    Ready
};

struct FrameHeader
{
    std::uint8_t version;
    std::uint8_t type;
    std::uint16_t payload_length;
};

struct DecodedOrder
{
    OrderId id;
    std::optional<LimitOrder> order;
};

constexpr std::uint16_t read_u16_be(std::uint16_t high, std::uint16_t low)
{
    return static_cast<std::uint16_t>((high << 8) | low);
}

inline std::uint64_t read_u64_be(std::span<const std::uint8_t, 8> bytes)
{
    std::uint64_t value = 0;
    for (std::uint8_t byte : bytes)
    {
        value = (value << 8) | byte;
    }
    return value;
}

inline void append_u64_be(
    std::vector<std::uint8_t> &bytes,
    std::uint64_t value)
{
    for (int shift = 56; shift >= 0; shift -= 8)
    {
        // Append the low eight bits of value >> shift.
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
    }
}

inline std::optional<FrameHeader>
try_read_header(std::span<const std::uint8_t> bytes)
{
    if (bytes.size() < header_size)
    {
        return std::nullopt;
    }

    return FrameHeader{
        bytes[0],
        bytes[1],
        read_u16_be(bytes[2], bytes[3])};
}

inline std::optional<LimitOrder> decode_new_order(
    std::span<const std::uint8_t, new_order_frame_size> frame)
{
    const auto id = read_u64_be(frame.subspan<order_id_offset, 8>());
    const auto wire_side = frame[side_offset];

    // Validate and convert the side, then decode price and quantity.
    Side side;
    if (wire_side == 1)
    {
        side = Side::Buy;
    }
    else if (wire_side == 2)
    {
        side = Side::Sell;
    }
    else
    {
        return std::nullopt;
    }

    const auto price = std::bit_cast<Price>(read_u64_be(frame.subspan<price_offset, 8>()));
    const auto quantity = std::bit_cast<Quantity>(read_u64_be(frame.subspan<quantity_offset, 8>()));

    if (price <= 0 || quantity <= 0)
    {
        return std::nullopt;
    }

    return LimitOrder{id, side, price, quantity};
}

inline FrameStatus inspect_new_order_frame(
    std::span<const uint8_t> bytes)
{
    // Read the header, validate it, then check for the full frame.
    const auto &header = try_read_header(bytes);

    if (!header.has_value())
    {
        return FrameStatus::NeedMore;
    }

    const auto &frame_header = header.value();

    if (frame_header.version != 1 || frame_header.type != 1 || frame_header.payload_length != new_order_frame_size - header_size)
    {
        return FrameStatus::MalformedHeader;
    }

    if (bytes.size() < frame_header.payload_length + header_size)
    {
        return FrameStatus::NeedMore;
    }

    return FrameStatus::Ready;
}

inline FrameStatus drain_new_orders(std::vector<std::uint8_t> &receive_buffer, std::vector<DecodedOrder> &orders)
{
    while (true)
    {
        const std::span<const std::uint8_t> bytes{receive_buffer};
        const auto status = inspect_new_order_frame(bytes);

        if (status != FrameStatus::Ready)
        {
            return status;
        }
        const auto &frame = bytes.first<new_order_frame_size>();
        const auto &order = decode_new_order(frame);
        const auto id = read_u64_be(frame.subspan<order_id_offset, 8>());
        orders.push_back({id, order});
        receive_buffer.erase(
            receive_buffer.begin(),
            receive_buffer.begin() + new_order_frame_size);
    }
}

inline std::vector<std::uint8_t> encode_accepted(
    OrderId id, std::uint64_t fill_count)
{
    std::vector<std::uint8_t> result{0x01, 0x02, 0x00, 0x10};
    append_u64_be(result, id);
    append_u64_be(result, fill_count);
    return result;
}

inline std::vector<std::uint8_t> encode_fill(const Trade &trade)
{
    std::vector<std::uint8_t> result{0x01, 0x03, 0x00, 0x20};
    append_u64_be(result, trade.maker_id);
    append_u64_be(result, trade.taker_id);
    append_u64_be(result, std::bit_cast<std::uint64_t>(trade.price));
    append_u64_be(result, std::bit_cast<std::uint64_t>(trade.quantity));
    return result;
}

inline std::vector<std::uint8_t> encode_rejected(OrderId id)
{
    std::vector<std::uint8_t> result{0x01, 0x04, 0x00, 0x08};
    append_u64_be(result, id);
    return result;
}