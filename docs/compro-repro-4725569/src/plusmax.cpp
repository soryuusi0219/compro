#include "library/math/convolution_plus_max.hpp"
#include <iostream>
int main(){
    for(int n=1;n<=64;n++){
        std::vector<short> a(n,-1),b(n,-1);
        auto c=soryuusi::plus_max_convolution(a,b);
        for(int k=0;k<n*2-1;k++) if(c[k]!=-std::min(k+1,n*2-1-k)){
            std::cout<<n<<" "<<k<<" "<<c[k]<<" "<<-std::min(k+1,n*2-1-k)<<"\n";
            break;
        }
    }
}
