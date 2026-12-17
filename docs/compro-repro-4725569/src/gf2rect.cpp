#include "library/data_structure/static_rectangle_add_rectangle_sum.hpp"
#include "library/utility/fastio.hpp"
#include "library/math/gf2.hpp"
#include "library/data_structure/lazy_segtree_template.hpp"
#include <iostream>
int main(){
 using T=soryuusi::GF2<8>;
 soryuusi::StaticRectangleAddRectangleSum<T> a;
 a.add_rectangle(0,2,0,1,T(1));a.add_query(0,2,0,1);
 std::cout<<a.solve()[0]<<"\n";
 soryuusi::LazySegtreeAddSum<T> b(2);
 b.add(0,2,T(1));std::cout<<b.all_prod().sum<<" "<<b.get(0).sum+b.get(1).sum<<"\n";
}
