cmake_minimum_required(VERSION 3.16)
project(order_book VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Library with the order book logic (used by the app and the tests)
add_library(orderbook src/Order.cpp src/OrderBook.cpp)
target_include_directories(orderbook PUBLIC include)
target_compile_options(orderbook PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic -Werror>
  $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

# Command-line application
add_executable(order_book src/main.cpp)
target_link_libraries(order_book PRIVATE orderbook)

# Unit tests (GoogleTest is downloaded automatically)
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(order_book_tests tests/test_order_book.cpp)
target_link_libraries(order_book_tests PRIVATE orderbook GTest::gtest_main)
include(GoogleTest)
gtest_discover_tests(order_book_tests)
