cmake_minimum_required(VERSION 3.20)
project(OrderBook_v3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(enable_project_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(orderbook_core
    src/command_parser.cpp
    src/demo.cpp
    src/fuzz_runner.cpp
    src/order_book.cpp
    src/position_tracker.cpp
    src/risk_manager.cpp
    src/scenario_runner.cpp
    src/strategy.cpp
    src/strategy_runner.cpp
    src/utils.cpp
)

target_include_directories(orderbook_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

enable_project_warnings(orderbook_core)

add_executable(OrderBook_v3
    apps/orderbook_cli.cpp
    benchmarks/benchmark_runner.cpp
    tests/test_runner.cpp
)

enable_project_warnings(OrderBook_v3)
target_link_libraries(OrderBook_v3 PRIVATE orderbook_core)

include(CTest)
if(BUILD_TESTING)
    add_test(NAME orderbook_manual_tests COMMAND OrderBook_v3 test)
endif()
