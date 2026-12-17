#include "library/data_structure/wavelet.hpp"
#include "library/data_structure/dynamic_wavelet.hpp"
#include "library/data_structure/wavelet_bit.hpp"
#include "library/data_structure/wavelet_sum.hpp"
#include "library/data_structure/wavelet_segtree.hpp"
#include <iostream>
int main(){
 using I=__int128_t;
 std::vector<I>a={0,1}; std::vector<int>b={1,2};
 auto test=[](auto v){std::cout<<v.rank(0,2,4)<<" "<<v.count_lt(0,2,4)<<" "<<v.count_lt(0,2,-1)<<"\n";};
 test(soryuusi::Wavelet<I,2>(a));
 test(soryuusi::DynamicWavelet<I,2>(a));
 test(soryuusi::Wavelet_BIT<I,int,2>(a,b));
 test(soryuusi::Wavelet_Sum<I,int,2>(a,b));
 test(soryuusi::Wavelet_Segtree<I,int,[](int x,int y){return x+y;},[](){return 0;},2>(a,b));
}
