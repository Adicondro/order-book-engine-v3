#include "orderbook/order_book.hpp"

#include "orderbook/utils.hpp"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <unordered_set>
#include <vector>

OrderBook::EventContextScope::EventContextScope(OrderBook& book, SeqNo seq, TimeNs ts)
    : book_(book) {
    book_.begin_event_context(seq, ts);
}

OrderBook::EventContextScope::~EventContextScope() {
    book_.end_event_context();
}

void OrderBook::begin_event_context(SeqNo seq, TimeNs ts) {
    if (seq > 0 && next_event_seq_ < seq - 1) {
        next_event_seq_ = seq - 1;
    }
    replay_base_ts_ = ts;
    replay_event_offset_ = 0;
    replay_time_active_ = ts > 0;
}

void OrderBook::end_event_context() {
    replay_time_active_ = false;
    replay_base_ts_ = 0;
    replay_event_offset_ = 0;
}

SeqNo OrderBook::next_event_seq() {
    return ++next_event_seq_;
}

TimeNs OrderBook::next_event_ts() {
    if (replay_time_active_) {
        return replay_base_ts_ + replay_event_offset_++;
    }
    return ++logical_time_ns_;
}

TimeNs OrderBook::event_time_hint() const {
    if (replay_time_active_) {
        return replay_base_ts_;
    }
    return logical_time_ns_ + 1;
}

bool OrderBook::crosses(Side side, Price price) const {
    if (side == Side::Buy) {
        return !asks_.empty() && price >= asks_.begin()->first;
    } else {
        return !bids_.empty() && price <= bids_.begin()->first;
    }
}

PriceLevel* OrderBook::get_best_opposite_level(Side side) {
    if (side == Side::Buy) {
        return asks_.empty() ? nullptr : &asks_.begin()->second;
    } else {
        return bids_.empty() ? nullptr : &bids_.begin()->second;
    }
}

bool OrderBook::can_fully_fill(Side side, Price limit_price, Qty qty) const {
    Qty avail = 0;
    if (side == Side::Buy) {
        for (const auto& [px, lvl] : asks_) {
            if (px > limit_price) break;
            avail += lvl.total_qty;
            if (avail >= qty) return true;
        }
    } else {
        for (const auto& [px, lvl] : bids_) {
            if (px < limit_price) break;
            avail += lvl.total_qty;
            if (avail >= qty) return true;
        }
    }
    return false;
}

Qty OrderBook::drain_level(PriceLevel& lvl, Order& incoming,
                             Price exec_price, std::vector<Trade>& out) {
    Qty filled = 0;
    const long long before_size = static_cast<long long>(out.size());
    while (incoming.qty > 0 && !lvl.orders.empty()) {
        Order& resting = lvl.orders.front();
        Qty    match   = std::min(incoming.qty, resting.qty);

        Trade t;
        t.seq            = next_event_seq();
        t.ts             = next_event_ts();
        t.aggressor_id   = incoming.id;
        t.resting_id     = resting.id;
        t.aggressor_side = incoming.side;
        t.price          = exec_price;
        t.qty            = match;
        t.agg_flag       = LiquidityFlag::Taker;
        out.push_back(t);
        position_tracker_.on_trade(t, incoming.side);

        incoming.qty  -= match;
        resting.qty   -= match;
        lvl.total_qty -= match;
        filled        += match;

        if (resting.qty == 0) {
            order_index_.erase(resting.id);
            lvl.orders.pop_front();
        }
    }
    // Count only the trades generated in this call
    trade_count_ += static_cast<long long>(out.size()) - before_size;
    return filled;
}


Qty OrderBook::match_limit(Order& incoming, std::vector<Trade>& out) {
    Qty filled = 0;
    if (incoming.side == Side::Buy) {
        while (incoming.qty > 0 && !asks_.empty()) {
            auto it      = asks_.begin();
            Price lvl_px = it->first;
            if (lvl_px > incoming.price) break;
            filled += drain_level(it->second, incoming, lvl_px, out);
            erase_empty_level(Side::Sell, lvl_px);
        }
    } else {
        while (incoming.qty > 0 && !bids_.empty()) {
            auto it      = bids_.begin();
            Price lvl_px = it->first;
            if (lvl_px < incoming.price) break;
            filled += drain_level(it->second, incoming, lvl_px, out);
            erase_empty_level(Side::Buy, lvl_px);
        }
    }


    return filled;
}

Qty OrderBook::match_market(Order& incoming, std::vector<Trade>& out) {
    Qty filled = 0;
    if (incoming.side == Side::Buy) {
        while (incoming.qty > 0 && !asks_.empty()) {
            auto it      = asks_.begin();
            Price lvl_px = it->first;
            filled += drain_level(it->second, incoming, lvl_px, out);
            erase_empty_level(Side::Sell, lvl_px);
        }
    } else {
        while (incoming.qty > 0 && !bids_.empty()) {
            auto it      = bids_.begin();
            Price lvl_px = it->first;
            filled += drain_level(it->second, incoming, lvl_px, out);
            erase_empty_level(Side::Buy, lvl_px);
        }
    }
    return filled;
}

void OrderBook::update_order_index_after_insert(OrderId id, Side side, Price price,
                                                  std::list<Order>::iterator it) {
    order_index_.emplace(id, OrderLocation(side, price, it));
}

void OrderBook::add_resting_order(const Order& order) {
    if (order.side == Side::Buy) {
        auto& lvl = bids_[order.price];
        lvl.price = order.price;
        lvl.total_qty += order.qty;
        lvl.orders.push_back(order);
        update_order_index_after_insert(
            order.id, Side::Buy, order.price, std::prev(lvl.orders.end()));
    } else {
        auto& lvl = asks_[order.price];
        lvl.price = order.price;
        lvl.total_qty += order.qty;
        lvl.orders.push_back(order);
        update_order_index_after_insert(
            order.id, Side::Sell, order.price, std::prev(lvl.orders.end()));
    }
}

void OrderBook::erase_empty_level(Side side, Price price) {
    if (side == Side::Buy) {
        auto it = bids_.find(price);
        if (it != bids_.end() && it->second.orders.empty())
            bids_.erase(it);
    } else {
        auto it = asks_.find(price);
        if (it != asks_.end() && it->second.orders.empty())
            asks_.erase(it);
    }
}

void OrderBook::remove_resting_order(const OrderLocation& loc) {
    if (loc.side == Side::Buy) {
        auto lvl_it = bids_.find(loc.price);
        if (lvl_it == bids_.end()) return;
        lvl_it->second.total_qty -= loc.it->qty;
        lvl_it->second.orders.erase(loc.it);
        erase_empty_level(Side::Buy, loc.price);
    } else {
        auto lvl_it = asks_.find(loc.price);
        if (lvl_it == asks_.end()) return;
        lvl_it->second.total_qty -= loc.it->qty;
        lvl_it->second.orders.erase(loc.it);
        erase_empty_level(Side::Sell, loc.price);
    }
}

RiskCheckResult OrderBook::validate_new_order(OrderId id, Side side, Qty qty,
                                              Price price, bool is_market) const {
    return risk_.check_new(id, price, qty, is_market, order_index_,
                           position_tracker_.net_qty(), side);
}

bool OrderBook::validate_existing_order(OrderId id) const {
    return order_index_.count(id) > 0;
}

ExecutionReport OrderBook::make_exec(OrderId id, EventType ev, ExecStatus st,
                                      RejectReason reason, Price price,
                                      Qty orig, Qty filled, Qty leaves) {
    ExecutionReport er;
    er.seq        = next_event_seq();
    er.ts         = next_event_ts();
    er.order_id   = id;
    er.event      = ev;
    er.status     = st;
    er.reason     = reason;
    er.price      = price;
    er.orig_qty   = orig;
    er.filled_qty = filled;
    er.leaves_qty = leaves;
    return er;
}

// ---- Public methods ----

void OrderBook::add_limit_order(OrderId id, Side side, Price price, Qty qty,
                                SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    RiskCheckResult risk = validate_new_order(id, side, qty, price, /*is_market=*/false);
    if (!risk.ok) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            risk.reason, price, qty, 0, qty);
        log_exec(er);
        return;
    }

    std::vector<Trade> trades;
    Order incoming{id, side, OrderType::Limit, price, qty, event_time_hint(), seq};
    Qty   filled = 0;

    if (crosses(side, price))
        filled = match_limit(incoming, trades);

    for (const auto& t : trades) log_trade(t);

    if (incoming.qty > 0) {
        add_resting_order(incoming);
        if (filled == 0) {
            auto er = make_exec(id, EventType::Accepted, ExecStatus::New,
                                RejectReason::None, price, qty, 0, incoming.qty);
            er.order_type = OrderType::Limit;
            er.side = side;
            log_exec(er);
        } else {
            auto er = make_exec(id, EventType::PartialFill, ExecStatus::PartiallyFilled,
                                RejectReason::None, price, qty, filled, incoming.qty);
            log_exec(er);
        }
    } else {
        auto er = make_exec(id, EventType::FullFill, ExecStatus::Filled,
                            RejectReason::None, price, qty, filled, 0);
        log_exec(er);
    }

    if (debug_) assert_or_report_invariants();
}

void OrderBook::add_market_order(OrderId id, Side side, Qty qty, SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    RiskCheckResult risk = validate_new_order(id, side, qty, 0, /*is_market=*/true);
    if (!risk.ok) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            risk.reason, 0, qty, 0, qty);
        log_exec(er);
        return;
    }

    std::vector<Trade> trades;
    Order incoming{id, side, OrderType::Market, 0, qty, event_time_hint(), seq};
    Qty   filled = match_market(incoming, trades);

    for (const auto& t : trades) log_trade(t);

    if (incoming.qty > 0) {
        // Market orders never rest — remaining qty is discarded
        auto er = make_exec(id, EventType::PartialFill, ExecStatus::PartiallyFilled,
                            RejectReason::None, 0, qty, filled, incoming.qty);
        log_exec(er);
    } else {
        auto er = make_exec(id, EventType::FullFill, ExecStatus::Filled,
                            RejectReason::None, 0, qty, filled, 0);
        log_exec(er);
    }

    if (debug_) assert_or_report_invariants();
}

void OrderBook::add_ioc_order(OrderId id, Side side, Price price, Qty qty,
                              SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    RiskCheckResult risk = validate_new_order(id, side, qty, price, /*is_market=*/false);
    if (!risk.ok) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            risk.reason, price, qty, 0, qty);
        log_exec(er);
        return;
    }

    std::vector<Trade> trades;
    Order incoming{id, side, OrderType::IOC, price, qty, event_time_hint(), seq};
    Qty   filled = 0;

    if (crosses(side, price))
        filled = match_limit(incoming, trades);

    for (const auto& t : trades) log_trade(t);

    // IOC: cancel whatever didn't fill — never rests
    if (filled == 0) {
        auto er = make_exec(id, EventType::Accepted, ExecStatus::New,
                            RejectReason::None, price, qty, 0, qty);
        er.order_type = OrderType::IOC;
        er.side = side;
        log_exec(er);
        auto er2 = make_exec(id, EventType::Cancelled, ExecStatus::Cancelled,
                             RejectReason::None, price, qty, 0, 0);
        log_exec(er2);
    } else if (incoming.qty > 0) {
        auto er = make_exec(id, EventType::PartialFill, ExecStatus::PartiallyFilled,
                            RejectReason::None, price, qty, filled, incoming.qty);
        log_exec(er);
        auto er2 = make_exec(id, EventType::Cancelled, ExecStatus::Cancelled,
                             RejectReason::None, price, qty, 0, 0);
        log_exec(er2);
    } else {
        auto er = make_exec(id, EventType::FullFill, ExecStatus::Filled,
                            RejectReason::None, price, qty, filled, 0);
        log_exec(er);
    }

    if (debug_) assert_or_report_invariants();
}

void OrderBook::add_fok_order(OrderId id, Side side, Price price, Qty qty,
                              SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    RiskCheckResult risk = validate_new_order(id, side, qty, price, /*is_market=*/false);
    if (!risk.ok) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            risk.reason, price, qty, 0, qty);
        log_exec(er);
        return;
    }

    if (!can_fully_fill(side, price, qty)) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            RejectReason::InsufficientLiquidity, price, qty, 0, qty);
        log_exec(er);
        return;
    }

    std::vector<Trade> trades;
    Order incoming{id, side, OrderType::FOK, price, qty, event_time_hint(), seq};
    Qty   filled = match_limit(incoming, trades);

    for (const auto& t : trades) log_trade(t);

    auto er = make_exec(id, EventType::FullFill, ExecStatus::Filled,
                        RejectReason::None, price, qty, filled, 0);
    log_exec(er);

    if (debug_) assert_or_report_invariants();
}

void OrderBook::cancel_order(OrderId id, SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    auto it = order_index_.find(id);
    if (it == order_index_.end()) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            RejectReason::OrderNotFound, 0, 0, 0, 0);
        log_exec(er);
        return;
    }
    remove_resting_order(it->second);
    order_index_.erase(it);

    auto er = make_exec(id, EventType::Cancelled, ExecStatus::Cancelled,
                        RejectReason::None, 0, 0, 0, 0);
    log_exec(er);

    if (debug_) assert_or_report_invariants();
}

void OrderBook::modify_order(OrderId id, Qty new_qty, SeqNo seq, TimeNs ts) {
    EventContextScope context(*this, seq, ts);
    if (new_qty <= 0 || new_qty > risk_.limits().max_order_qty) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            RejectReason::InvalidQty, 0, 0, 0, new_qty);
        log_exec(er);
        return;
    }
    auto it = order_index_.find(id);
    if (it == order_index_.end()) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            RejectReason::OrderNotFound, 0, 0, 0, 0);
        log_exec(er);
        return;
    }

    OrderLocation& loc = it->second;
    if (loc.price * new_qty > risk_.limits().max_notional) {
        auto er = make_exec(id, EventType::Rejected, ExecStatus::Rejected,
                            RejectReason::NotionalTooLarge, loc.price, 0, 0, new_qty);
        log_exec(er);
        return;
    }

    Qty old_qty = loc.it->qty;

    if (loc.side == Side::Buy) {
        auto lvl_it = bids_.find(loc.price);
        lvl_it->second.total_qty += (new_qty - old_qty);
        loc.it->qty = new_qty;
    } else {
        auto lvl_it = asks_.find(loc.price);
        lvl_it->second.total_qty += (new_qty - old_qty);
        loc.it->qty = new_qty;
    }
    // Qty-only modify does NOT reset time priority

    auto er = make_exec(id, EventType::Modified, ExecStatus::PartiallyFilled,
                        RejectReason::None, loc.price, old_qty, 0, new_qty);
    log_exec(er);

    if (debug_) assert_or_report_invariants();
}

std::optional<Price> OrderBook::best_bid() const {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

std::optional<Price> OrderBook::best_ask() const {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::optional<Price> OrderBook::spread() const {
    auto bb = best_bid();
    auto ba = best_ask();
    if (!bb || !ba) return std::nullopt;
    return *ba - *bb;
}

std::optional<Price> OrderBook::mid_price() const {
    auto bb = best_bid();
    auto ba = best_ask();
    if (!bb || !ba) return std::nullopt;
    return (*bb + *ba) / 2;  // integer mid
}

Qty OrderBook::total_bid_qty() const {
    Qty total = 0;
    for (const auto& [px, lvl] : bids_) total += lvl.total_qty;
    return total;
}

Qty OrderBook::total_ask_qty() const {
    Qty total = 0;
    for (const auto& [px, lvl] : asks_) total += lvl.total_qty;
    return total;
}

void OrderBook::print_book() const {
    std::cout << "========== ORDER BOOK ==========\n";

    // Asks: display highest → lowest (ladder format)
    std::vector<std::pair<Price,Qty>> ask_lvls;
    for (const auto& [px, lvl] : asks_)
        ask_lvls.push_back({px, lvl.total_qty});
    for (auto rit = ask_lvls.rbegin(); rit != ask_lvls.rend(); ++rit)
        std::cout << "  ASK  " << std::setw(9) << rit->first
                  << "  qty=" << rit->second << "\n";

    // Mid / spread line
    auto sp  = spread();
    auto mid = mid_price();
    if (sp)
        std::cout << "  ---  spread=" << *sp << " mid=" << (mid ? *mid : 0) << "  ---\n";
    else
        std::cout << "  ---  (one-sided or empty)\n";

    // Bids: bids_ already high → low
    for (const auto& [px, lvl] : bids_)
        std::cout << "  BID  " << std::setw(9) << px
                  << "  qty=" << lvl.total_qty << "\n";

    std::cout << "================================\n";
}

void OrderBook::print_l3_book() const {
    std::cout << "========== L3 ORDER BOOK ==========\n";

    std::vector<std::pair<Price,const PriceLevel*>> ask_lvls;
    for (const auto& [px, lvl] : asks_)
        ask_lvls.push_back({px, &lvl});
    for (auto rit = ask_lvls.rbegin(); rit != ask_lvls.rend(); ++rit) {
        std::cout << "  ASK  " << std::setw(9) << rit->first << " :";
        for (const auto& o : rit->second->orders)
            std::cout << " [id=" << o.id << " qty=" << o.qty << "]";
        std::cout << "\n";
    }

    auto sp = spread();
    std::cout << "  ---  spread=" << (sp ? *sp : -1) << "\n";

    for (const auto& [px, lvl] : bids_) {
        std::cout << "  BID  " << std::setw(9) << px << " :";
        for (const auto& o : lvl.orders)
            std::cout << " [id=" << o.id << " qty=" << o.qty << "]";
        std::cout << "\n";
    }
    std::cout << "===================================\n";
}

BookSnapshot OrderBook::snapshot() {
    BookSnapshot snap;
    snap.seq = next_event_seq();
    snap.ts  = next_event_ts();
    for (const auto& [px, lvl] : bids_)
        snap.bids.push_back({px, lvl.total_qty});
    for (const auto& [px, lvl] : asks_)
        snap.asks.push_back({px, lvl.total_qty});
    return snap;
}

void OrderBook::clear() {
    bids_.clear();
    asks_.clear();
    order_index_.clear();
    position_tracker_ = PositionTracker{};
    trade_count_ = 0;
    std::cout << "BOOK_CLEARED\n";
}

bool OrderBook::check_invariants() const {
    bool ok = true;
    auto fail = [&](const char* msg) {
        std::cout << "INVARIANT_FAILED message=" << msg << "\n";
        ok = false;
    };

    // Explicitly verify traversal order even though std::map enforces it.
    bool first_bid = true;
    Price prev_bid = 0;
    for (const auto& [px, lvl] : bids_) {
        if (!first_bid && px >= prev_bid)
            fail("Bid side not strictly descending");
        if (lvl.price != px)
            fail("Bid PriceLevel::price does not match map key");
        first_bid = false;
        prev_bid = px;
    }

    bool first_ask = true;
    Price prev_ask = 0;
    for (const auto& [px, lvl] : asks_) {
        if (!first_ask && px <= prev_ask)
            fail("Ask side not strictly ascending");
        if (lvl.price != px)
            fail("Ask PriceLevel::price does not match map key");
        first_ask = false;
        prev_ask = px;
    }

    // 1. No crossed book
    if (!bids_.empty() && !asks_.empty()) {
        if (bids_.begin()->first >= asks_.begin()->first)
            fail("Crossed book: best_bid >= best_ask");
    }

    std::unordered_set<OrderId> seen_ids;

    // 2. total_qty consistency on bid side
    for (const auto& [px, lvl] : bids_) {
        Qty sum = 0;
        for (const auto& o : lvl.orders) {
            sum += o.qty;
            if (o.side != Side::Buy)
                fail("Sell order stored in bid book");
            if (o.price != px)
                fail("Bid order price does not match level price");
            if (!seen_ids.insert(o.id).second)
                fail("Duplicate order id in book");
        }
        if (sum != lvl.total_qty)
            fail("Bid PriceLevel::total_qty mismatch");

        // 5. No zero qty orders
        for (const auto& o : lvl.orders)
            if (o.qty <= 0) fail("Zero/negative qty order in bid book");
    }

    // 2. total_qty consistency on ask side
    for (const auto& [px, lvl] : asks_) {
        Qty sum = 0;
        for (const auto& o : lvl.orders) {
            sum += o.qty;
            if (o.side != Side::Sell)
                fail("Buy order stored in ask book");
            if (o.price != px)
                fail("Ask order price does not match level price");
            if (!seen_ids.insert(o.id).second)
                fail("Duplicate order id in book");
        }
        if (sum != lvl.total_qty)
            fail("Ask PriceLevel::total_qty mismatch");

        for (const auto& o : lvl.orders)
            if (o.qty <= 0) fail("Zero/negative qty order in ask book");
    }

    // 3 & 4. order_index <-> book consistency
    // Every index entry must be reachable
    for (const auto& [oid, loc] : order_index_) {
        const Order& o = *loc.it;
        if (o.id != oid)
            fail("order_index iterator points to wrong order");
        if (o.side != loc.side)
            fail("order_index side mismatch");
        if (o.price != loc.price)
            fail("order_index price mismatch");
        if (!seen_ids.count(oid))
            fail("order_index order id not present in book");
    }

    if (seen_ids.size() != order_index_.size())
        fail("order_index size does not match unique book order count");

    // Every book order must have an index entry
    for (const auto& [px, lvl] : bids_)
        for (const auto& o : lvl.orders)
            if (!order_index_.count(o.id))
                fail("Bid book order missing from order_index");
    for (const auto& [px, lvl] : asks_)
        for (const auto& o : lvl.orders)
            if (!order_index_.count(o.id))
                fail("Ask book order missing from order_index");

    // 6. No empty price levels
    for (const auto& [px, lvl] : bids_)
        if (lvl.orders.empty()) fail("Empty price level in bid book");
    for (const auto& [px, lvl] : asks_)
        if (lvl.orders.empty()) fail("Empty price level in ask book");

    // 10. Spread >= 0
    if (!bids_.empty() && !asks_.empty()) {
        Price sp = asks_.begin()->first - bids_.begin()->first;
        if (sp < 0) fail("Negative spread");
    }

    return ok;
}

void OrderBook::assert_or_report_invariants() const {
    check_invariants();
}
