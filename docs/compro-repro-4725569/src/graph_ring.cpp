#include "library/graph/chromatic_polynomial.hpp"
#include "library/math/gf2.hpp"
#include <iostream>
int main(){
    std::vector<std::vector<int>> graph{{1,2},{0,2},{0,1}};
    for(auto x:soryuusi::chromatic_polynomial<soryuusi::GF2<8>>(graph))std::cout<<x<<" ";
    std::cout<<"\n";
}
