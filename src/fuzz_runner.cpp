#include "orderbook/fuzz_runner.hpp"

#include "orderbook/order_book.hpp"

#include <iostream>
#include <random>

class FuzzRunner {
public:
    void run(long long n_events, uint64_t seed = 42) {
        std::cout << "FUZZ_START events=" << n_events << " seed=" << seed << "\n";

        std::mt19937_64 rng(seed);

        // Price range around a mid
        auto rand_price = [&]() -> Price {
            return 9900 + static_cast<Price>(rng() % 201);  // [9900, 10100]
        };
        auto rand_qty = [&]() -> Qty {
            return 1 + static_cast<Qty>(rng() % 20);
        };
        auto rand_id = [&]() -> OrderId {
            return 1 + (rng() % 5000);  // reuse IDs to test duplicate rejection
        };

        OrderBook book(/*debug=*/false);
        bool inv_ok = true;

        for (long long i = 0; i < n_events; ++i) {
            int op = static_cast<int>(rng() % 6);
            OrderId id = rand_id();

            std::streambuf* saved = std::cout.rdbuf(nullptr);
            switch (op) {
                case 0: book.add_limit_order(id, Side::Buy,  rand_price(), rand_qty()); break;
                case 1: book.add_limit_order(id, Side::Sell, rand_price(), rand_qty()); break;
                case 2: book.add_market_order(id, Side::Buy,  rand_qty()); break;
                case 3: book.add_market_order(id, Side::Sell, rand_qty()); break;
                case 4: book.cancel_order(id); break;
                case 5: book.modify_order(id, rand_qty()); break;
            }
            std::cout.rdbuf(saved);

            // Check invariants every 1000 events
            if ((i + 1) % 1000 == 0) {
                if (!book.check_invariants()) {
                    inv_ok = false;
                    std::cout << "FUZZ_INVARIANT_VIOLATION at event=" << i << "\n";
                }
            }
        }

        // Final check
        if (!book.check_invariants()) inv_ok = false;

        std::cout << "FUZZ_RESULT"
                  << " events="     << n_events
                  << " orders="     << book.order_count()
                  << " levels="     << book.level_count()
                  << " invariants=" << (inv_ok ? "OK" : "FAILED")
                  << "\n";
    }
};



void run_fuzz(long long n_events, uint64_t seed) {
    FuzzRunner fr;
    fr.run(n_events, seed);
}
