#include "library/math/bitmatrix.hpp"
#include <random>
#include <ctime>
#include <iostream>
#include <algorithm>
#include <vector>
int main(){
    using M=soryuusi::BitMatrix;
    std::mt19937 gen(20261217);
    for(int n:{1,2,31,63,64,65,127,128,129,256,512,1024}){
        M a(n,n);
        do{
            for(int i=0;i<n;i++)for(int j=0;j<n;j++)a.set(i,j,gen()&1);
        }while(!a.det());
        std::vector<double> times;
        std::uint64_t hash=0;
        for(int i=-1;i<7;i++){
            auto start=std::clock();
            auto lu=a.lu_decompose();
            auto stop=std::clock();
            if(i>=0)times.push_back((stop-start)*1e3/CLOCKS_PER_SEC);
            if(!lu.invertible)return 1;
            for(int j=0;j<n;j++){
                hash=hash*1000000007+lu.permutation[j];
                for(auto w :lu.matrix.row_blocks(j))hash=hash*1000000007+w;
            }
        }
        sort(times.begin(),times.end());
        std::cout<<n<<" "<<times[3]<<" "<<hash<<std::endl;
    }
}
