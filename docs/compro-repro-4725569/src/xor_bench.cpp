#include "library/math/convolution_bit_xor_general.hpp"
#include <random>
#include <ctime>
#include <iostream>
#include <algorithm>
#include <vector>
int main(){
 std::mt19937 gen(20261217);
 for(int n:{256,1024,4096,16384,65536}) {
    std::vector<unsigned>a(n),b(n);
    for(auto&x:a)x=gen();for(auto&x:b)x=gen();
    std::vector<double>times;
    std::uint64_t hash=0;
    for(int i=-1;i<7;i++){
        auto start=std::clock();
        auto c=soryuusi::convolution_bitxor_general(a,b);
        auto stop=std::clock();
        if(i>=0)times.push_back((stop-start)*1e3/CLOCKS_PER_SEC);
        if(i==-1&&n<=4096){
           std::vector<unsigned> ref(n);
           for(int k=0;k<n;k++)for(int j=0;j<n;j++)ref[k^j]+=a[k]*b[j];
           if(c!=ref)return 1;
        }
        for(unsigned x:c)hash=hash*1000000007+x;
    }
    sort(times.begin(),times.end());
    std::cout<<n<<" "<<times[3]<<" "<<hash<<std::endl;
 }
}
