#include "library/data_structure/segtree_beats_templates.hpp"
#include <limits>
#include <iostream>
int main(){
 using T=unsigned;using S=long long;
 std::vector<T> v(2,std::numeric_limits<T>::max());
 soryuusi::SegtreeBeatsChminChmaxAdd<T,S> a(v);
 soryuusi::SegtreeBeatsChminAdd<T,S> b(v);
 auto test=[](auto& t){
   t.chmin(0,2,0);
   t.add(0,2,1);
   std::cout<<t.all_prod().sum<<" "<<t.get(0).sum<<" "<<t.get(1).sum<<"\n";
 };
 test(a);test(b);
}
