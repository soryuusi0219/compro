#include "library/data_structure/treap.hpp"
#include "library/data_structure/splay_tree.hpp"
#include "library/data_structure/treap_sortable.hpp"
#include "library/data_structure/splay_sortable.hpp"
#include <iostream>
int op(int a,int b){return a+b;} int e(){return 0;}
template<class T>void test(){
 T a,b;
 auto x=a.new_sequence(); auto y=b.new_sequence();
 for(int i=0;i<8;i++){
   if constexpr(requires{x.insert_at(i,i);})x.insert_at(i,i);
   else x.insert_at(i,i,i);
 }
 for(int i=0;i<1000;i++){
   y.concat(std::move(x));
   x.concat(std::move(y));
 }
 std::cout<<x.size()<<" "<<y.size()<<" "<<x.allocated_nodes()<<" "<<y.allocated_nodes()<<"\n";
}
int main(){
 test<soryuusi::TreapSequence<int,op,e>>();test<soryuusi::SplayTree<int,op,e>>();
 test<soryuusi::TreapSortable<int,int,op,e>>();test<soryuusi::SplaySortable<int,int,op,e>>();
}
