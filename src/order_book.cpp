#include "order_book.hpp"

std::vector<Trade> OrderBook::submit(LimitOrder limit_order) {
    std::vector<Trade> trades;

    auto add = [&](auto& book) {
        auto& level = book[limit_order.price];

        level.orders.push_back({
            limit_order.id,
            limit_order.quantity
        });

        level.total += limit_order.quantity;
    };

    auto match = [&](auto& opposing_book, auto crosses) {
        // match while there is quantity and price crosses
        while (limit_order.quantity > 0 && !opposing_book.empty() && crosses(opposing_book.begin() -> first)) {
            auto best = opposing_book.begin();
            auto& price_level = best -> second;
            auto& maker_order = price_level.orders.front();
            auto trade_quantity = std::min(limit_order.quantity, maker_order.remaining);
    
            trades.push_back({maker_order.id, limit_order.id, best -> first, trade_quantity});
    
            maker_order.remaining -= trade_quantity;
            best -> second.total -= trade_quantity;
            limit_order.quantity -= trade_quantity;
    
            // all of maker_order quantity consumed
            if (maker_order.remaining == 0) {
                best -> second.orders.pop_front();
                if (best -> second.orders.empty()) {
                    opposing_book.erase(best);
                }
            }
        }
    };
    
    if (limit_order.side == Side::Buy) {
        match(asks_, [&](const auto& price){return limit_order.price >= price;});
    } else {
        match(bids_, [&](const auto& price){return limit_order.price <= price;});
    }

    if (limit_order.quantity > 0) {
        if (limit_order.side == Side::Buy) {
            add(bids_);
        } else {
            add(asks_);
        }
    }

    return trades;
}

std::vector<DepthLevel> OrderBook::depth(Side side, std::size_t max_levels) const {
    std::vector<DepthLevel> result;

    auto collect = [&result, max_levels](const auto& levels) {
        for (const auto& [price, price_level] : levels) {
            result.reserve(std::min(levels.size(), max_levels));
            if (result.size() == max_levels) {
                break;
            }
            result.push_back({price, price_level.total});
        }
    };

    if (side == Side::Buy) {
        collect(bids_);
    } else {
        collect(asks_);
    }

    return result;
}