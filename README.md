# Limit Order Book & TCP Gateway

A C++20 limit order book with price-time matching, partial fills, and aggregated market depth. A TCP gateway built with POSIX sockets accepts binary limit orders and returns acknowledgements, rejections, and fills.

## Build & Test

### Requirements

- C++20-compatible compiler
- CMake 3.20 or newer
- POSIX sockets for the gateway
- Python 3 for the gateway integration test

### Instructions

```sh
# Configure
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release

# Build
cmake --build build/release

# Run tests
ctest --test-dir build/release --output-on-failure
```

For development and debugging, use `Debug` instead of `Release` with a separate build directory.

## TCP Gateway

### Run manually

```sh
./build/release/tcp_gateway
```

The gateway listens on `127.0.0.1:9000`, serves one client at a time, and keeps resting orders across reconnects.

### Run the integration test

CTest starts and stops its own gateway on port `9000`. If you started the gateway manually, stop it with `Ctrl+C` before running the test.

```sh
ctest --test-dir build/release -R '^tcp_gateway_integration_test$' --output-on-failure
```

The test submits a split sell order and verifies that a second client can match it.

## Depth Benchmark

```sh
./build/release/depth_benchmark
```

The benchmark reports throughput for one million queries of the top ten ask levels.

## Order Book Test Coverage

`order_book_test.cpp` verifies:
- Resting buy and sell order insertion.
- Price-time priority and FIFO execution within price levels.
- Partial and complete order fills.
- Matching across multiple price levels.
- Resting unfilled incoming quantities.
- Removal of exhausted price levels.
- Aggregated market depth after each submission.
