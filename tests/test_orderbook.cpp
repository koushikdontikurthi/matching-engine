#include "OrderBook.h"
#include "ReplayEngine.h"
#include <gtest/gtest.h>

TEST(OrderBookTest, FullMatch){
    OrderBook book;

    Order sell;
    sell.id = 1;
    sell.side = Side::Sell;
    sell.type = OrderType::Limit;
    sell.price = 100;
    sell.quantity = 10;
    sell.sequence = 1;
    book.addOrder(sell);

    Order buy;
    buy.id = 2;
    buy.side = Side::Buy;
    buy.type = OrderType::Limit;
    buy.price = 100;
    buy.quantity = 10;
    buy.sequence = 2;
    book.addOrder(buy);

    // After matching, both orders should be fully filled and removed from the order book
    EXPECT_TRUE(book.getBids().empty());
    EXPECT_TRUE(book.getAsks().empty());

}

TEST(OrderBookTest, PartialMatch){
    OrderBook book;

    Order sell;
    sell.id = 1;
    sell.side = Side::Sell;
    sell.type = OrderType::Limit;
    sell.price = 100;
    sell.quantity = 5;
    sell.sequence = 1;
    book.addOrder(sell);

    Order buy;
    buy.id = 2;
    buy.side = Side::Buy;
    buy.type = OrderType::Limit;
    buy.price = 100;
    buy.quantity = 10; // Partial fill
    buy.sequence = 2;
    book.addOrder(buy);

    // After matching, the sell order should have 5 units remaining
    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_FALSE(book.getBids().empty());
    EXPECT_EQ(book.getBids().begin()->second.orders.front().quantity, 5);
}

TEST(OrderBookTest, NoMatch){
    OrderBook book;

    Order sell;
    sell.id = 1;
    sell.side = Side::Sell;
    sell.type = OrderType::Limit;
    sell.price = 100;
    sell.quantity = 10;
    sell.sequence = 1;
    book.addOrder(sell);

    Order buy;
    buy.id = 2;
    buy.side = Side::Buy;
    buy.type = OrderType::Limit;
    buy.price = 90; // No match
    buy.quantity = 10;
    buy.sequence = 2;
    book.addOrder(buy);

    // After adding, both orders should remain in the order book
    EXPECT_FALSE(book.getBids().empty());
    EXPECT_FALSE(book.getAsks().empty());

}

TEST(OrderBookTest, CancelOrder){
    OrderBook book;

    Order sell;
    sell.id = 1;
    sell.side = Side::Sell;
    sell.type = OrderType::Limit;
    sell.price = 100;
    sell.quantity = 10;
    sell.sequence = 1;
    book.addOrder(sell);

    // Cancel the order
    book.cancelOrder(1);

    // After cancellation, the order book should be empty
    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_TRUE(book.getBids().empty());

}

TEST(OrderBookTest, PriceTimePriority){
    OrderBook book;

    Order sell1;
    sell1.id = 1;
    sell1.side = Side::Sell;
    sell1.type = OrderType::Limit;
    sell1.price = 100;
    sell1.quantity = 5;
    sell1.sequence = 1;
    book.addOrder(sell1);

    Order sell2;
    sell2.id = 2;
    sell2.side = Side::Sell;
    sell2.type = OrderType::Limit;
    sell2.price = 100;
    sell2.quantity = 5;
    sell2.sequence = 2; // Later sequence
    book.addOrder(sell2);

    Order buy;
    buy.id = 3;
    buy.side = Side::Buy;
    buy.type = OrderType::Limit;
    buy.price = 100;
    buy.quantity = 5; // Should fill both buys
    buy.sequence = 3;
    book.addOrder(buy);

    // After matching, both buy orders should be filled in FIFO order
    EXPECT_TRUE(book.getBids().empty());
    EXPECT_FALSE(book.getAsks().empty());
    EXPECT_EQ(book.getAsks().begin()->second.orders.front().id, 2);

}

TEST(OrderBookTest, Replay){
    std::vector<Event> events;

    // Add a sell order
    Order sell;
    sell.id = 1;
    sell.side = Side::Sell;
    sell.type = OrderType::Limit;
    sell.price = 100;
    sell.quantity = 10;
    sell.sequence = 1;

    events.push_back({EventType::AddOrder, sell, 0});

    // Add a buy order that matches the sell order
    Order buy;
    buy.id = 2;
    buy.side = Side::Buy;
    buy.type = OrderType::Limit;
    buy.price = 100;
    buy.quantity = 5;
    buy.sequence = 2;

    events.push_back({EventType::AddOrder, buy, 0});

    // Cancel the buy order (should have no effect since it's already filled)
    events.push_back({EventType::CancelOrder, {}, 1});
    OrderBook book;
    ReplayEngine engine;
    engine.run(events, book);

    EXPECT_TRUE(book.getBids().empty());
    EXPECT_TRUE(book.getAsks().empty());
    
}

TEST(OrderBookTest, FilledOrderRemovedFromIndex){
    OrderBook book;

    Order sell{};
    sell.id = 1; sell.side = Side::Sell; sell.type = OrderType::Limit;
    sell.price = 100; sell.quantity = 10; sell.sequence = 1;
    book.addOrder(sell);

    Order buy{};
    buy.id = 2; buy.side = Side::Buy; buy.type = OrderType::Limit;
    buy.price = 100; buy.quantity = 10; buy.sequence = 2;
    book.addOrder(buy);

    EXPECT_EQ(book.orderCount(), 0u);
}


TEST(OrderBookTest, ManyFillsAtOneLevel){
    OrderBook book;
    for (uint64_t i = 1; i <= 50; ++i) {
        Order s{};
        s.id = i; s.side = Side::Sell; s.type = OrderType::Limit;
        s.price = 100; s.quantity = 1; s.sequence = i;
        book.addOrder(s);
    }
    Order b{};
    b.id = 100; b.side = Side::Buy; b.type = OrderType::Limit;
    b.price = 100; b.quantity = 50; b.sequence = 100;
    book.addOrder(b);

    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_EQ(book.orderCount(), 0u);
}

TEST(OrderBookTest, MarketBuyFillsAgainstAsk){
    OrderBook book;

    Order sell{};
    sell.id = 1; sell.side = Side::Sell; sell.type = OrderType::Limit;
    sell.price = 100; sell.quantity = 10; sell.sequence = 1;
    book.addOrder(sell);

    Order buy{};
    buy.id = 2; buy.side = Side::Buy; buy.type = OrderType::Market;
    buy.quantity = 10; buy.sequence = 2;   // no price: it's a market order
    book.addOrder(buy);

    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_TRUE(book.getBids().empty());
}

TEST(OrderBookTest, MarketSellFillsAgainstBid){
    OrderBook book;

    Order buy{};
    buy.id = 1; buy.side = Side::Buy; buy.type = OrderType::Limit;
    buy.price = 100; buy.quantity = 10; buy.sequence = 1;
    book.addOrder(buy);

    Order sell{};
    sell.id = 2; sell.side = Side::Sell; sell.type = OrderType::Market;
    sell.quantity = 10; sell.sequence = 2;   // no price: it's a market order
    book.addOrder(sell);

    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_TRUE(book.getBids().empty());
}

TEST(OrderBookTest, MarketOrderNeverRests){
    OrderBook book;

    Order buy{};
    buy.id = 1; buy.side = Side::Buy; buy.type = OrderType::Market;
    buy.quantity = 10; buy.sequence = 1;   // no price
    book.addOrder(buy);

    EXPECT_TRUE(book.getBids().empty());
    EXPECT_TRUE(book.getAsks().empty());
    EXPECT_EQ(book.orderCount(), 0u);
}