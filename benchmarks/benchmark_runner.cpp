#include "orderbook/benchmark_runner.hpp"

#include "orderbook/order_book.hpp"

#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>

class BenchmarkRunner {
public:
    BenchmarkResult run(long long n_events) {
        std::cout << "BENCH_START events=" << n_events << "\n";
        OrderBook book;

        // Suppress all output — seed + benchmark run
        std::streambuf* saved = std::cout.rdbuf(nullptr);

        // Pre-seed liquidity
        for (int i = 1; i <= 20; ++i) {
            book.add_limit_order(static_cast<OrderId>(i),
                Side::Sell, 10000 + i * 5, 1000);
            book.add_limit_order(static_cast<OrderId>(100 + i),
                Side::Buy,  10000 - i * 5, 1000);
        }

        long long trades_before = book.trade_count();

        OrderId next_id = 10000;
        auto t0 = std::chrono::steady_clock::now();

        for (long long i = 0; i < n_events; ++i) {
            int r = static_cast<int>(i % 4);
            switch (r) {
                case 0: book.add_limit_order(next_id++, Side::Buy,  10005, 1); break;
                case 1: book.add_limit_order(next_id++, Side::Sell, 9995,  1); break;
                case 2: book.add_market_order(next_id++, Side::Buy,  1);       break;
                case 3: book.add_market_order(next_id++, Side::Sell, 1);       break;
            }
        }

        auto t1 = std::chrono::steady_clock::now();
        std::cout.rdbuf(saved);

        bool inv_ok = book.check_invariants();

        BenchmarkResult res;
        res.events       = n_events;
        res.elapsed_ms   = std::chrono::duration<double, std::milli>(t1 - t0).count();
        res.events_per_s = (res.elapsed_ms > 0)
                           ? (n_events / res.elapsed_ms) * 1000.0 : 0.0;
        res.order_count  = book.order_count();
        res.level_count  = book.level_count();
        res.trade_count  = book.trade_count() - trades_before;
        res.invariants_ok = inv_ok;

        std::cout << "BENCH_RESULT"
                  << " events="       << res.events
                  << " elapsed_ms="   << std::fixed << std::setprecision(2) << res.elapsed_ms
                  << " events_per_s=" << std::llround(res.events_per_s)
                  << " orders="       << res.order_count
                  << " levels="       << res.level_count
                  << " trades="       << res.trade_count
                  << " invariants="   << (res.invariants_ok ? "OK" : "FAILED")
                  << "\n";
        return res;
    }
};



BenchmarkResult run_benchmark(long long n_events) {
    BenchmarkRunner br;
    return br.run(n_events);
}
