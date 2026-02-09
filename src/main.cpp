#include <iostream>
#include <thread>
#include <memory>
#include <atomic>
#include <chrono>

#include "../include/message.h"
#include "../include/controller.h"
#include "../include/udp_receiver.h"
#include "../include/publisher.h"

#include <readerwriterqueue.h>

constexpr std::size_t QUEUE_CAPACITY = 1 << 16;

using namespace wgs;

int main(int argc, char* argv[]) {
    moodycamel::ReaderWriterQueue<std::string> ingress_q(QUEUE_CAPACITY);
    moodycamel::ReaderWriterQueue<std::string> publish_q(QUEUE_CAPACITY);

    asio::io_context ioc;

    // Parse optional CLI flags (very small, only --ack-include-symbol)
    bool ack_include_symbol = false;
    for (int i = 1; i < argc; ++i) {
        std::string a(argv[i]);
        if (a == "--ack-include-symbol") ack_include_symbol = true;
    }

    // Publish callback: controller will forward textual results directly into publish_q
    auto controller = std::make_shared<wgs::OrderBookController>(
        [&publish_q](std::string s){ publish_q.enqueue(std::move(s)); },
        ack_include_symbol
    );
    std::atomic<bool> running{true};

    auto recv_cb = [&](std::string s) { ingress_q.enqueue(std::move(s)); };

    auto receiver = std::make_shared<wgs::UDPReceiver>(ioc, 1234, recv_cb);
    receiver->start();

    std::thread asio_thread([&]{ ioc.run(); });

    std::thread worker([&]{
        std::string raw;
        while (running.load()) {
            if (ingress_q.try_dequeue(raw)) {
                auto maybe = wgs::Message::from_csv(raw);
                if (maybe) {
                    // Controller publishes results via the registered callback.
                    controller->process(*maybe);

                    // TODO: on flush handling publish_q must print all messages in the queue before continuing
                }
            } else {
                std::this_thread::sleep_for(std::chrono::microseconds(50));
            }
        }
    });

    wgs::StdoutPublisher pub([&](std::string &out) {
        std::string tmp;
        if (publish_q.try_dequeue(tmp)) {
            out = std::move(tmp);
            return true;
        }

        if (!running.load()) {
            return false;
        }

        std::this_thread::sleep_for(std::chrono::microseconds(50));
        return true;
    });

    std::thread pub_thread([&]{ pub.run(); });

    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    running.store(false);

    ioc.stop();
    asio_thread.join();
    worker.join();
    pub_thread.join();

    return 0;
}
