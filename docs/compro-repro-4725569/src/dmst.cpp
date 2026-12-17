#include "library/graph/directed_mst.hpp"
#include <limits>
#include <iostream>
int main(){
    soryuusi::DirectedMST<long long> g(2);
    g.add_edge(0,1,std::numeric_limits<long long>::min());
    std::cout<<g.solve(0).first<<"\n";
}
