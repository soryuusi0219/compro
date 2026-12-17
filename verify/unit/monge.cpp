#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <utility>
#include <vector>

#include "library/math/convolution_min_plus_convex_arbitrary_monotone_minima.hpp"
#include "library/math/convolution_min_plus_convex_arbitrary_smawk.hpp"
#include "library/math/convolution_min_plus_convex_convex.hpp"
#include "library/math/convolution_min_plus_concave_arbitrary.hpp"
#include "library/utility/monotone_minima_dp.hpp"
#include "library/utility/smawk_dp.hpp"

int main() {
  for(int h : {0,1,2,3,7,16,31,69}) for(int w : {1,2,3,7,16,31,73}){
    auto value = [](int i,int j){return std::max(0,std::abs(i-j)-4);};
    auto negated = [&](int i,int j){return -value(i,j);};
    auto minima = soryuusi::monotoneminima<int>(h,w,value);
    auto linear = soryuusi::SMAWK<int>(h,w,value);
    auto maxima = soryuusi::SMAWK<int>(h,w,negated,std::greater<int>());
    assert(minima == linear);
    for(int i = 0; i < h; ++i){
      int best = 0;
      for(int j = 1; j < w; ++j) if(value(i,j) < value(i,best)) best = j;
      assert((minima[i] == std::pair{best,value(i,best)}));
      assert((maxima[i] == std::pair{best,-value(i,best)}));
    }
  }
  for(int n : {0,1,2,50,129}){
    auto cost = [](int i,int j){return (j-i)*(j-i)-3;};
    auto result_monotoneminima = soryuusi::monotoneminima_dp<int>(n,cost);
    auto result_smawk = soryuusi::SMAWK_dp<int>(n,cost);
    std::vector<int> expected(n+1);
    for(int r = 0; r <= n; ++r){
      expected[r] = cost(0,r);
      for(int l = 0; l < r; ++l) expected[r] = std::min(expected[r],expected[l]+cost(l,r));
    }
    assert(result_monotoneminima == expected);
    assert(result_smawk == expected);
  }
  constexpr int high = std::numeric_limits<int>::max(), low = std::numeric_limits<int>::lowest();
  assert((soryuusi::min_plus_convolution_conv_arb(std::vector{0},std::vector{high,0}) == std::vector{high,0}));
  assert((soryuusi::min_plus_convolution_conv_conv(std::vector{low,1},std::vector{0,1}) == std::vector{low,low+1,2}));
  assert(soryuusi::min_plus_convolution_conc_arb(std::vector<int>{},std::vector{1}).empty());
  std::mt19937 rng(248);
  for(int trial = 0; trial < 600; ++trial){
    std::vector<int> a(1+rng()%30), b(1+rng()%30);
    int slope = -10;
    for(size_t i = 1; i < a.size(); ++i) a[i] = a[i-1]+(slope += rng()%4);
    for(int& x : b) x = int(rng()%71)-35;
    std::vector<int> expected(a.size()+b.size()-1,high), concave(expected);
    for(size_t i = 0; i < a.size(); ++i) for(size_t j = 0; j < b.size(); ++j){
      expected[i+j] = std::min(expected[i+j],a[i]+b[j]);
      concave[i+j] = std::min(concave[i+j],-a[i]+b[j]);
    }
    assert(soryuusi::min_plus_convolution_conv_arb(a,b) == expected);
    assert(soryuusi::min_plus_convolution_conv_arb_monotone_minima(a,b) == expected);
    for(int& x : a) x = -x;
    assert(soryuusi::min_plus_convolution_conc_arb(a,b) == concave);
  }
  std::cout << "monge: all tests passed\n";
}
