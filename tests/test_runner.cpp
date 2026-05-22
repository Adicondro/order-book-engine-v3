#include "orderbook/test_runner.hpp"

#include "orderbook/order_book.hpp"

#include <iostream>
#include <optional>

class TestRunner {
public:
    void run_all() {
        std::cout << "\n====== TEST SUITE ======\n\n";
        // Suppress book output during tests; we test via API
        std::streambuf* saved = std::cout.rdbuf(nullptr);

        test_add_limit_order(saved);
        test_cancel_order(saved);
        test_modify_order(saved);
        test_partial_fill(saved);
        test_full_fill(saved);
        test_price_priority(saved);
        test_time_priority(saved);
        test_market_order(saved);
        test_ioc_order(saved);
        test_fok_order(saved);
        test_duplicate_id_rejection(saved);
        test_unknown_cancel(saved);
        test_unknown_modify(saved);
        test_invalid_qty(saved);
        test_invalid_price(saved);
        test_empty_market_order(saved);
        test_best_bid_ask(saved);
        test_spread(saved);
        test_invariants(saved);
        test_order_index_consistency(saved);
        test_total_qty_consistency(saved);
        test_mid_price(saved);
        test_risk_manager_rejections(saved);
        test_position_tracker_from_trades(saved);
        test_replay_event_sequence(saved);

        std::cout.rdbuf(saved);
        std::cout << "\n====== RESULTS: "
                  << (total_ - failed_) << "/" << total_ << " passed";
        if (failed_ > 0) std::cout << " (" << failed_ << " FAILED)";
        std::cout << " ======\n";
    }

private:
    int total_  = 0;
    int failed_ = 0;

    void expect(bool cond, const char* msg, std::streambuf* saved) {
        ++total_;
        if (!cond) {
            ++failed_;
            std::cout.rdbuf(saved);
            std::cerr << "[FAIL] " << msg << "\n";
            std::cout.rdbuf(nullptr);
        } else {
            std::cout.rdbuf(saved);
            std::cout << "[PASS] " << msg << "\n";
            std::cout.rdbuf(nullptr);
        }
    }

    // ---- Individual tests ----

    void test_add_limit_order(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 10000, 10);
        expect(book.best_bid() == std::optional<Price>(10000),
               "Add limit buy — best_bid correct", saved);
        expect(!book.best_ask(),
               "Add limit buy — ask side empty", saved);
        expect(book.order_count() == 1,
               "Add limit buy — order_count == 1", saved);
    }

    void test_cancel_order(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 10000, 10);
        book.cancel_order(1);
        expect(!book.best_bid(),
               "Cancel — book empty after cancel", saved);
        expect(book.order_count() == 0,
               "Cancel — order_count == 0", saved);
    }

    void test_modify_order(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 10000, 10);
        book.modify_order(1, 3);
        expect(book.best_bid() == std::optional<Price>(10000),
               "Modify — bid still present", saved);
        expect(book.total_bid_qty() == 3,
               "Modify — total_bid_qty updated", saved);
    }

    void test_partial_fill(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 10);
        book.add_limit_order(2, Side::Buy,  10000, 3);
        expect(book.best_ask() == std::optional<Price>(10000),
               "Partial fill — ask still present", saved);
        expect(!book.best_bid(),
               "Partial fill — aggressor fully consumed", saved);
        expect(book.total_ask_qty() == 7,
               "Partial fill — remaining ask qty correct", saved);
    }

    void test_full_fill(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 5);
        book.add_limit_order(2, Side::Buy,  10000, 5);
        expect(!book.best_ask(),
               "Full fill — ask cleared", saved);
        expect(!book.best_bid(),
               "Full fill — bid cleared", saved);
    }

    void test_price_priority(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10001, 5);
        book.add_limit_order(2, Side::Sell, 10000, 5);  // better
        book.add_limit_order(3, Side::Buy,  10005, 5);  // crosses both
        expect(book.best_ask() == std::optional<Price>(10001),
               "Price priority — cheaper ask matched first", saved);
        expect(!book.best_bid(),
               "Price priority — aggressor fully consumed", saved);
    }

    void test_time_priority(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 3);
        book.add_limit_order(2, Side::Sell, 10000, 3);
        book.add_limit_order(3, Side::Buy,  10000, 3);  // matches order 1
        // Order 1 should be gone; order 2 remains
        book.cancel_order(2);  // would reject if 2 is already gone
        expect(!book.best_ask(),
               "Time priority — first resting matched, second cancelled OK", saved);
    }

    void test_market_order(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 9999, 5);
        book.add_limit_order(2, Side::Sell, 9998, 5);
        book.add_market_order(3, Side::Buy, 7);  // 5@9998 + 2@9999
        expect(book.best_ask() == std::optional<Price>(9999),
               "Market order — sweeps multiple levels, residual remains", saved);
        expect(book.total_ask_qty() == 3,
               "Market order — residual qty correct", saved);
    }

    void test_ioc_order(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 3);
        book.add_ioc_order(2, Side::Buy, 10000, 10);  // fills 3, cancels 7
        expect(!book.best_bid(),
               "IOC — remainder not resting", saved);
        expect(!book.best_ask(),
               "IOC — ask fully consumed", saved);
    }

    void test_fok_order(std::streambuf* saved) {
        // Success
        {
            OrderBook book;
            book.add_limit_order(1, Side::Sell, 10000, 10);
            book.add_fok_order(2, Side::Buy, 10000, 5);
            expect(book.best_ask() == std::optional<Price>(10000),
                   "FOK success — partial ask remains", saved);
        }
        // Failure
        {
            OrderBook book;
            book.add_limit_order(1, Side::Sell, 10000, 3);
            book.add_fok_order(2, Side::Buy, 10000, 10);  // needs 10, only 3
            expect(book.best_ask() == std::optional<Price>(10000),
                   "FOK failure — book unchanged", saved);
        }
    }

    void test_duplicate_id_rejection(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(99, Side::Buy, 10000, 5);
        book.add_limit_order(99, Side::Buy, 10001, 5);  // duplicate
        expect(book.best_bid() == std::optional<Price>(10000),
               "Duplicate ID — second order rejected", saved);
        expect(book.order_count() == 1,
               "Duplicate ID — order_count stays 1", saved);
    }

    void test_unknown_cancel(std::streambuf* saved) {
        OrderBook book;
        book.cancel_order(9999);
        expect(!book.best_bid(),
               "Unknown cancel — no crash, book empty", saved);
    }

    void test_unknown_modify(std::streambuf* saved) {
        OrderBook book;
        book.modify_order(9999, 5);
        expect(!book.best_bid(),
               "Unknown modify — no crash, book empty", saved);
    }

    void test_invalid_qty(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 10000, 0);
        expect(!book.best_bid(),
               "Invalid qty (0) — order not placed", saved);
        book.add_limit_order(2, Side::Buy, 10000, -1);
        expect(!book.best_bid(),
               "Invalid qty (-1) — order not placed", saved);
    }

    void test_invalid_price(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 0, 10);
        expect(!book.best_bid(),
               "Invalid price (0) — order not placed", saved);
        book.add_limit_order(2, Side::Buy, -1, 10);
        expect(!book.best_bid(),
               "Invalid price (-1) — order not placed", saved);
    }

    void test_empty_market_order(std::streambuf* saved) {
        // Market order on empty book — should partially report 0 filled
        OrderBook book;
        book.add_market_order(1, Side::Buy, 5);
        expect(!book.best_ask(),
               "Market on empty book — no crash", saved);
        expect(book.order_count() == 0,
               "Market on empty book — order not resting", saved);
    }

    void test_best_bid_ask(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy,  9990, 5);
        book.add_limit_order(2, Side::Buy,  9995, 5);
        book.add_limit_order(3, Side::Sell, 10005, 5);
        book.add_limit_order(4, Side::Sell, 10010, 5);
        expect(book.best_bid() == std::optional<Price>(9995),
               "Best bid — highest buy price", saved);
        expect(book.best_ask() == std::optional<Price>(10005),
               "Best ask — lowest sell price", saved);
    }

    void test_spread(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy,  9995, 5);
        book.add_limit_order(2, Side::Sell, 10005, 5);
        expect(book.spread() == std::optional<Price>(10),
               "Spread — correct value", saved);
        OrderBook empty;
        expect(!empty.spread(),
               "Spread — empty book returns nullopt", saved);
    }

    void test_invariants(std::streambuf* saved) {
        OrderBook book(/*debug=*/true);
        book.add_limit_order(1, Side::Buy,  9995, 5);
        book.add_limit_order(2, Side::Sell, 10005, 5);
        book.add_limit_order(3, Side::Buy,  10005, 3);  // partial match
        std::cout.rdbuf(saved);
        bool ok = book.check_invariants();
        std::cout.rdbuf(nullptr);
        expect(ok, "Invariants — pass after mixed operations", saved);
    }

    void test_order_index_consistency(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy,  9995, 5);
        book.add_limit_order(2, Side::Sell, 10005, 5);
        book.cancel_order(1);
        std::cout.rdbuf(saved);
        bool ok = book.check_invariants();
        std::cout.rdbuf(nullptr);
        expect(ok, "Order index — consistent after cancel", saved);
        expect(book.order_count() == 1,
               "Order index — count 1 after cancel", saved);
    }

    void test_total_qty_consistency(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy, 10000, 10);
        book.add_limit_order(2, Side::Buy, 10000, 5);
        expect(book.total_bid_qty() == 15,
               "Total qty — two orders at same level", saved);
        book.modify_order(1, 3);
        expect(book.total_bid_qty() == 8,
               "Total qty — after modify", saved);
        book.cancel_order(2);
        expect(book.total_bid_qty() == 3,
               "Total qty — after cancel", saved);
    }

    void test_mid_price(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Buy,  10000, 5);
        book.add_limit_order(2, Side::Sell, 10010, 5);
        expect(book.mid_price() == std::optional<Price>(10005),
               "Mid price — correct integer mid", saved);
        OrderBook empty;
        expect(!empty.mid_price(),
               "Mid price — empty book returns nullopt", saved);
    }

    void test_risk_manager_rejections(std::streambuf* saved) {
        RiskLimits limits;
        limits.max_order_qty = 5;
        limits.max_notional = 50;
        limits.max_position = 3;
        limits.min_price = 1;
        limits.max_price = 100;

        OrderBook book(/*debug=*/false, limits);
        book.add_limit_order(1, Side::Buy, 10, 6);
        expect(book.order_count() == 0,
               "Risk — max order qty rejection", saved);
        book.add_limit_order(2, Side::Buy, 101, 1);
        expect(book.order_count() == 0,
               "Risk — max price rejection", saved);
        book.add_limit_order(3, Side::Buy, 20, 3);
        expect(book.order_count() == 0,
               "Risk — max notional rejection", saved);
        book.add_limit_order(4, Side::Buy, 10, 4);
        expect(book.order_count() == 0,
               "Risk — max position rejection", saved);
    }

    void test_position_tracker_from_trades(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 5);
        book.add_limit_order(2, Side::Buy, 10000, 3);
        expect(book.position().net_qty == 3,
               "Position — updates from trade side", saved);
        expect(book.position().avg_cost == 10000,
               "Position — avg cost set from fill price", saved);
    }

    void test_replay_event_sequence(std::streambuf* saved) {
        OrderBook book;
        book.add_limit_order(1, Side::Sell, 10000, 5, 1, 100);
        book.add_limit_order(2, Side::Buy, 10000, 3, 2, 200);
        BookSnapshot snap = book.snapshot();
        expect(snap.seq == 4,
               "Replay — event sequence remains deterministic across multi-event command", saved);
    }
};



void run_all_tests() {
    TestRunner tr;
    tr.run_all();
}
