#include "order_book.hpp"

std::vector<Trade> OrderBook::submit(LimitOrder) {
    return {};
}

std::vector<DepthLevel> OrderBook::depth(Side side, std::size_t max_levels) const {
    std::vector<DepthLevel> result;

    auto collect = [&result, max_levels](const auto& levels) {
        for (const auto& [price, price_level] : levels) {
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