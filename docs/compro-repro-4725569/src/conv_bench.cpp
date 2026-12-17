#include "library/math/convolution.hpp"
#include "library/math/convolution_mod.hpp"
#include <algorithm>
#include <ctime>
#include <iostream>
#include <vector>
#include <random>
using namespace std;
int main(){
    mt19937 mt(20261217);
    for(int n : {256,512,1024,2048,4096}){
        vector<long long>a(n),b(n);
        for(auto& x:a)x=mt()%1000000007;
        for(auto& x:b)x=mt()%1000000007;
        vector<double> c,d;
        for(int iter=-1;iter<7;iter++){
            auto start=clock();
            auto p=soryuusi::convolution<1000000007>(a,b);
            auto mid=clock();
            auto q=soryuusi::convolution_mod<1000000007>(a,b);
            auto end=clock();
            if(p!=q)return 1;
            if(iter>=0)c.push_back(1000.*(mid-start)/CLOCKS_PER_SEC),d.push_back(1000.*(end-mid)/CLOCKS_PER_SEC);
        }
        sort(c.begin(),c.end());sort(d.begin(),d.end());
        cout<<n<<" "<<c[3]<<" "<<d[3]<<" "<<c[3]/d[3]<<endl;
    }
}
