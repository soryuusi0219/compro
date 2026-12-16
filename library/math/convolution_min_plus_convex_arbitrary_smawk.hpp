// https://github.com/soryuusi0219/compro/blob/main/library/math/convolution_min_plus_convex_arbitrary_smawk.hpp
#pragma once
#include <functional>
#include <tuple>
#include <utility>
#include <vector>

#include "../utility/smawk.hpp"

namespace soryuusi {

using namespace std;

template<class T, class Compare = less<T>>
vector<pair<int,T>> SMAWK(int h, int w, const function<T(long long,long long)>& f, const Compare &comp = Compare()){
  internal::SmawkBuffer<T> buffer;
  buffer.solve(h,w,f,comp);
  return std::move(buffer.result);
}

// c[k] = min(a[i]+b[j]) for i+j=k, a convex.
template<class T, class Compare = less<T>>
vector<T> min_plus_convolution_conv_arb(const vector<T> a, const vector<T> b, const Compare &comp = Compare()){
  int n = a.size(), m = b.size();
  if(!n || !m) return {};
  auto value = [&](int row, int col) -> tuple<int,int,T> {
    int i = row-col;
    // Valid columns form a sliding interval. Order invalid entries towards
    // that interval on each side so that the full matrix is totally monotone.
    if(i >= n) return {1,i-n,T{}};
    if(i < 0) return {2,-i,T{}};
    return {0,0,b[col]+a[i]};
  };
  auto compare = [&](const tuple<int,int,T>& x, const tuple<int,int,T>& y){
    auto& [xs,xd,xv] = x;
    auto& [ys,yd,yv] = y;
    if(xs != ys) return xs < ys;
    return xs ? xd < yd : comp(xv,yv);
  };
  auto minimum = SMAWK<tuple<int,int,T>>(n+m-1,m,value,compare);
  vector<T> result(n+m-1);
  for(int i = 0; i < n+m-1; ++i) result[i] = get<2>(minimum[i].second);
  return result;
}

}  // namespace soryuusi
