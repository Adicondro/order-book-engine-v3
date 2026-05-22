#include "orderbook/strategy_runner.hpp"

#include "orderbook/order_book.hpp"
#include "orderbook/strategy.hpp"

#include <iostream>

void run_strategy(long long n_steps) {
    std::cout << "STRATEGY_START steps=" << n_steps << "\n";

    // Build synthetic market: alternate buy/sell walls
    OrderBook book;
    OrderId   next_id = 1;

    // Seed the book with a two-sided market
    for (int i = 0; i < 5; ++i) {
        book.add_limit_order(next_id++, Side::Sell, 10010 + i * 5, 100);
        book.add_limit_order(next_id++, Side::Buy,  10000 - i * 5, 100);
    }

    SimpleMarketMaker mm(/*order_size=*/5, /*max_pos=*/50, /*min_spread=*/3);
    long long         mm_orders = 0;

    std::streambuf* saved = nullptr;

    for (long long step = 0; step < n_steps; ++step) {
        // MM generates quotes
        saved = std::cout.rdbuf(nullptr);
        mm.generate_orders(book, next_id);
        std::cout.rdbuf(saved);
        mm_orders += 2;

        // Simulate a random aggressor from the market
        // (uses a fixed seed so deterministic)
        if (step % 5 == 0) {
            saved = std::cout.rdbuf(nullptr);
            book.add_market_order(next_id++, Side::Buy, 3);
            std::cout.rdbuf(saved);
        }
        if (step % 7 == 0) {
            saved = std::cout.rdbuf(nullptr);
            book.add_market_order(next_id++, Side::Sell, 3);
            std::cout.rdbuf(saved);
        }
    }

    book.print_position();
    book.print_book();
    std::cout << "STRATEGY_DONE"
              << " mm_orders=" << mm_orders
              << " resting=" << book.order_count()
              << " trades=" << book.trade_count()
              << "\n";
}
