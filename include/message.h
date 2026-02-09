#pragma once

#include <string>
#include <optional>
#include <charconv>
#include <cstdint>

namespace wgs {

struct Message {
    enum class Type { New, Cancel, Flush } type;
    uint64_t user;
    std::string symbol;
    uint64_t price;
    uint64_t qty;
    char side{'-'};
    uint64_t user_order_id;

    /* 
     * Very small CSV parser: type (N/C/F),user(int),symbol,string,price(int),qty(int),side(char B or S),userOrderId(int)
     * Examples:
     * N, 1, IBM, 10, 100, B, 1
     * N, 1, IBM, 12, 100, S, 2
     * C, 1, 1
     * F
     */

    static std::optional<Message> from_csv(std::string_view s) {
        // Remove all spaces from the input to simplify token parsing.
        std::string cleaned;
        cleaned.reserve(s.size());
        for (char c : s) if (c != ' ') cleaned.push_back(c);
        s = std::string_view(cleaned);

        Message m;
        size_t i = 0;

        auto next = [&](std::string_view &out) -> bool {
            if (i >= s.size()) return false;
            size_t j = s.find(',', i);
            if (j == std::string_view::npos) j = s.size();
            out = s.substr(i, j - i);
            i = (j == s.size()) ? j : j + 1;
            return true;
        };

        std::string_view tok;
        if (!next(tok))
            return std::nullopt; // type

        if (tok == "N") m.type = Type::New;
        else if (tok == "C") m.type = Type::Cancel;
        else if (tok == "F") m.type = Type::Flush;
        else
            return std::nullopt;

        if (m.type == Type::Flush)
            return m;

        if (!next(tok))
            return std::nullopt; // user
        int u = 0;
        auto [p1, e1] = std::from_chars(tok.data(), tok.data() + tok.size(), u);
        if (e1 != std::errc()) return std::nullopt;
        m.user = u;

        if (m.type == Type::Cancel) {
            if (!next(tok))
                return std::nullopt; // userOrderId
            uint64_t uo = 0;
            auto [p4, e4] = std::from_chars(tok.data(), tok.data() + tok.size(), uo);
            if (e4 != std::errc())
                return std::nullopt;
            
                m.user_order_id = uo;
            return m;
        }

        if (!next(tok))
            return std::nullopt; // symbol
        m.symbol = std::string(tok);

        if (!next(tok))
            return std::nullopt; // price
        uint64_t pr = 0;
        auto [p2, e2] = std::from_chars(tok.data(), tok.data() + tok.size(), pr);
        if (e2 != std::errc()) return std::nullopt;
        m.price = pr;

        if (!next(tok))
            return std::nullopt; // qty
        uint64_t q = 0;
        auto [p3, e3] = std::from_chars(tok.data(), tok.data() + tok.size(), q);
        if (e3 != std::errc())
            return std::nullopt;
        m.qty = q;

        if (!next(tok))
            return std::nullopt; // side
        if (!tok.empty()) m.side = tok[0];

        if (!next(tok))
            return std::nullopt; // userOrderId
        uint64_t uo = 0;
        auto [p4, e4] = std::from_chars(tok.data(), tok.data() + tok.size(), uo);
        if (e4 != std::errc())
            return std::nullopt;
        m.user_order_id = uo;

        return m;
    }
};

} // namespace wgs
