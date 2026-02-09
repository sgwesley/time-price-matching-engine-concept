#include <gtest/gtest.h>

#include <vector>
#include <string>
#include <algorithm>

#include "../include/message.h"
#include "../include/controller.h"

TEST(ControllerPublishTest, scenario1_BalancedBook) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // hit book on each side, generate trades, TOB = 9/12
        "N, 1, IBM, 11, 100, B, 3",
        "N, 2, IBM, 10, 100, S, 103",

        // replenish book on each side, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 4",
        "N, 2, IBM, 11, 100, S, 104",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",

        "A, 1, 3",
        "T, 1, 3, 2, 102, 11, 100",
        "B, S, 12, 100",
        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 100",
        "B, B, 9, 100",

        "A, 1, 4",
        "B, B, 10, 100",
        "A, 2, 104",
        "B, S, 11, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario2_ShallowBid) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, shallow bid, TOB = 10/11
        "N, 1, AAPL, 10, 100, B, 1",
        "N, 1, AAPL, 12, 100, S, 2",
        "N, 2, AAPL, 11, 100, S, 102",

        // hit bid, generate trade, TOB = -/11
        "N, 2, AAPL, 10, 100, S, 103",

        // replenish bid, TOB = 10/11
        "N, 1, AAPL, 10, 100, B, 3",
        "F",
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 102",
        "B, S, 11, 100",

        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 100",
        "B, B, -, -",
        "A, 1, 3",
        "B, B, 10, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario3_ShallowAsk) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, shallow ask, TOB = 10/11
        "N, 1, VAL, 10, 100, B, 1",
        "N, 2, VAL, 9, 100, B, 101",
        "N, 2, VAL, 11, 100, S, 102",

        // hit ask, generate trade, TOB = 10/-
        "N, 1, VAL, 11, 100, B, 2",

        // replenish ask, TOB = 10/11
        "N, 2, VAL, 11, 100, S, 103",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 1, 2",
        "T, 1, 2, 2, 102, 11, 100",
        "B, S, -, -",
        "A, 2, 103",
        "B, S, 11, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario4_BalancedBookLimitBelowBestBid) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // limit below best bid, generate trade, TOB = 9/11
        "N, 2, IBM, 9, 100, S, 103",
        "F",
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 100",
        "B, B, 9, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario5_BalancedBookLimitAboveBestAsk) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // limit above best ask, generate trade, TOB = 10/12
        "N, 1, IBM, 12, 100, B, 103",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 1, 103",
        "T, 1, 103, 2, 102, 11, 100",
        "B, S, 12, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario6_BalancedBookMarketSell) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // market sell, generate trade, TOB = 9/11
        "N, 2, IBM, 0, 100, S, 103",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 100",
        "B, B, 9, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario7_BalancedBookMarketBuy) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // market buy, generate trade, TOB = 10/12
        "N, 1, IBM, 0, 100, B, 3",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 1, 3",
        "T, 1, 3, 2, 102, 11, 100",
        "B, S, 12, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario8_TightenSpreadNewLimitOrders) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        //build book, TOB = 10/15
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 16, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 15, 100, S, 102",

        // new bid, ask TOB = 11/14
        "N, 2, IBM, 11, 100, B, 103",
        "N, 1, IBM, 14, 100, S, 3",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 16, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 15, 100",
        "A, 2, 103",
        "B, B, 11, 100",
        "A, 1, 3",
        "B, S, 14, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario9_BalancedBookMarketBuyPartial) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // market sell, generate partial trade, TOB = 10/11
        "N, 2, IBM, 0, 20, S, 103",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 20",
        "B, B, 10, 80"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario10_BalancedBookLimitBuyPartial) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // market buy, generate partial trade, TOB = 10/11
        "N, 1, IBM, 0, 20, B, 3",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 1, 3",
        "T, 1, 3, 2, 102, 11, 20",
        "B, S, 11, 80"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario11_BalancedBookLimitSellPartial) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // limit sell, generate partial trade, TOB = 10/11
        "N, 2, IBM, 10, 20, S, 103",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 2, 103",
        "T, 1, 1, 2, 103, 10, 20",
        "B, B, 10, 80"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario12_BalancedBookLimitBuyPartial) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // limit buy, generate partial trade, TOB = 10/11
        "N, 1, IBM, 11, 20, B, 3",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 1, 3",
        "T, 1, 3, 2, 102, 11, 20",
        "B, S, 11, 80"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario13_BalancedBookMultipleOrdersAtBestBidOffer) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",
        "N, 2, IBM, 10, 50, B, 103",
        "N, 1, IBM, 11, 50, S, 3",

        // market buy and sell, generate trades, TOB = 10/11
        "N, 1, IBM, 11, 100, B, 4",
        "N, 2, IBM, 10, 100, S, 104",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "A, 2, 103",
        "B, B, 10, 150",
        "A, 1, 3",
        "B, S, 11, 150",
        "A, 1, 4",
        "T, 1, 4, 2, 102, 11, 100",
        "B, S, 11, 50",
        "A, 2, 104",
        "T, 1, 1, 2, 104, 10, 100",
        "B, B, 10, 50"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario14_BalancedBookCancelBestBidAndOffer) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // limit buy, generate partial trade, TOB = 9/12 (NOTE: partial trade?)
        "C, 1, 1",
        "C, 2, 102",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "C, 1, 1",
        "B, B, 9, 100",
        "C, 2, 102",
        "B, S, 12, 100"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario15_BalancedBookCancelBehindBestBidAndOffer) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // cancel orders, TOB = 10/11
        "C, 1, 2",
        "C, 2, 101",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "C, 1, 2",
        "C, 2, 101"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}

TEST(ControllerPublishTest, scenario16_BalancedBookCancelAllBids) {
    std::vector<std::string> published;
    auto pub_cb = [&](std::string s){ published.push_back(std::move(s)); };

    wgs::OrderBookController controller(pub_cb);

    const std::vector<std::string> inputs = {
        // build book, TOB = 10/11
        "N, 1, IBM, 10, 100, B, 1",
        "N, 1, IBM, 12, 100, S, 2",
        "N, 2, IBM, 9, 100, B, 101",
        "N, 2, IBM, 11, 100, S, 102",

        // cancel all bids, TOB = -/11
        "C, 1, 1",
        "C, 2, 101",
        "F"
    };

    for (const auto &ln : inputs) {
        auto m = wgs::Message::from_csv(ln);
        ASSERT_TRUE(m.has_value());
        controller.process(*m);
    }

    std::vector<std::string> expected = {
        "A, 1, 1",
        "B, B, 10, 100",
        "A, 1, 2",
        "B, S, 12, 100",
        "A, 2, 101",
        "A, 2, 102",
        "B, S, 11, 100",
        "C, 1, 1",
        "B, B, 9, 100",
        "C, 2, 101",
        "B, B, -, -"
    };

    if (published.size() != expected.size()) {
        std::cout << "Published messages:" << std::endl;
        for (const auto &s : published) {
            std::cout << s << std::endl;
        }
    }

    ASSERT_EQ(published.size(), expected.size()) << "Published count(" << published.size() << ") differs from expected(" << expected.size() << ")";

    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(published[i], expected[i]) << "Mismatch at index " << i;
    }
}
