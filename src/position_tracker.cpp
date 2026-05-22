#include "orderbook/position_tracker.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>

void PositionTracker::on_trade(const Trade& t, Side our_side) {
    const Qty signed_qty = (our_side == Side::Buy) ? t.qty : -t.qty;

    if (pos_.net_qty == 0 || (pos_.net_qty > 0 && signed_qty > 0) ||
        (pos_.net_qty < 0 && signed_qty < 0)) {
        const Qty old_abs = std::abs(pos_.net_qty);
        const Qty add_abs = std::abs(signed_qty);
        pos_.avg_cost = old_abs == 0
            ? t.price
            : ((pos_.avg_cost * old_abs) + (t.price * add_abs)) / (old_abs + add_abs);
        pos_.net_qty += signed_qty;
        return;
    }

    const Qty closing_qty = std::min(std::abs(pos_.net_qty), std::abs(signed_qty));
    if (pos_.net_qty > 0) {
        pos_.realized_pnl += (t.price - pos_.avg_cost) * closing_qty;
    } else {
        pos_.realized_pnl += (pos_.avg_cost - t.price) * closing_qty;
    }

    pos_.net_qty += signed_qty;
    if (pos_.net_qty == 0) {
        pos_.avg_cost = 0;
    } else if ((pos_.net_qty > 0 && signed_qty > 0) ||
               (pos_.net_qty < 0 && signed_qty < 0)) {
        pos_.avg_cost = t.price;
    }
}

void PositionTracker::print() const {
    std::cout << "POSITION"
              << " net_qty="      << pos_.net_qty
              << " realized_pnl=" << pos_.realized_pnl
              << " avg_cost="     << pos_.avg_cost
              << "\n";
}

Qty PositionTracker::net_qty() const { return pos_.net_qty; }
const Position& PositionTracker::position() const { return pos_; }
