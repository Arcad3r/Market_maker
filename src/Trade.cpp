#include <iostream>
#include "Trade.hpp"

using namespace std;

Trade :: Trade(uint64_t trade_id,
            uint64_t buy_order_id,
            uint64_t sell_order_id,
            uint64_t price_ticks,
            uint64_t quantity,
            uint64_t timestamp
        ) : trade_id (trade_id),
            buy_order_id(buy_order_id),
            sell_order_id(sell_order_id),
            price_ticks(price_ticks),
            quantity(quantity),
            timestamp(timestamp){};
        
void Trade :: print(){
    cout << "trade_id :"<< trade_id << endl;
    cout << "buy_order_id :" << buy_order_id << endl;
    cout << "sell_order_id :" << sell_order_id << endl;
    cout << "price_ticks :" << price_ticks << endl;
    cout << "quantity :" << quantity << endl;
    cout << "timestamp :"<< timestamp << endl;
}