#include "orderbook/demo.hpp"

#include "orderbook/order_book.hpp"
#include "orderbook/scenario_runner.hpp"

#include <iostream>
#include <sstream>

void run_demo() {
    std::cout << "\n====== DEMO SCENARIO ======\n\n";
    OrderBook book(/*debug=*/true);

    const char* script = R"(
# Seed the book with resting orders
LIMIT 1 B 10000 10
LIMIT 2 S 10005 5
PRINT

# Order 3 crosses the ask: match 5@10005, rest 2@10005
LIMIT 3 B 10005 7
PRINT

# Market sell sweeps bids
MARKET 4 S 8
PRINT

# Cancel a resting order
LIMIT 5 B 9999 20
CANCEL 5
PRINT

# IOC: partial fill (3), cancel remainder (7)
LIMIT 6 S 10005 3
IOC 7 B 10005 10
PRINT

# FOK success
LIMIT 8 S 10010 5
FOK 9 B 10010 5
PRINT

# FOK failure (not enough liquidity)
LIMIT 10 S 10020 2
FOK 11 B 10020 100
PRINT

# Modify qty of resting order
LIMIT 12 B 9990 10
MODIFY 12 5
PRINT

# L3 view
PRINT_L3

# Snapshot
SNAPSHOT

# Check invariants explicitly
CHECK
)";

    std::istringstream ss(script);
    run_stream(book, ss, false);
    std::cout << "\n====== END DEMO ======\n";
}

