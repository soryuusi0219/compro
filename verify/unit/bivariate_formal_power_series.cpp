#include <cassert>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "library/math/bivariate_formal_power_series.hpp"
#include "library/math/formal_power_series.hpp"
#include "library/math/modint.hpp"

using namespace soryuusi;

template<class T>
using Series = BivariateFormalPowerSeries<T>;

template<class T>
void same(const Series<T>& a, const Series<T>& b) {
  assert(a.height() == b.height() && a.width() == b.width());
  for(int i = 0; i < a.height(); ++i) for(int j = 0; j < a.width(); ++j) assert(a(i,j) == b(i,j));
}

template<class T>
Series<T> naive_product(const Series<T>& f, const Series<T>& g, int H, int W) {
  Series<T> ans(H,W);
  for(int i = 0; i < H; ++i) for(int j = 0; j < W; ++j)
    for(int a = 0; a <= i; ++a) for(int b = 0; b <= j; ++b) ans(i,j) += f.coeff(a,b)*g.coeff(i-a,j-b);
  return ans;
}

template<class T>
void reciprocal(const Series<T>& f, int H, int W) {
  Series<T> expected(H,W);
  T unit = f(0,0).inv();
  expected(0,0) = unit;
  for(int i = 0; i < H; ++i) for(int j = 0; j < W; ++j) if(i || j) {
    T sum = 0;
    for(int a = 0; a <= i; ++a) for(int b = 0; b <= j; ++b) if(a || b) sum += f.coeff(a,b)*expected(i-a,j-b);
    expected(i,j) = -unit*sum;
  }
  same(f.inv(H,W),expected);
}

template<class T>
void series_cases(std::mt19937& rng) {
  for(int s = 0; s < 35; ++s) {
    const int h = 1+rng()%5, w = 1+rng()%5, H = 1+rng()%6, W = 1+rng()%6;
    Series<T> f(h,w), e;
    for(auto& x : f.coefficients()) x = int(rng()%31)-15;
    f(0,0) = 1;
    reciprocal(f,H,W);
    e = f-T(1);
    Series<T> power(T(1)), lg(H,W), ex = power.pre(H,W);
    T fact = 1;
    for(int k = 1; k <= H+W-2; ++k) {
      power = naive_product(power,e,H,W);
      fact *= T(k);
      ex += power/fact;
      lg += power*T(k).inv()*T(k%2 ? 1 : -1);
    }
    same(f.log(H,W),lg);
    same(e.exp(H,W),ex);
    same(ex.log(),e.pre(H,W));
    same(naive_product(f.sqrt(H,W),f.sqrt(H,W),H,W),f.pre(H,W));
    f(0,0) = T(s%3);
    Series<T> expected(T(1));
    const int k = s%9;
    for(int i = 0; i < k; ++i) expected = naive_product(expected,f,H,W);
    same(f.pow(k,H,W),expected.pre(H,W));
  }
}

template<class T>
void axis(bool transposed) {
  using FPS = FormalPowerSeries<T>;
  FPS f(97);
  for(int i = 0; i < 97; ++i) f[i] = i*i+1;
  const int h = transposed ? 1 : 97, w = transposed ? 97 : 1;
  Series<T> b(h,w,f);
  auto check = [&](const Series<T>& g, const FPS& expected) {same(g,Series<T>(h,w,expected));};
  check(b.inv(),f.inv());
  check(b.log(),f.log());
  check(b.sqrt(),f.sqrt());
  check(b.pow(87),f.pow(87));
  check((b-T(1)).exp(),(f-T(1)).exp());
}

int main() {
  using T = modint998244353;
  using S = Series<T>;
  S a(2,3,{1,2,3,4,5,6}), b(2,2,{7,8,9,10});
  assert(a(1,2) == 6 && a.coeff(-1,1) == 0 && a.coeff(2,0) == 0 && a.row(0)[2] == 3);
  assert(a.eval(2,3) == 1+2*3+3*9+2*(4+5*3+6*9));
  same(a+b,S(2,3,{8,10,3,13,15,6}));
  same(a-b,S(2,3,{-6,-6,3,-5,-5,6}));
  same(a*b,naive_product(a,b,3,4));
  S copy = a;
  copy *= copy;
  same(copy,naive_product(a,a,3,5));
  copy = a;
  copy /= copy;
  same(copy,S(T(1)).pre(2,3));
  same(a.shift_x(1),S(3,3,{0,0,0,1,2,3,4,5,6}));
  same(a.shift_y(-1),S(2,2,{2,3,5,6}));
  same(a.shift_x(std::numeric_limits<int>::min()),S(0,3));
  same(a.diff_x(),S(1,3,{4,5,6}));
  same(a.diff_y(),S(2,2,{2,6,5,12}));
  same(a.integral_x().diff_x(),a);
  same(a.integral_y().diff_y(),a);
  same(a.pre(4,5).shrink(),a);
  same(S(2,3).shrink(),S());
  same(S(3,0).inv(),S(3,0));
  same(S(0,7).log(),S(0,7));
  same(S(0,7).sqrt(),S(0,7));
  same(S().exp(3,4),S(T(1)).pre(3,4));
  same(S(0,5).pow(0),S(0,5));
  same(S(1,4,{0,0,0,7}).pow(std::numeric_limits<long long>::max()),S(1,4));
  const S xy(2,2,{0,1,1,0});
  same(xy.pow(3,4,4),naive_product(xy,naive_product(xy,xy,4,4),4,4));
  bool ragged = false;
  try { S(std::vector<std::vector<T>>{{1,2},{3}}); }
  catch(const std::invalid_argument&) {ragged = true;}
  assert(ragged);

  std::mt19937 rng(92731);
  series_cases<T>(rng);
  series_cases<modint1000000007>(rng);
  dynamic_modint<5>::set_mod(1000000007);
  series_cases<dynamic_modint<5>>(rng);
  using Dynamic = dynamic_modint<5>;
  const Series<Dynamic> xy_dynamic(2,2,{0,0,0,1});
  for(int n : {32,33,65}) {
    Series<Dynamic> expected(n,n+1);
    expected(0,0) = 1;
    for(int i = 1; i < n; ++i) expected(i,i) = expected(i-1,i-1)/Dynamic(i);
    same(xy_dynamic.exp(n,n+1),expected);
  }
  using Small = static_modint<2>;
  same(Series<Small>(2,2,{0,1,1,0}).pow(2,3,3),Series<Small>(3,3,{0,0,1,0,0,0,1,0,0}));
  using SmallPrime = static_modint<5>;
  const Series<SmallPrime> e(5,5,{0,4,1,2,3,2,0,2,2,1,0,4,0,0,4,4,4,1,0,2,1,1,4,1,3});
  same(e.exp().log(),e);
  using Composite = static_modint<35>;
  reciprocal(Series<Composite>(2,2,{2,3,4,5}),12,9);
  same(Series<Composite>(2,2,{0,2,3,5}).exp(4,4).log(),Series<Composite>(2,2,{0,2,3,5}).pre(4,4));
  axis<T>(false);
  axis<T>(true);
  axis<modint1000000007>(true);

  for(int w : {170,250}) {
    S thin(4,w), tall(w,4);
    for(int i = 0; i < 4; ++i) for(int j = 0; j < w; ++j) thin(i,j) = tall(j,i) = rng();
    thin(0,0) = tall(0,0) = 1;
    reciprocal(thin,4,w);
    reciprocal(tall,w,4);
    reciprocal(thin.pre(1,w),4,w);
  }
  same(xy.pow(std::numeric_limits<long long>::max(),10,10),S(10,10));
  const Series<Small> short_power(2,2,{1,1,1,0});
  same(short_power.pow(3,12,12),naive_product(short_power,naive_product(short_power,short_power,12,12),12,12));

  S large(47,36);
  for(auto& x : large.coefficients()) x = rng();
  large(0,0) = 2;
  same(large.mul_trunc(large.inv(),47,36),S(T(1)).pre(47,36));
  large(0,0) = 1;
  auto root = large.sqrt();
  same(root.mul_trunc(root,47,36),large);
  large(0,0) = 0;
  same(large.exp().log(),large);
}
