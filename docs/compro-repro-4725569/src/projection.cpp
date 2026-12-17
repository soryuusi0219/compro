#include "library/math/modint.hpp"
#include "library/math/formal_power_series.hpp"
#include <iostream>
#include <random>
using namespace soryuusi;
using T=modint998244353; using F=FormalPowerSeries<T>;
F compose(const F &a, const F &b, int n){
    F s(n);
    for(int j=int(a.size());--j>=0;){
        for(int k=n;--k>=0;){
            T t=0;
            for(int h=0;h<=k;++h)t+=s[k-h]*b[h];
            s[k]=t;
        }
        s[0]+=a[j];
    }
    return s;
}
int main(){
    std::mt19937 mt(20261217);
    int cases=0;
    for(int mode=0;mode<4;mode++)for(int n=4;n<=72;n++){
        int m=17;
        F f(n),g(n),h(n),d(n);
        for(F* a : {&f,&g,&h,&d})for(auto&b:*a)b=mt();
        f[0]=g[0]=0;f[1]=mode==0?1:mode==1?-1:mode==2?0:2;
        if(mode==0)f[3]=f[2]*f[2];
        auto ans=soryuusi::CompositionalPowerProjection(f,n,m,g,h,d);
        auto w=compose(h,g,n);
        for(int i=0;i<m;i++){
            T ref=0;for(int j=0;j<n;j++)ref+=d[j]*w[n-1-j];
            if(ans[i]!=ref){
                std::cout<<"bad "<<mode<<" "<<n<<" "<<i<<" "<<ans[i]<<" "<<ref<<std::endl; return 1;
            }
            g=compose(f,g,n);w=compose(h,g,n); cases++;
        }
    }
    std::cout<<cases<<" terms passed\n";
}
