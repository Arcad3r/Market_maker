#include "Order.hpp"
#include <iostream>
using namespace std;
Order :: Order(uint64_t order_id,
            uint64_t trader_id, 
            const std::string &symbol,
            Side side,
            OrderType type,
            uint64_t price_ticks,
            uint64_t quantity,
            uint64_t timestamp)
        : order_id(order_id),
        trader_id(trader_id),
        symbol(symbol),
        side(side),
        type(type),
        price_ticks(price_ticks),
        quantity(quantity),
        remaining_quantity(quantity),
        timestamp(timestamp)
        {};

ostream& operator<<(ostream& os,Status status){
    switch(status){
        case Status :: PENDING : 
            return os << "BUY";
        case Status :: PARTIAL :
            return os << "SELL";
        
        case Status :: COMPLETED :
            return os << "COMPLETED";
        case Status :: CANCELLED : 
            return os << "CANCELLED";
        }
        return os << "UNKNOWN";
    }

ostream& operator<<(ostream& os,Side side){
    switch(side){
        case Side :: BUY : 
            return os << "BUY";
        case Side :: SELL :
            return os << "SELL";
        }
        return os << "UNKNOWN";
    }

ostream& operator<<(ostream& os,OrderType type){
    switch(type){
        case OrderType :: MARKET : 
            return os << "MARKET";
        case OrderType :: LIMIT :
            return os << "LIMIT";
        }
        return os << "UNKNOWN";
    }




void Order :: print(){
     cout << "order_id :"<<order_id << endl;
     cout << "trader_id :" << trader_id << endl;
     cout << "symbol :" << symbol << endl;
     cout << "side :" << side << endl;
     cout << "Order Type :"<< type << endl;
     cout << "Price_ticks :"<< price_ticks << endl;
     cout << "Quantity :" << quantity << endl;
     cout << "Timestamp :"<< timestamp << endl;
}
