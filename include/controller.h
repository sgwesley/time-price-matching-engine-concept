#pragma once

#include "order_book.h"
#include "message.h"
#include <string>
#include <unordered_map>
#include <mutex>
#include <functional>

namespace wgs {

// Controller holds multiple order books indexed by symbol.
class OrderBookController {
public:
    // Require a publisher callback at construction time
    explicit OrderBookController(std::function<void(std::string)> publish_cb, bool ack_include_symbol = false)
        : m_publish_cb(std::move(publish_cb)), m_ack_include_symbol(ack_include_symbol) {}

    // Process parsed message
    void process(const Message &m);

    // Iterate and print all books (for debugging)
    void print_books();

private:
    std::unordered_map<std::string, OrderBook> m_books;
    std::unordered_map<uint64_t, std::string> m_order_id_book_index;
    std::function<void(std::string)> m_publish_cb;
    bool m_ack_include_symbol{false};
};

} // namespace wgs
