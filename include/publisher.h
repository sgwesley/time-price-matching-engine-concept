#pragma once

#include <functional>
#include <string>

namespace wgs {

class StdoutPublisher {
public:
    using PopFn = std::function<bool(std::string &)>; // returns false when stopped
    explicit StdoutPublisher(PopFn pop) : m_popFn(std::move(pop)) {}
    void run();

private:
    PopFn m_popFn;
};

} // namespace wgs
