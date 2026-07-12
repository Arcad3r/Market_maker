#include "OrderBook.hpp"
#include <stdexcept>
using namespace std;
void OrderBook :: add_trade_log (vector <Trade> Log){
    Trade_Log.insert(Trade_Log.end(),Log.begin(),Log.end());
}
void OrderBook :: match_price_level(Order& order, deque<Order> &q, vector<Trade>& op){
    while (order.remaining_quantity > 0 && !q.empty()){
            Order& temp = q.front();
            if (temp.status == Status :: CANCELLED) {
                order_id_map.erase(temp.order_id);
                q.pop_front();   
                continue;
            }
            uint64_t qty = min(order.remaining_quantity,temp.remaining_quantity);
            temp.remaining_quantity -= qty;
            order.remaining_quantity -= qty;
            if (order.side == Side :: BUY)
                op.push_back(Trade(next_Trade_ID++,order.order_id,temp.order_id,temp.price_ticks,qty,timestamp++));
            else 
                op.push_back(Trade(next_Trade_ID++,temp.order_id,order.order_id,temp.price_ticks,qty,timestamp++));

            if (temp.remaining_quantity == 0){
                order_id_map.erase(temp.order_id);
                q.pop_front(); 
            }
            else if (temp.remaining_quantity>0){
                temp.status = Status :: PARTIAL;
            }
        }
}

vector <Trade> OrderBook :: match_order(Order &order) {
    vector <Trade> op;
    if (order.side == Side :: BUY){
            while (order.remaining_quantity > 0){
                if (asks.empty()) break;
                auto it = asks.begin();
                uint64_t price = it->first;
                if (order.type == OrderType :: LIMIT){
                    if (price > order.price_ticks) 
                        break;
                }
                deque <Order>& sell_deque = it->second;
                match_price_level(order,sell_deque,op);
                if (sell_deque.empty()){
                    asks.erase(it);
                }
            }
    }
    else {
        while (order.remaining_quantity > 0){
            if (bids.empty()) 
                break;
        
            auto it = bids.begin();
            uint64_t price = it->first;
            if (order.type == OrderType :: LIMIT) {
            if (price < order.price_ticks) 
                break;
            }
            deque <Order>& buy_deque = it->second;
            match_price_level(order,buy_deque,op);
            if (buy_deque.empty()){
                bids.erase(it);
            }   
        }
        
    }
    if (order.remaining_quantity == order.quantity){
        order.status = Status :: PENDING;
    }
    else if (order.remaining_quantity > 0) {
        order.status = Status :: PARTIAL;
    }
    else {
        order.status = Status :: COMPLETED;
    }
    
    return op;
}


void OrderBook :: add_order(Order order){
    if (order_id_map.count(order.order_id)) 
        throw invalid_argument("Duplicate order ID");
    add_trade_log(match_order(order));
    if (order.remaining_quantity > 0 && order.type == OrderType :: LIMIT){
        if (order.side == Side :: BUY){
            bids[order.price_ticks].push_back(order);
            order_id_map[order.order_id] = &bids[order.price_ticks].back();
        }
        else {
            asks[order.price_ticks].push_back(order);
            order_id_map[order.order_id] = &asks[order.price_ticks].back();
        }
        
    }
}

bool OrderBook :: cancel_order(uint64_t order_id){
    auto it = order_id_map.find(order_id);

    if (it == order_id_map.end())
        return false;

    if (it->second->status == Status::CANCELLED)
        return false;

    it->second->status = Status::CANCELLED;
    return true;
}

Order OrderBook :: best_bid(){
    auto it = bids.begin();
    while (it != bids.end()){
        if (it->second.empty()){
            it = bids.erase(it);
            continue;
        }
        Order temp = it->second.front();
        if (temp.status == Status :: CANCELLED){
            order_id_map.erase(temp.order_id);
            it->second.pop_front();
        }
        else {
            return it->second.front();
        }
        

    }
    throw invalid_argument ("No bids in the system");
}

Order OrderBook :: best_ask(){
    auto it = asks.begin();
    while (it != asks.end()){
        if (it->second.empty()){
            it = asks.erase(it);
            continue;
        }
        Order temp = it->second.front();
        if (temp.status == Status :: CANCELLED){
            order_id_map.erase(temp.order_id);
            it->second.pop_front();
        }
        else {
            return it->second.front();
        }
        

    }
    throw invalid_argument ("No asks in the system");
}

uint64_t OrderBook :: mid_price(){
    return (best_ask().price_ticks + best_bid().price_ticks)/2;
}

uint64_t OrderBook :: spread(){
    return (best_ask().price_ticks - best_bid().price_ticks);
}
