#include <cassert>
#include <limits>
#include <random>
#include <stdexcept>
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
  Series<T> out(H,W);
  for(int i = 0; i < H; ++i) for(int j = 0; j < W; ++j)
    for(int a = 0; a <= i; ++a) for(int b = 0; b <= j; ++b) out(i,j) += f.coeff(a,b)*g.coeff(i-a,j-b);
  return out;
}

template<class T>
Series<T> substitute(const Series<T>& f, const Series<T>& x, const Series<T>& y, int H, int W) {
  Series<T> out(H,W);
  for(int i = f.height(); i-- > 0;) {
    Series<T> line(H,W);
    for(int j = f.width(); j-- > 0;) {
      line = naive_product(line,y,H,W);
      line(0,0) += f(i,j);
    }
    out = naive_product(out,x,H,W)+line;
  }
  return out;
}

template<class T>
Series<T> random_series(int h, int w, std::mt19937& rng) {
  Series<T> f(h,w);
  for(auto& v : f.coefficients()) v = rng()%101;
  return f;
}

template<class T>
void substitution_cases(std::mt19937& rng) {
  using FPS = FormalPowerSeries<T>;
  const Series<T> x(2,1,{0,1}), y(1,2,{0,1});
  const FPS empty;
  for(int rep = 0; rep < 22; ++rep) {
    const int H = 1+rng()%5, W = 1+rng()%5;
    auto f = random_series<T>(1+rng()%8,1+rng()%8,rng);
    auto g = random_series<T>(1+rng()%4,1+rng()%4,rng);
    if(rep%2 == 0) g(0,0) = 0;
    same(f.composition_x(g,H,W),substitute(f,g,y,H,W));
    same(f.composition_y(g,H,W),substitute(f,x,g,H,W));
    const FPS line{1,2,4,7,3,6}, inner{g(0,0),1,2};
    same(Series<T>::composition(line,g,H,W),substitute(Series<T>(line.size(),1,line),g,y,H,W));
    same(f.composition_x(inner,H,W),substitute(f,Series<T>(inner.size(),1,inner),y,H,W));
    same(f.composition_y(inner,H,W),substitute(f,x,Series<T>(1,inner.size(),inner),H,W));
    same(f.composition_y(empty,H,W),f.pre(H,1).pre(H,W));
    same(f.composition_x(empty,H,W),f.pre(1,W).pre(H,W));
  }
  same(x.pow(3,4,1).composition_x(y,1,4),y.pow(3,1,4));
  same(Series<T>::composition(FPS{1,0,0,1},y,1,4),y.pow(3,1,4)+T(1));
  same(x.composition_y(FPS{0,1},0,4),Series<T>(0,4));

  for(int rep = 0; rep < 22; ++rep) {
    const int H = 1+rng()%5, W = 1+rng()%5;
    auto f = random_series<T>(2+rng()%5,2+rng()%5,rng);
    f(0,0) = 0;
    f(1,0) = 1;
    f(0,1) = 1;
    const auto gx = f.compositional_inverse_x(H,W), gy = f.compositional_inverse_y(H,W);
    const auto gx_guard = f.compositional_inverse_x(H+W-1,W), gy_guard = f.compositional_inverse_y(H,H+W-1);
    same(gx,gx_guard.pre(H,W));
    same(gy,gy_guard.pre(H,W));
    same(substitute(f,gx,y,H,W),x.pre(H,W));
    same(substitute(gx_guard,f,y,H,W),x.pre(H,W));
    same(substitute(f,x,gy,H,W),y.pre(H,W));
    same(substitute(gy_guard,x,f,H,W),y.pre(H,W));
  }
  same((x+y).compositional_inverse_x(4,4),(x-y).pre(4,4));
  same((x+y).compositional_inverse_y(4,4),(y-x).pre(4,4));
  same(Series<T>().compositional_inverse_y(0,3),Series<T>(0,3));
  bool rejected = false;
  try { (x+T(1)).compositional_inverse_x(); }
  catch(const std::invalid_argument&) { rejected = true; }
  assert(rejected);
}

template<class T>
void rational_cases(std::mt19937& rng) {
  const Series<T> x(2,1,{0,1}), y(1,2,{0,1}), one(T(1));
  for(int rep = 0; rep < 20; ++rep) {
    auto p = random_series<T>(1+rng()%7,1+rng()%7,rng);
    auto q = random_series<T>(1+rng()%6,1+rng()%6,rng);
    const int H = 1+rng()%10, W = 1+rng()%10;
    q(0,0) = -T(1);
    Series<T> expected(H,W);
    for(int i = 0; i < H; ++i) for(int j = 0; j < W; ++j) {
      T value = p.coeff(i,j);
      for(int a = 0; a <= i; ++a) for(int b = 0; b <= j; ++b) if(a || b) value -= q.coeff(a,b)*expected(i-a,j-b);
      expected(i,j) = -value;
      assert(Series<T>::Bostan_Mori(p,q,i,j) == expected(i,j));
    }
  }
  const long long n = std::numeric_limits<long long>::max();
  const auto q = one-x-y;
  assert(Series<T>::Bostan_Mori(one,q,n,1) == T(n)+T(1));
  assert(Series<T>::Bostan_Mori(one,q,1,n) == T(n)+T(1));
  assert(Series<T>::Bostan_Mori(one,q,n,0) == T(1));
  assert(Series<T>::Bostan_Mori(one,one-x,n,n) == T(0));
  assert(Series<T>::Bostan_Mori(y*y,one-x,n,2) == T(1));
}

template<class T>
void grid_and_polynomial_cases(std::mt19937& rng) {
  auto f = random_series<T>(4,5,rng);
  const std::vector<T> xs{1,7,2,5}, ys{2,3,6,1,8};
  const auto grid = f.mult_eval(xs,ys);
  same(Series<T>::interpolation(xs,ys,grid),f);
  same(Series<T>::interpolation({},ys,{}),Series<T>(0,5));
  assert(f.mult_eval(xs,{}).empty());
  for(int i = 0; i < 4; ++i) for(int j = 0; j < 5; ++j) assert(grid[5*i+j] == f.eval(xs[i],ys[j]));
  const auto shifted = f.Taylor_shift_x(8).Taylor_shift_y(-3);
  const auto sum_x = f.prefix_sum_x();
  const auto sum_y = f.prefix_sum_y();
  assert(sum_x.height() == 5 && sum_x.width() == 5);
  assert(sum_y.height() == 4 && sum_y.width() == 6);
  for(int i = 0; i <= 8; ++i) for(int j = 0; j <= 8; ++j) {
    T sx = 0, sy = 0;
    for(int k = 0; k < i; ++k) sx += f.eval(k,j);
    for(int k = 0; k < j; ++k) sy += f.eval(i,k);
    assert(shifted.eval(i,j) == f.eval(i+8,j-3));
    assert(sum_x.eval(i,j) == sx && sum_y.eval(i,j) == sy);
  }
  const std::vector<typename Series<T>::SparseTerm> terms{{1,0,5},{0,3,-2},{1,0,7},{100,9,12},{0,0,0}};
  const Series<T> dense(2,4,{0,0,0,-2,12,0,0,0});
  same(f.mul_sparse(terms,3,8),naive_product(f,dense,3,8));
  same(f.mul_sparse(terms),naive_product(f,dense,4,5));
  same(f.mul_sparse({},0,4),Series<T>(0,4));

  T c = 2;
  while(c.pow((T::mod()-1)/2) == T(1)) ++c;
  assert(!Series<T>(c).sqrt_general(2,3));
  f(0,0) = 7;
  const auto squared = naive_product(f,f,5,6);
  const auto root = squared.sqrt_general();
  assert(root && ((*root)(0,0) == T(7) || (*root)(0,0) == -T(7)));
  same(naive_product(*root,*root,5,6),squared);
  same(*Series<T>().sqrt_general(0,2),Series<T>(0,2));
}

void large_and_invalid_cases(std::mt19937& rng) {
  using T = modint998244353;
  auto f = random_series<T>(128,3,rng);
  std::vector<T> xs(137), ys{0,4,6};
  for(int i = 0; i < 137; ++i) xs[i] = i+1;
  same(Series<T>::interpolation(xs,ys,f.mult_eval(xs,ys)),f.pre(137,3));

  f = random_series<T>(9,7,rng);
  f(0,0) = 0;
  f(1,0) = 1;
  const auto inverse = f.compositional_inverse_x(23,17);
  same(f.composition_x(inverse,23,17),Series<T>(2,1,{0,1}).pre(23,17));

  using C = static_modint<35>;
  bool rejected = false;
  try { Series<C>(1,2,{0,5}).compositional_inverse_y(); }
  catch(const std::invalid_argument&) { rejected = true; }
  assert(rejected);
  rejected = false;
  try { Series<C>::Bostan_Mori(Series<C>(C(1)),Series<C>(C(5)),2,3); }
  catch(const std::invalid_argument&) { rejected = true; }
  assert(rejected);
  rejected = false;
  try { Series<T>(T(3)).mul_sparse({{-1,0,1}}); }
  catch(const std::invalid_argument&) { rejected = true; }
  assert(rejected);
}

template<class T>
void fast_composition_cases(std::mt19937& rng) {
  using FPS = FormalPowerSeries<T>;
  const auto horner = [](const Series<T>& f, const Series<T>& g, int H, int W) {
    Series<T> out(H,W);
    for(int i = f.height(); i-- > 0;) {
      out = out.mul_trunc(g,H,W);
      for(int j = 0; j < std::min(f.width(),W); ++j) out(0,j) += f(i,j);
    }
    return out;
  };
  for(int H : {17,31,32,33}) for(int W : {8,19}) {
    auto f = random_series<T>(H+22,W/2,rng);
    auto g = random_series<T>(H/2,W-1,rng);
    for(int mode = 0; mode < 3; ++mode) {
      g(0,0) = mode == 0 ? T(3) : T(0);
      if(mode == 2) for(auto& x : g.row(0)) x = 0;
      same(f.composition_x(g,H,W),horner(f,g,H,W));
      const auto line = f.pre(f.height(),1);
      same(Series<T>::composition(FPS(line.coefficients().begin(),line.coefficients().end()),g,H,W),horner(line,g,H,W));
    }
  }
  for(int width : {5,12}) for(bool zero : {false,true}) {
    const int H = 67;
    auto f = random_series<T>(35,width,rng);
    if(zero) for(auto& x : f.row(0)) x = 0;
    f(0,0) = 0;
    f(1,0) = 1;
    const auto inverse = f.compositional_inverse_x(H+width-1,width);
    const auto identity = Series<T>(2,1,{0,1}).pre(H,width);
    same(horner(f,inverse,H,width),identity);
    same(horner(inverse,f,H,width),identity);
  }
}

int main() {
  std::mt19937 rng(20261208);
  substitution_cases<modint998244353>(rng);
  substitution_cases<modint1000000007>(rng);
  substitution_cases<static_modint<2>>(rng);
  substitution_cases<static_modint<35>>(rng);
  rational_cases<modint998244353>(rng);
  rational_cases<modint1000000007>(rng);
  rational_cases<static_modint<2>>(rng);
  rational_cases<static_modint<35>>(rng);
  grid_and_polynomial_cases<modint998244353>(rng);
  grid_and_polynomial_cases<modint1000000007>(rng);
  dynamic_modint<10>::set_mod(101);
  grid_and_polynomial_cases<dynamic_modint<10>>(rng);
  large_and_invalid_cases(rng);
  fast_composition_cases<modint998244353>(rng);
  fast_composition_cases<modint1000000007>(rng);
  fast_composition_cases<static_modint<2>>(rng);
  fast_composition_cases<static_modint<35>>(rng);
}
