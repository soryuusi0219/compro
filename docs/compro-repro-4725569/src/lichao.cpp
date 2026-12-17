#include "library/data_structure/li_chao_tree_dynamic.hpp"
#include <iostream>
int main(){
 soryuusi::DynamicLiChaoTree<double,0.0,1.0,0.125,100.0> t;
 t.add_segment({0,7},0.01,0.99);
 std::cout<<t.get_min(0.1)<<" "<<t.get_min(0.125)<<" "<<t.get_min(0.9)<<"\n";
}
