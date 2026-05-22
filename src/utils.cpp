#include "orderbook/utils.hpp"

#include <chrono>
#include <iostream>

TimeNs now_ns() {
    using namespace std::chrono;
    return duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count();
}

const char* side_str(Side s) {
    return s == Side::Buy ? "BUY" : "SELL";
}

const char* reject_str(RejectReason r) {
    switch (r) {
        case RejectReason::DuplicateOrderId:      return "DUPLICATE_ORDER_ID";
        case RejectReason::OrderNotFound:         return "ORDER_NOT_FOUND";
        case RejectReason::InvalidQty:            return "INVALID_QTY";
        case RejectReason::InvalidPrice:          return "INVALID_PRICE";
        case RejectReason::NotionalTooLarge:      return "NOTIONAL_TOO_LARGE";
        case RejectReason::PositionLimitExceeded: return "POSITION_LIMIT_EXCEEDED";
        case RejectReason::InsufficientLiquidity: return "INSUFFICIENT_LIQUIDITY";
        default:                                  return "NONE";
    }
}

const char* order_type_str(OrderType t) {
    switch (t) {
        case OrderType::Limit:  return "LIMIT";
        case OrderType::Market: return "MARKET";
        case OrderType::IOC:    return "IOC";
        case OrderType::FOK:    return "FOK";
    }
    return "UNKNOWN";
}

// Structured log helpers
void log_trade(const Trade& t) {
    std::cout << "TRADE"
              << " seq="           << t.seq
              << " aggressor_id="  << t.aggressor_id
              << " resting_id="    << t.resting_id
              << " aggressor_side="<< side_str(t.aggressor_side)
              << " price="         << t.price
              << " qty="           << t.qty
              << "\n";
}

void log_exec(const ExecutionReport& er) {
    switch (er.event) {
        case EventType::Accepted:
            std::cout << "ACCEPTED"
                      << " seq=" << er.seq
                      << " id="  << er.order_id
                      << " type=" << order_type_str(er.order_type)
                      << " side=" << side_str(er.side)
                      << " price=" << er.price
                      << " qty=" << er.leaves_qty
                      << "\n";
            break;
        case EventType::Rejected:
            std::cout << "REJECTED"
                      << " seq=" << er.seq
                      << " id="  << er.order_id
                      << " reason=" << reject_str(er.reason)
                      << "\n";
            break;
        case EventType::PartialFill:
            std::cout << "PARTIAL"
                      << " seq="    << er.seq
                      << " id="     << er.order_id
                      << " filled=" << er.filled_qty
                      << " leaves=" << er.leaves_qty
                      << " price="  << er.price
                      << "\n";
            break;
        case EventType::FullFill:
            std::cout << "FILLED"
                      << " seq="    << er.seq
                      << " id="     << er.order_id
                      << " filled=" << er.filled_qty
                      << " price="  << er.price
                      << "\n";
            break;
        case EventType::Cancelled:
            std::cout << "CANCELLED"
                      << " seq=" << er.seq
                      << " id="  << er.order_id
                      << "\n";
            break;
        case EventType::Modified:
            std::cout << "MODIFIED"
                      << " seq="     << er.seq
                      << " id="      << er.order_id
                      << " old_qty=" << er.orig_qty
                      << " new_qty=" << er.leaves_qty
                      << "\n";
            break;
        case EventType::InvariantFailed:
            std::cout << "INVARIANT_FAILED"
                      << " seq=" << er.seq
                      << " id="  << er.order_id
                      << "\n";
            break;
        default: break;
    }
}
