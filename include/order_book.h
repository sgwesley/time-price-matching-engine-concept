#pragma once

#include <cstdint>
#include <map>
#include <unordered_map>
#include <deque>
#include <string>
#include <optional>
#include <mutex>
#include "message.h"
#include <functional>
#include <sstream>

namespace wgs {

struct Order {
    uint64_t id;
    char side; // 'B' or 'S'
    uint64_t qty;
    uint64_t price;
    uint64_t user;
    std::string symbol;
};

// Simple price-time order book for one symbol
class OrderBook {
public:
    OrderBook() = default;

    // add order, providing a publisher callback which the book uses the send responses (e.g., acknowledgements, trades, ToB updates)
    void add_buy_order(Order &o, std::function<void(std::string)> publish_cb, bool include_symbol_in_ack = false);
    void add_sell_order(Order &o, std::function<void(std::string)> publish_cb, bool include_symbol_in_ack = false);
    
    // cancel by id
    bool cancel_order(uint64_t user, uint64_t order_id, std::function<void(std::string)> publish_cb);

    void print() const;

    void print_order_ids() const;

private:
    template <typename T>
    void check_TOB_change(uint64_t& side_TOB_price, const char side, const T& orders, std::function<void(std::string)> publish_cb) {
        std::ostringstream out;
        if (!orders.empty()) {
            side_TOB_price = orders.cbegin()->first;
            uint64_t totalQty = 0;
            for (const auto &o : orders.cbegin()->second) totalQty += o.qty;
            out << "B, " << side << ", " << side_TOB_price << ", " << totalQty;
        } else {
            side_TOB_price = 0;
            out << "B, " << side << ", -, -";
        }
        publish_cb(out.str());
    }

private:
    // price -> queue of orders (price-time)
    std::map<uint64_t, std::deque<Order>, std::greater<uint64_t>> m_buy_orders; // (bid) high->low
    std::map<uint64_t, std::deque<Order>> m_sell_orders; // (ask) low->high

    uint64_t m_bid_TOB_price{0};
    uint64_t m_ask_TOB_price{0};
    
    // id map for cancellation
    std::unordered_map<uint64_t, std::pair<uint64_t,char>> m_order_id_index;
};

} // namespace wgs
