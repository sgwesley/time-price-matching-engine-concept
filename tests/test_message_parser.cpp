#include <gtest/gtest.h>

#include <optional>

#include "../include/message.h"

using wgs::Message;

TEST(MessageParserTest, ParsesMessageNewBuySide) {
    auto m = Message::from_csv("N, 1, IBM, 10, 100, B, 1");
    ASSERT_TRUE(m.has_value());
    EXPECT_EQ(m->type, Message::Type::New);
    EXPECT_EQ(m->user, 1);
    EXPECT_EQ(m->symbol, "IBM");
    EXPECT_EQ(m->price, 10);
    EXPECT_EQ(m->qty, 100u);
    EXPECT_EQ(m->side, 'B');
    EXPECT_EQ(m->user_order_id, 1);
}

 TEST(MessageParserTest, ParsesMessageNewSellSide) {
    auto m = Message::from_csv("N, 1, IBM, 12, 100, S, 2");
    ASSERT_TRUE(m.has_value());
    EXPECT_EQ(m->type, Message::Type::New);
    EXPECT_EQ(m->user, 1);
    EXPECT_EQ(m->symbol, "IBM");
    EXPECT_EQ(m->price, 12);
    EXPECT_EQ(m->qty, 100u);
    EXPECT_EQ(m->side, 'S');
    EXPECT_EQ(m->user_order_id, 2);
}

TEST(MessageParserTest, ParsesMessageCancel) {
    auto m = Message::from_csv("C, 1, 1");
    ASSERT_TRUE(m.has_value());
    EXPECT_EQ(m->type, Message::Type::Cancel);
    EXPECT_EQ(m->user, 1);
    EXPECT_EQ(m->user_order_id, 1);
}

TEST(MessageParserTest, ParsesMessageFlush) {
    auto m = Message::from_csv("F");
    ASSERT_TRUE(m.has_value());
    EXPECT_EQ(m->type, Message::Type::Flush);
}
