# Limit-Order-Book
Event driven limit order book in C++, focused on price-time priority, order lifecycle management and efficient market depth queries.

## Build & Test 
### Requirements
- C++20-compatible compiler
- CMake
### Instructions
``` bash
# Configure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build/release

# Run tests
ctest --test-dir build/release --output-on-failure
```
For development and debugging, use `Debug` instead of `Release` with a separate build directory.

## Test Coverage
`order_book_test.cpp` verifies:
- Resting buy and sell order insertion.
- Price-time priority and FIFO execution within price levels.
- Partial and complete order fills.
- Matching across multiple price levels.
- Resting unfilled incoming quantities.
- Removal of exhausted price levels.
- Aggregated market depth after each submission.