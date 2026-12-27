#include "order_book.hpp"

std::vector<Trade> OrderBook::submit(LimitOrder) {
    return {};
}

std::vector<DepthLevel> OrderBook::depth(Side, std::size_t) const {
    return {};
}