#pragma once

#include <asio.hpp>
#include <functional>
#include <string>
#include <memory>

namespace wgs {

class UDPReceiver : public std::enable_shared_from_this<UDPReceiver> {
public:
    using MsgCallback = std::function<void(std::string)>;

    UDPReceiver(asio::io_context &ioc, unsigned short port, MsgCallback cb);

    void start();

private:
    void do_receive();

    asio::io_context &m_ioc;
    asio::ip::udp::socket m_sock;
    asio::ip::udp::endpoint m_remote_ep;
    enum { BUF_SIZE = 512 };
    std::array<char, BUF_SIZE> m_buf{};
    MsgCallback m_cb;
};

} // namespace wgs
