#include "../include/udp_receiver.h"
#include <iostream>

namespace wgs {

UDPReceiver::UDPReceiver(asio::io_context &ioc, unsigned short port, MsgCallback cb)
    : m_ioc(ioc), m_sock(ioc, asio::ip::udp::endpoint(asio::ip::udp::v4(), port)), m_cb(std::move(cb)) {
}

void UDPReceiver::start() {
    do_receive();
}

void UDPReceiver::do_receive() {
    auto self = shared_from_this();
    m_sock.async_receive_from(asio::buffer(m_buf), m_remote_ep,
        [this, self](std::error_code ec, std::size_t bytes) {
            if (!ec && bytes > 0) {
                std::string s(m_buf.data(), bytes);
                // split on newlines and call the callback for each non-empty line
                std::string_view sv(s);
                size_t start = 0;
                while (start < sv.size()) {
                    size_t pos = sv.find('\n', start);
                    if (pos == std::string_view::npos) pos = sv.size();
                    std::string_view line = sv.substr(start, pos - start);
                    // trim trailing CR if present
                    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
                    if (!line.empty()) m_cb(std::string(line));
                    start = pos + 1;
                }
            }
            // continue receiving regardless of errors to keep UDP ingress live
            do_receive();
        });
}

} // namespace wgs
