#include "library/math/convolution_bit_xor_general.hpp"
#include <cstdio>
int main(){
    std::vector<int> a(16385,0), b(1,0);
    auto c=soryuusi::convolution_bitxor_general(a,b);
    std::printf("%zu %d\n",c.size(),c[0]);
}
