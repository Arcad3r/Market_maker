#include "Order.hpp"
#include "Trade.hpp"

int main(){
    Order test = Order(0,0,"NSE",Side :: BUY, OrderType :: LIMIT, 100, 20, 0);
    test.print();
    Trade test2 = Trade(0,0,1,100,20,17);
    test2.print();
}
