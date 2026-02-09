#include "../include/order_book.h"
#include <iostream>

namespace wgs {

void OrderBook::add_buy_order(Order &in_order, std::function<void(std::string)> publish_cb, bool include_symbol_in_ack) {
    std::ostringstream out;
    out << "A, " << in_order.user << ", " << in_order.id;
    if (include_symbol_in_ack) {
        out << ", " << in_order.symbol;
    }
    publish_cb(out.str());
    out.str("");
    out.clear();

    // check for immediate match (best available sell orders)
    if (!m_sell_orders.empty() && (in_order.price == 0 || m_sell_orders.begin()->first <= in_order.price)) {
        auto executedPrice = m_sell_orders.begin()->first;
        auto &dq = m_sell_orders.begin()->second;
        while (!dq.empty() && in_order.qty > 0) {
            Order &resting = dq.front();
            if (in_order.price == 0 && in_order.qty > resting.qty) {
                // market order
                break;
            }

            uint64_t traded_qty = std::min(in_order.qty, resting.qty);

            // publish trade
            out << "T, " << in_order.user << ", " << in_order.id << ", " << resting.user << ", " << resting.id << ", " << executedPrice << ", " << traded_qty;
            publish_cb(out.str());
            out.str("");
            out.clear();

            in_order.qty -= traded_qty;
            resting.qty -= traded_qty;
            if (resting.qty == 0) {
                dq.pop_front();
                m_order_id_index.erase(resting.id);
            }
        }
        if (dq.empty()) {
            m_sell_orders.erase(executedPrice);
            if (executedPrice == m_ask_TOB_price) {
                // publish new ToB ask update
                check_TOB_change(m_ask_TOB_price, 'S', m_sell_orders, publish_cb);
            }
        } else {
            if (in_order.qty == 0) {
                // fully filled
                check_TOB_change(m_ask_TOB_price, 'S', m_sell_orders, publish_cb);
            }
        }
        
        if (in_order.qty > 0) {
            // remaining qty goes to book
            m_buy_orders[in_order.price].push_back(in_order);
            m_order_id_index[in_order.id] = {in_order.price, in_order.side};
        }
    } else {
        // no immediate match, add to book
        m_buy_orders[in_order.price].push_back(in_order);
        m_order_id_index[in_order.id] = {in_order.price, in_order.side};
    }

    // publish top-of-book update for bid if needed
    if (m_buy_orders.begin()->first == in_order.price) {
        m_bid_TOB_price = in_order.price;
        uint64_t totalQty = 0;
        for (const auto &o : m_buy_orders.begin()->second) totalQty += o.qty;
        out << "B, " << in_order.side << ", " << in_order.price << ", " << totalQty;
        publish_cb(out.str());
    }
}

void OrderBook::add_sell_order(Order &in_order, std::function<void(std::string)> publish_cb, bool include_symbol_in_ack) {
    std::ostringstream out;
    out << "A, " << in_order.user << ", " << in_order.id;
    if (include_symbol_in_ack) {
        out << ", " << in_order.symbol;
    }

    publish_cb(out.str());
    out.str("");
    out.clear();

    // check for immediate match (best available buy orders)
    if (!m_buy_orders.empty() && (in_order.price == 0 || m_buy_orders.begin()->first >= in_order.price)) {
        auto executedPrice = m_buy_orders.begin()->first;
        auto &dq = m_buy_orders.begin()->second;
        while (!dq.empty() && in_order.qty > 0) {
            Order &resting = dq.front();
            if (in_order.price == 0 && in_order.qty > resting.qty) {
                // market order
                break;
            }

            uint64_t traded_qty = std::min(in_order.qty, resting.qty);

            // publish trade
            out << "T, " << resting.user << ", " << resting.id << ", " << in_order.user << ", " << in_order.id << ", " << executedPrice << ", " << traded_qty;
            publish_cb(out.str());
            out.str("");
            out.clear();

            in_order.qty -= traded_qty;
            resting.qty -= traded_qty;
            if (resting.qty == 0) {
                dq.pop_front();
                m_order_id_index.erase(resting.id);
            }
        }
        if (dq.empty()) {
            m_buy_orders.erase(executedPrice);
            if (executedPrice == m_bid_TOB_price) {
                // publish new ToB bid update
                check_TOB_change(m_bid_TOB_price, 'B', m_buy_orders, publish_cb);
                
            }
        } else {
            if (in_order.qty == 0) {
                // fully filled
                check_TOB_change(m_bid_TOB_price, 'B', m_buy_orders, publish_cb);
            }
        }
        
        if (in_order.qty > 0) {
            // remaining qty goes to book
            m_sell_orders[in_order.price].push_back(in_order);
            m_order_id_index[in_order.id] = {in_order.price, in_order.side};
        }
    } else {
        // no immediate match, add to book
        m_sell_orders[in_order.price].push_back(in_order);
        m_order_id_index[in_order.id] = {in_order.price, in_order.side};
    }

    // publish top-of-book update for ASK if needed
    if (m_sell_orders.begin()->first == in_order.price) {
        m_ask_TOB_price = in_order.price;
        uint64_t totalQty = 0;
        for (const auto &o : m_sell_orders.begin()->second) totalQty += o.qty;
        out << "B, " << in_order.side << ", " << in_order.price << ", " << totalQty;
        publish_cb(out.str());
    }    
}

bool OrderBook::cancel_order(uint64_t user, uint64_t order_id, std::function<void(std::string)> publish_cb) {
    std::ostringstream out;
    auto it = m_order_id_index.find(order_id);
    if (it == m_order_id_index.end()) {
        // order id not found
        return false;
    }

    bool cancelled = false;
    uint64_t price = it->second.first;
    char side = it->second.second;
    if (side == 'B') {
        auto map_it = m_buy_orders.find(price);
        if (map_it != m_buy_orders.end()) {
            auto &dq = map_it->second;
            for (auto dq_it = dq.begin(); dq_it != dq.end(); ++dq_it) {
                if (dq_it->id == order_id && dq_it->user == user) {
                    dq_it = dq.erase(dq_it);
                    m_order_id_index.erase(it);
                    
                    out << "C, " << user << ", " << order_id;
                    publish_cb(out.str());
                    cancelled = true;

                    if (dq.empty()) {
                        m_buy_orders.erase(map_it);
                        if (price == m_bid_TOB_price) {
                            // publish new ToB bid update
                            check_TOB_change(m_bid_TOB_price, 'B', m_buy_orders, publish_cb);
                        }
                    }

                    break;
                }
            }
        }
    } else if (side == 'S') {
        auto map_it = m_sell_orders.find(price);
        if (map_it != m_sell_orders.end()) {
            auto &dq = map_it->second;
            for (auto dq_it = dq.begin(); dq_it != dq.end(); ++dq_it) {
                if (dq_it->id == order_id && dq_it->user == user) {
                    dq_it = dq.erase(dq_it);
                    m_order_id_index.erase(it);
                    
                    out << "C, " << user << ", " << order_id;
                    publish_cb(out.str());
                    cancelled = true;

                    if (dq.empty()) {
                        m_sell_orders.erase(map_it);
                        if (price == m_ask_TOB_price) {
                            // publish new ToB ask update
                            check_TOB_change(m_ask_TOB_price, 'S', m_sell_orders, publish_cb);
                        }
                    }

                    break;
                }
            }
        }
    }

    return cancelled;
}

void OrderBook::print() const {
    std::cout << "Buy Orders:" << std::endl;
    for (const auto& [price, orders] : m_buy_orders) {
        for (const auto& order : orders) {
            std::cout << "- ID: " << order.id << ", User: " << order.user << ", Qty: " << order.qty << ", Price: " << price << std::endl;
        }
    }
    std::cout << "Sell Orders:" << std::endl;
    for (const auto& [price, orders] : m_sell_orders) {
        for (const auto& order : orders) {
            std::cout << "- ID: " << order.id << ", User: " << order.user << ", Qty: " << order.qty << ", Price: " << price << std::endl;
        }
    }
}

void OrderBook::print_order_ids() const {
    std::cout << "== Orders IDs ==" << std::endl;
    for (const auto& [id, info] : m_order_id_index) {
        std::cout << "Existing order id: " << id << " price: " << info.first << " side: " << info.second << std::endl;
    }
}

} // namespace wgs
