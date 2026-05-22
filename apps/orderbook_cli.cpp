#include "orderbook/benchmark_runner.hpp"
#include "orderbook/demo.hpp"
#include "orderbook/fuzz_runner.hpp"
#include "orderbook/order_book.hpp"
#include "orderbook/scenario_runner.hpp"
#include "orderbook/strategy_runner.hpp"
#include "orderbook/test_runner.hpp"

#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Limit Order Book — Interactive Mode\n"
                  << "Type HELP for commands.\n\n";
        OrderBook book;
        run_stream(book, std::cin, true);
        return 0;
    }

    std::string mode = argv[1];

    if (mode == "demo") {
        run_demo();

    } else if (mode == "test") {
        run_all_tests();

    } else if (mode == "fuzz") {
        long long n = 100'000LL;
        if (argc >= 3) n = std::stoll(argv[2]);
        uint64_t seed = 42;
        if (argc >= 4) seed = std::stoull(argv[3]);
        run_fuzz(n, seed);

    } else if (mode == "bench") {
        long long n = 1'000'000LL;
        if (argc >= 3) n = std::stoll(argv[2]);
        run_benchmark(n);

    } else if (mode == "file") {
        if (argc < 3) { std::cerr << "Usage: orderbook file <path>\n"; return 1; }
        std::ifstream f(argv[2]);
        if (!f) { std::cerr << "Cannot open: " << argv[2] << "\n"; return 1; }
        OrderBook book;
        run_stream(book, f, false);

    } else if (mode == "replay") {
        if (argc < 3) { std::cerr << "Usage: orderbook replay <path>\n"; return 1; }
        std::ifstream f(argv[2]);
        if (!f) { std::cerr << "Cannot open: " << argv[2] << "\n"; return 1; }
        OrderBook book;
        run_stream(book, f, false, /*gap_detect=*/true);

    } else if (mode == "strategy") {
        long long n = 10'000LL;
        if (argc >= 3) n = std::stoll(argv[2]);
        run_strategy(n);

    } else {
        std::cerr << "Unknown mode: " << mode << "\n"
                  << "Modes: demo | test | fuzz [N] [seed] | bench [N] "
                     "| file <path> | replay <path> | strategy [N]\n";
        return 1;
    }

    return 0;
}