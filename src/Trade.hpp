#pragma once
#include <cstdint>
class Trade{
    public :
        uint64_t trade_id = 0;
        uint64_t buy_order_id = 0;
        uint64_t sell_order_id = 0;
        uint64_t price_ticks = 0;
        uint64_t quantity = 0;
        uint64_t timestamp = 0;

        Trade(uint64_t trade_id,
            uint64_t buy_order_id,
            uint64_t sell_order_id,
            uint64_t price_ticks,
            uint64_t quantity,
            uint64_t timestamp
        );

        void print();


};
