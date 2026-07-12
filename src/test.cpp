#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <functional>

#include "OrderBook.hpp"

namespace {

class TestFailure : public std::runtime_error {
public:
    explicit TestFailure(const std::string& message)
        : std::runtime_error(message) {}
};

template <typename T>
std::string as_string(const T& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}

#define REQUIRE_TRUE(condition)                                                     \
    do {                                                                            \
        if (!(condition)) {                                                         \
            throw TestFailure(std::string("Expected true: ") + #condition +        \
                              " at line " + std::to_string(__LINE__));              \
        }                                                                           \
    } while (false)

#define REQUIRE_FALSE(condition)                                                    \
    do {                                                                            \
        if (condition) {                                                            \
            throw TestFailure(std::string("Expected false: ") + #condition +       \
                              " at line " + std::to_string(__LINE__));              \
        }                                                                           \
    } while (false)

#define REQUIRE_EQ(actual, expected)                                                \
    do {                                                                            \
        const auto actual_value = (actual);                                         \
        const auto expected_value = (expected);                                     \
        if (!(actual_value == expected_value)) {                                    \
            throw TestFailure(std::string("Expected ") + #actual + " == " +       \
                              #expected + ", but got " +                            \
                              as_string(actual_value) + " and " +                   \
                              as_string(expected_value) + " at line " +             \
                              std::to_string(__LINE__));                             \
        }                                                                           \
    } while (false)

#define REQUIRE_THROWS_AS(expression, exception_type)                               \
    do {                                                                            \
        bool expected_exception_thrown = false;                                     \
        try {                                                                       \
            (void)(expression);                                                     \
        } catch (const exception_type&) {                                           \
            expected_exception_thrown = true;                                      \
        } catch (...) {                                                             \
            throw TestFailure(std::string("Wrong exception from: ") + #expression +\
                              " at line " + std::to_string(__LINE__));              \
        }                                                                           \
        if (!expected_exception_thrown) {                                           \
            throw TestFailure(std::string("Expected exception ") +                \
                              #exception_type + " from: " + #expression +          \
                              " at line " + std::to_string(__LINE__));              \
        }                                                                           \
    } while (false)

Order make_limit(uint64_t id,
                 Side side,
                 uint64_t price,
                 uint64_t quantity,
                 uint64_t timestamp = 0) {
    return Order(id, id + 1000, "TEST", side, OrderType::LIMIT,
                 price, quantity, timestamp);
}

Order make_market(uint64_t id,
                  Side side,
                  uint64_t quantity,
                  uint64_t timestamp = 0) {
    return Order(id, id + 1000, "TEST", side, OrderType::MARKET,
                 0, quantity, timestamp);
}

void test_order_quantity_initialization() {
    Order order = make_limit(1, Side::BUY, 100, 25);
    REQUIRE_EQ(order.quantity, uint64_t{25});
    REQUIRE_EQ(order.remaining_quantity, uint64_t{25});
    REQUIRE_EQ(order.status, Status::PENDING);
}

void test_fifo_sell_orders() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 5, 1));
    book.add_order(make_limit(2, Side::SELL, 100, 5, 2));
    book.add_order(make_limit(3, Side::BUY, 100, 7, 3));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[0].sell_order_id, uint64_t{1});
    REQUIRE_EQ(book.Trade_Log[0].quantity, uint64_t{5});
    REQUIRE_EQ(book.Trade_Log[1].sell_order_id, uint64_t{2});
    REQUIRE_EQ(book.Trade_Log[1].quantity, uint64_t{2});

    const Order ask = book.best_ask();
    REQUIRE_EQ(ask.order_id, uint64_t{2});
    REQUIRE_EQ(ask.remaining_quantity, uint64_t{3});
}

void test_fifo_buy_orders() {
    OrderBook book;
    book.add_order(make_limit(10, Side::BUY, 100, 4, 1));
    book.add_order(make_limit(11, Side::BUY, 100, 6, 2));
    book.add_order(make_limit(12, Side::SELL, 100, 7, 3));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[0].buy_order_id, uint64_t{10});
    REQUIRE_EQ(book.Trade_Log[0].quantity, uint64_t{4});
    REQUIRE_EQ(book.Trade_Log[1].buy_order_id, uint64_t{11});
    REQUIRE_EQ(book.Trade_Log[1].quantity, uint64_t{3});

    const Order bid = book.best_bid();
    REQUIRE_EQ(bid.order_id, uint64_t{11});
    REQUIRE_EQ(bid.remaining_quantity, uint64_t{3});
}

void test_price_priority_for_buy_order() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 102, 1));
    book.add_order(make_limit(2, Side::SELL, 100, 1));
    book.add_order(make_limit(3, Side::SELL, 101, 1));
    book.add_order(make_limit(4, Side::BUY, 102, 1));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{1});
    REQUIRE_EQ(book.Trade_Log[0].sell_order_id, uint64_t{2});
    REQUIRE_EQ(book.Trade_Log[0].price_ticks, uint64_t{100});
    REQUIRE_EQ(book.best_ask().price_ticks, uint64_t{101});
}

void test_price_priority_for_sell_order() {
    OrderBook book;
    book.add_order(make_limit(1, Side::BUY, 98, 1));
    book.add_order(make_limit(2, Side::BUY, 100, 1));
    book.add_order(make_limit(3, Side::BUY, 99, 1));
    book.add_order(make_limit(4, Side::SELL, 98, 1));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{1});
    REQUIRE_EQ(book.Trade_Log[0].buy_order_id, uint64_t{2});
    REQUIRE_EQ(book.Trade_Log[0].price_ticks, uint64_t{100});
    REQUIRE_EQ(book.best_bid().price_ticks, uint64_t{99});
}

void test_trade_correctness() {
    OrderBook book;
    book.add_order(make_limit(41, Side::SELL, 995, 8, 1));
    book.add_order(make_limit(42, Side::BUY, 1000, 8, 2));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{1});
    const Trade& trade = book.Trade_Log.front();
    REQUIRE_EQ(trade.trade_id, uint64_t{0});
    REQUIRE_EQ(trade.buy_order_id, uint64_t{42});
    REQUIRE_EQ(trade.sell_order_id, uint64_t{41});
    REQUIRE_EQ(trade.price_ticks, uint64_t{995});
    REQUIRE_EQ(trade.quantity, uint64_t{8});
    REQUIRE_EQ(trade.timestamp, uint64_t{0});
}

void test_partial_and_complete_fills() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 10));
    book.add_order(make_limit(2, Side::BUY, 100, 4));

    Order ask = book.best_ask();
    REQUIRE_EQ(ask.order_id, uint64_t{1});
    REQUIRE_EQ(ask.remaining_quantity, uint64_t{6});
    REQUIRE_EQ(ask.status, Status::PARTIAL);

    book.add_order(make_limit(3, Side::BUY, 100, 6));
    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[1].quantity, uint64_t{6});
    REQUIRE_THROWS_AS(book.best_ask(), std::invalid_argument);
}

void test_one_order_generates_multiple_trades() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 3));
    book.add_order(make_limit(2, Side::SELL, 101, 4));
    book.add_order(make_limit(3, Side::BUY, 101, 6));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[0].price_ticks, uint64_t{100});
    REQUIRE_EQ(book.Trade_Log[0].quantity, uint64_t{3});
    REQUIRE_EQ(book.Trade_Log[1].price_ticks, uint64_t{101});
    REQUIRE_EQ(book.Trade_Log[1].quantity, uint64_t{3});
    REQUIRE_EQ(book.best_ask().order_id, uint64_t{2});
    REQUIRE_EQ(book.best_ask().remaining_quantity, uint64_t{1});
}

void test_best_bid_and_best_ask() {
    OrderBook book;
    book.add_order(make_limit(1, Side::BUY, 99, 2));
    book.add_order(make_limit(2, Side::BUY, 101, 2));
    book.add_order(make_limit(3, Side::BUY, 100, 2));
    book.add_order(make_limit(4, Side::SELL, 105, 2));
    book.add_order(make_limit(5, Side::SELL, 103, 2));
    book.add_order(make_limit(6, Side::SELL, 104, 2));

    REQUIRE_EQ(book.best_bid().order_id, uint64_t{2});
    REQUIRE_EQ(book.best_bid().price_ticks, uint64_t{101});
    REQUIRE_EQ(book.best_ask().order_id, uint64_t{5});
    REQUIRE_EQ(book.best_ask().price_ticks, uint64_t{103});
}

void test_spread_and_mid_price() {
    OrderBook book;
    book.add_order(make_limit(1, Side::BUY, 100, 1));
    book.add_order(make_limit(2, Side::SELL, 106, 1));

    REQUIRE_EQ(book.spread(), uint64_t{6});
    REQUIRE_EQ(book.mid_price(), uint64_t{103});
}

void test_market_order_sweeps_book_and_never_rests() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 2));
    book.add_order(make_limit(2, Side::SELL, 101, 3));
    book.add_order(make_market(3, Side::BUY, 4));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[0].quantity, uint64_t{2});
    REQUIRE_EQ(book.Trade_Log[0].price_ticks, uint64_t{100});
    REQUIRE_EQ(book.Trade_Log[1].quantity, uint64_t{2});
    REQUIRE_EQ(book.Trade_Log[1].price_ticks, uint64_t{101});
    REQUIRE_EQ(book.best_ask().remaining_quantity, uint64_t{1});
    REQUIRE_THROWS_AS(book.best_bid(), std::invalid_argument);

    OrderBook empty_book;
    empty_book.add_order(make_market(10, Side::BUY, 50));
    REQUIRE_TRUE(empty_book.Trade_Log.empty());
    REQUIRE_THROWS_AS(empty_book.best_bid(), std::invalid_argument);
}

void test_cancellation() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 5));

    REQUIRE_TRUE(book.cancel_order(1));
    REQUIRE_FALSE(book.cancel_order(1));
    REQUIRE_FALSE(book.cancel_order(999));

    book.add_order(make_market(2, Side::BUY, 5));
    REQUIRE_TRUE(book.Trade_Log.empty());
    REQUIRE_THROWS_AS(book.best_ask(), std::invalid_argument);
}

void test_duplicate_active_order_id() {
    OrderBook book;
    book.add_order(make_limit(77, Side::BUY, 90, 1));
    REQUIRE_THROWS_AS(
        book.add_order(make_limit(77, Side::SELL, 110, 1)),
        std::invalid_argument
    );
}

void test_empty_book_edge_cases() {
    OrderBook book;
    REQUIRE_THROWS_AS(book.best_bid(), std::invalid_argument);
    REQUIRE_THROWS_AS(book.best_ask(), std::invalid_argument);
    REQUIRE_THROWS_AS(book.spread(), std::invalid_argument);
    REQUIRE_THROWS_AS(book.mid_price(), std::invalid_argument);
    REQUIRE_FALSE(book.cancel_order(12345));
    REQUIRE_TRUE(book.Trade_Log.empty());
}

void test_multiple_price_levels_and_limit_protection() {
    OrderBook book;
    book.add_order(make_limit(1, Side::SELL, 100, 2));
    book.add_order(make_limit(2, Side::SELL, 101, 2));
    book.add_order(make_limit(3, Side::SELL, 102, 2));

    book.add_order(make_limit(4, Side::BUY, 101, 5));

    REQUIRE_EQ(book.Trade_Log.size(), std::size_t{2});
    REQUIRE_EQ(book.Trade_Log[0].sell_order_id, uint64_t{1});
    REQUIRE_EQ(book.Trade_Log[1].sell_order_id, uint64_t{2});
    REQUIRE_EQ(book.best_ask().order_id, uint64_t{3});
    REQUIRE_EQ(book.best_ask().price_ticks, uint64_t{102});

    const Order bid = book.best_bid();
    REQUIRE_EQ(bid.order_id, uint64_t{4});
    REQUIRE_EQ(bid.price_ticks, uint64_t{101});
    REQUIRE_EQ(bid.remaining_quantity, uint64_t{1});
}

struct TestCase {
    std::string name;
    std::function<void()> function;
};

} // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"Order initializes remaining quantity", test_order_quantity_initialization},
        {"FIFO priority for sell orders", test_fifo_sell_orders},
        {"FIFO priority for buy orders", test_fifo_buy_orders},
        {"Price priority for incoming buy", test_price_priority_for_buy_order},
        {"Price priority for incoming sell", test_price_priority_for_sell_order},
        {"Trade field correctness", test_trade_correctness},
        {"Partial and complete fills", test_partial_and_complete_fills},
        {"Multiple trades from one order", test_one_order_generates_multiple_trades},
        {"Best bid and best ask", test_best_bid_and_best_ask},
        {"Spread and mid-price", test_spread_and_mid_price},
        {"Market orders", test_market_order_sweeps_book_and_never_rests},
        {"Cancellation", test_cancellation},
        {"Duplicate IDs", test_duplicate_active_order_id},
        {"Empty-book edge cases", test_empty_book_edge_cases},
        {"Multiple price levels and limit protection", test_multiple_price_levels_and_limit_protection}
    };

    std::size_t passed = 0;

    std::cout << "Running " << tests.size() << " order-book tests\n\n";

    for (const TestCase& test : tests) {
        try {
            test.function();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            std::cout << "[FAIL] " << test.name << "\n"
                      << "       " << error.what() << '\n';
        } catch (...) {
            std::cout << "[FAIL] " << test.name << "\n"
                      << "       Unknown non-standard exception\n";
        }
    }

    const std::size_t failed = tests.size() - passed;
    std::cout << "\n========================================\n"
              << "Passed: " << passed << '\n'
              << "Failed: " << failed << '\n'
              << "Total : " << tests.size() << '\n'
              << "========================================\n";

    return failed == 0 ? 0 : 1;
}