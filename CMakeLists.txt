cmake_minimum_required(VERSION 3.20)
project(LimitOrderBook LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(order_book src/order_book.cpp)
target_include_directories(order_book PUBLIC include)
target_compile_features(order_book PUBLIC cxx_std_20)

include(CTest)
if (BUILD_TESTING)
    add_executable(order_book_test tests/order_book_test.cpp)
    target_link_libraries(order_book_test PRIVATE order_book)
    add_test(NAME priority_time_test COMMAND order_book_test)
endif()