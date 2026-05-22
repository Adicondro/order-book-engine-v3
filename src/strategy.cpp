#include "orderbook/strategy.hpp"

#include <cstdlib>

SimpleMarketMaker::SimpleMarketMaker(Qty order_size, Qty max_pos,
                                     Price min_spread_ticks)
    : order_size_(order_size), max_pos_(max_pos),
      min_spread_(min_spread_ticks) {}

void SimpleMarketMaker::on_book_update(const OrderBook& /*book*/) {}
void SimpleMarketMaker::on_trade(const Trade& /*trade*/) {}

void SimpleMarketMaker::generate_orders(OrderBook& book, OrderId& next_id) {
    auto bb = book.best_bid();
    auto ba = book.best_ask();
    if (!bb || !ba) return;

    Price sp = *ba - *bb;
    if (sp < min_spread_) return; // spread too tight to quote profitably

    // Cancel previous quotes (simplified: just generate new ones)
    // In a real MM we'd track and cancel. Here we only add if no position risk.
    if (std::abs(pos_) + order_size_ > max_pos_) return;

    Price buy_px  = *bb + 1;
    Price sell_px = *ba - 1;

    if (buy_px >= sell_px) return; // would create crossed quotes

    book.add_limit_order(next_id++, Side::Buy,  buy_px,  order_size_);
    book.add_limit_order(next_id++, Side::Sell, sell_px, order_size_);

    // Track position naively (actual fills not hooked here for simplicity)
}
