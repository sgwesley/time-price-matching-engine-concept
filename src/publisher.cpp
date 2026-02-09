#include "../include/publisher.h"
#include <iostream>

namespace wgs {

void StdoutPublisher::run() {
    std::string out;
    while (m_popFn(out)) {
        // keep printing fast and simple
        if (!out.empty()) {
            std::cout << out << std::endl;
            out.clear();
        }
    }
}

} // namespace wgs
