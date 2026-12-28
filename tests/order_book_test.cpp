#include "order_book.hpp"

#include <iostream>

int main() {
    OrderBook book;

    const auto check = [&](const char* step, LimitOrder order,
                           const std::vector<Trade>& expected_trades,
                           const std::vector<DepthLevel>& expected_asks,
                           const std::vector<DepthLevel>& expected_bids) {
        if (book.submit(order) != expected_trades) {
            std::cerr << step << ": unexpected trades \n";
            std::exit(EXIT_FAILURE);
        }
        if (book.depth(Side::Sell, 10) != expected_asks) {
                std::cerr << step << ": unexpected asks depth\n";
                std::exit(EXIT_FAILURE);
            }
        if (book.depth(Side::Buy, 10) != expected_bids) {
            std::cerr << step << ": unexpected bids depth\n";
            std::exit(EXIT_FAILURE);
        }
    };

    check("A", {.id = 1, .side = Side::Sell, .price = 101, .quantity = 5},
         {}, {{101, 5}}, {});
    check("B", {.id = 2, .side = Side::Sell, .price = 100, .quantity = 7},
         {}, {{100, 7}, {101, 5}}, {});
    check("C", {.id = 3, .side = Side::Sell, .price = 100, .quantity = 4},
         {}, {{100, 11}, {101, 5}}, {});
    check("D", {.id = 4, .side = Side::Buy, .price = 102, .quantity = 9},
         {{2, 4, 100, 7}, {3, 4, 100, 2}}, {{100, 2}, {101, 5}}, {});
    check("E", {.id = 5, .side = Side::Buy, .price = 102, .quantity = 3},
         {{3, 5, 100, 2}, {1, 5, 101, 1}}, {{101, 4}}, {});
    check("F", {.id = 6, .side = Side::Buy, .price = 100, .quantity = 6},
         {}, {{101, 4}}, {{100, 6}});
    check("G", {.id = 7, .side = Side::Sell, .price = 100, .quantity = 8},
         {{6, 7, 100, 6}}, {{100, 2}, {101, 4}}, {});
}