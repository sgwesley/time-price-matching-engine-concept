#include "../include/controller.h"
#include <sstream>
#include <iostream>

namespace wgs {

void OrderBookController::process(const Message &in_msg) {
    if (in_msg.type == Message::Type::New) {
        auto &book = m_books[in_msg.symbol];
        Order in_order{in_msg.user_order_id, in_msg.side, in_msg.qty, in_msg.price, in_msg.user, in_msg.symbol};

        if (in_msg.side == 'B') {
            book.add_buy_order(in_order, m_publish_cb, m_ack_include_symbol);
        } else {
            book.add_sell_order(in_order, m_publish_cb, m_ack_include_symbol);
        }

        m_order_id_book_index[in_msg.user_order_id] = in_msg.symbol;
    }
    else if (in_msg.type == Message::Type::Cancel) {
        auto book_index_it = m_order_id_book_index.find(in_msg.user_order_id);
        if (book_index_it == m_order_id_book_index.end()) {
            return; // order id not found
        }

        auto &book = m_books[book_index_it->second];
        if (book.cancel_order(in_msg.user, in_msg.user_order_id, m_publish_cb)) {
            m_order_id_book_index.erase(book_index_it);
        }
    }
}

void OrderBookController::print_books() {
    for (const auto &[symbol, book] : m_books) {
        std::cout << "=> Book " << symbol << std::endl;
        book.print();
        book.print_order_ids();
    }
}

} // namespace wgs
