// https://github.com/soryuusi0219/compro/blob/main/library/math/convolution_min_plus_convex_arbitrary_monotone_minima.hpp
#pragma once
#include <algorithm>
#include <functional>
#include <limits>
#include <vector>

namespace soryuusi {

using namespace std;

//c_k = min_{k=i+j}(a_i+b_j), a:convex, b:arbitrary
template<class T, class Compare = less<T>>
vector<T> min_plus_convolution_conv_arb_monotone_minima(const vector<T> a, const vector<T> b, const Compare &comp = Compare(), [[maybe_unused]] T INF = numeric_limits<T>::max()){
  int n = a.size(), m = b.size();
  if(!n || !m) return {};
  vector<T> c(n+m-1,a[0]+b[0]);
  auto solve = [&](auto&& self, int l, int r, int first, int last) -> void {
    if(l == r) return;
    int i = l+(r-l)/2;
    int j = max(first,i-n+1), right = min(last,i);
    int best = j;
    c[i] = a[i-j]+b[j];
    for(++j; j <= right; ++j){
      T value = a[i-j]+b[j];
      if(comp(value,c[i])) c[i] = value, best = j;
    }
    self(self,l,i,first,best);
    self(self,i+1,r,best,last);
  };
  solve(solve,0,n+m-1,0,m-1);
  return c;
}

}  // namespace soryuusi
