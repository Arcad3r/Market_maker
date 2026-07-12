#pragma once
#include "Order.hpp"
#include "Trade.hpp"
#include <map>
#include <deque>
#include <cstdint>
#include <vector>
#include <functional>


class OrderBook{
    private : 
        
        uint64_t next_Trade_ID = 0;
        uint64_t timestamp = 0;
        std :: map<uint64_t,std :: deque<Order>,std :: greater<uint64_t>> bids;
        std :: map<uint64_t,std :: deque<Order>>asks;
        std :: map<uint64_t,Order*> order_id_map;
        std :: vector<Trade> match_order(Order& order);
        void match_price_level(Order& order, std :: deque<Order>& q, std :: vector<Trade> &op);

    public :
        std :: vector <Trade> Trade_Log;
        void add_order(Order order);
        bool cancel_order(uint64_t order_id);
        Order best_bid();
        Order best_ask();
        uint64_t mid_price();
        uint64_t spread();
        void add_trade_log(std :: vector <Trade> Log);
};