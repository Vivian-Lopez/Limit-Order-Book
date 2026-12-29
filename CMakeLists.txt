cmake_minimum_required(VERSION 3.20)
project(LimitOrderBook LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(order_book src/order_book.cpp)
target_include_directories(order_book PUBLIC include)
target_compile_features(order_book PUBLIC cxx_std_20)

add_executable(depth_benchmark benchmarks/depth_benchmark.cpp)
target_link_libraries(depth_benchmark PRIVATE order_book)

add_executable(tcp_gateway src/tcp_gateway.cpp)
target_link_libraries(tcp_gateway PRIVATE order_book)

include(CTest)
if (BUILD_TESTING)
    add_executable(order_book_test tests/order_book_test.cpp)
    target_link_libraries(order_book_test PRIVATE order_book)
    add_test(NAME priority_time_test COMMAND order_book_test)

    find_package(Python3 QUIET COMPONENTS Interpreter)
    if (Python3_Interpreter_FOUND)
        add_test(NAME tcp_gateway_integration_test
            COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/tcp_gateway_test.py"
                    "$<TARGET_FILE:tcp_gateway>")
        set_tests_properties(tcp_gateway_integration_test PROPERTIES
            RESOURCE_LOCK tcp_gateway_port_9000
            TIMEOUT 20)
    else()
        message(STATUS "Python 3 is required to register tcp_gateway_integration_test")
    endif()
endif()
