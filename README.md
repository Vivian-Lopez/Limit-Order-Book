# Limit-Order-Book
Event driven limit order book in C++. Focused on price-time priority, order lifecycle management and efficient market depth queries.

## Build & Test 
1. Generate Build Instructions: cmake -S . -B build -D CMAKE_BUILD_TYPE=Debug
2. Compile Code: cmake --build build
3. Run Tests: ctest --test-dir build --output-on-failure

## What order_book_test.cpp verifies
Adding buy and sell resting orders. Buy and sell orders matching under price time priority rules.
1. Add 3 sell orders over 2 price levels
2. Send buy orders that match and produce trades
3. Add a resting buy order
4. Send a sell order that matches and rests excess quantity