#include "library/math/modint.hpp"
#include "library/math/convolution.hpp"
#include <iostream>
int main(){
  using M=soryuusi::modint998244353;
  constexpr int n=(1<<22)+17;
  auto c=soryuusi::convolution(std::vector<M>(n,1),std::vector<M>(n,1));
  if(c.size()!=2*n-1)return 1;
  for(int i=0;i<2*n-1;i++) if(c[i].val()!=std::min(i+1,2*n-1-i)) return 2;
  std::cout<<c.size()<<" OK\n";
}
