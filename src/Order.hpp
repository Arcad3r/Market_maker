#pragma once
#include <string>
#include <cstdint>

enum class Status {
            PENDING,
            PARTIAL,
            COMPLETED,
            CANCELLED
        };

std :: ostream& operator<< (std::ostream& os, Status status);

enum class Side {
            BUY,
            SELL
        };
std :: ostream& operator<< (std::ostream& os,Side side);

enum class OrderType {
            LIMIT,
            MARKET
        };
std :: ostream& operator<< (std :: ostream& os, OrderType orderType);

class Order{
    public :
        uint64_t order_id = 0;
        uint64_t trader_id = 0;
        std :: string symbol = 0;
        Side side;
        OrderType type;
        uint64_t price_ticks = 0;
        uint64_t quantity = 0;
        uint64_t remaining_quantity =0;
        uint64_t timestamp = 0;
        
        Status status = Status :: PENDING;

        Order(uint64_t order_id,
            uint64_t trader_id, 
            const std::string& symbol,
            Side side,
            OrderType type,
            uint64_t price_ticks,
            uint64_t quantity,
            uint64_t timestamp
        );

        void print();
};
