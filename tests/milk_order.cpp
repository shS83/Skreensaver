#include "../src/milk_order.h"
#include <cassert>
#include <set>
int main(){
 Milk::Order order;
 assert(order.start(0,-1)==-1 && order.next()==-1);
 for(int n:{1,2,500,9795,19+500,19+9795}){
 int x=order.start(n,n-1);
 assert(x==n-1);
 for(int round=0;round<10;round++){
 std::set<int> seen;
 for(int i=0;i<n;i++){
 assert(x>=0 && x<n && seen.insert(x).second);
 int y=order.next();assert(n==1||x!=y);x=y;
 }
 }
 }
}
