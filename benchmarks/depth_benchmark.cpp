#include "order_book.hpp"

#include <chrono>
#include <iostream>

int main() {
    OrderBook book;

    // Setup: populate 100 distinct ask levels.
    for (int i = 0; i < 100; ++i) {
        book.submit({
            static_cast<OrderId>(i + 1),
            Side::Sell,
            100 + i,
            10
        });
    }

    constexpr std::size_t iterations = 1'000'000;
    std::uint64_t checksum = 0; // Makes it harder for compiler to eliminate unused work

    // Warm up.
    for (int i = 0; i < 10'000; ++i) {
        checksum += book.depth(Side::Sell, 10).size();
    }

    const auto start = std::chrono::steady_clock::now();

    for (std::size_t i = 0; i < iterations; ++i) {
        const auto levels = book.depth(Side::Sell, 10);

        for (const auto& level : levels) {
            checksum += level.quantity;
        }
    }

    const auto end = std::chrono::steady_clock::now();

    const auto seconds = std::chrono::duration<double>(end - start).count();

    std::cout << "Elapsed: " << seconds << " s\n";
    std::cout << "Queries/sec: " << iterations / seconds << "\n";
    std::cout << "Checksum: : " << checksum << "\n";
}