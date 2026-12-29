#pragma once

#include <map>
#include <deque>
#include <cstdint>
#include <vector>

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::int64_t;

enum class Side
{
    Buy,
    Sell
};

struct LimitOrder
{
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;
};

struct Trade
{
    OrderId maker_id;
    OrderId taker_id;
    Price price;
    Quantity quantity;

    bool operator==(const Trade &) const = default;
};

struct DepthLevel
{
    Price price;
    Quantity quantity;

    bool operator==(const DepthLevel &) const = default;
};

class OrderBook
{
public:
    std::vector<Trade> submit(LimitOrder order);
    std::vector<DepthLevel> depth(Side side, std::size_t max_levels) const;

private:
    struct RestingOrder
    {
        OrderId id;
        Quantity remaining;
    };

    struct PriceLevel
    {
        std::deque<RestingOrder> orders;
        Quantity total{};
    };

    std::map<Price, PriceLevel, std::greater<Price>> bids_;
    std::map<Price, PriceLevel> asks_;
};