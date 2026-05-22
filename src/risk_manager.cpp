#include "orderbook/risk_manager.hpp"

#include <cstdlib>

RiskManager::RiskManager(const RiskLimits& lim) : lim_(lim) {}

RiskCheckResult RiskManager::check_new(OrderId id, Price price, Qty qty,
                                       bool is_market,
                                       const std::unordered_map<OrderId, OrderLocation>& idx,
                                       Qty net_position, Side side) const {
    // Duplicate check
    if (idx.count(id))
        return {false, RejectReason::DuplicateOrderId};

    // Qty check
    if (qty <= 0 || qty > lim_.max_order_qty)
        return {false, RejectReason::InvalidQty};

    // Price check (skip for market orders)
    if (!is_market) {
        if (price < lim_.min_price || price > lim_.max_price)
            return {false, RejectReason::InvalidPrice};

        // Notional check
        Notional notional = price * qty;
        if (notional > lim_.max_notional)
            return {false, RejectReason::NotionalTooLarge};
    }

    // Position check
    Qty delta = (side == Side::Buy) ? qty : -qty;
    Qty new_pos = net_position + delta;
    if (std::abs(new_pos) > lim_.max_position)
        return {false, RejectReason::PositionLimitExceeded};

    return {true, RejectReason::None};
}

const RiskLimits& RiskManager::limits() const { return lim_; }
