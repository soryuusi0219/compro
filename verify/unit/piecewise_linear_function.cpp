#include <algorithm>
#include <cassert>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

#include "library/math/piecewise_linear_function.hpp"

int main() {
  using Function = soryuusi::PiecewiseLinearFunction<long long>;
  Function f(0,1);
  f.push_back(2,2,3);
  f.push_back(2,-1);
  assert((f.to_vect(true) == std::vector<long long>{1,3,8,7,6}));
  for(int x = 0; x <= 4; ++x) assert(f.eval(x) == f.to_vect(true)[x]);
  assert(f.get_min_with_linear(0,true) == 1);

  Function g(0,4);
  g.push_back(4,1);
  auto sum = f+g;
  auto difference = f-g;
  auto negative = -f;
  auto maximum = Function::pointwise_max(f,g);
  auto minimum = Function::pointwise_min(f,g);
  for(int x = 0; x <= 4; ++x) {
    assert(sum.eval(x) == f.eval(x)+g.eval(x));
    assert(difference.eval(x) == f.eval(x)-g.eval(x));
    assert(negative.eval(x) == -f.eval(x));
    assert(maximum.eval(x) == std::max(f.eval(x),g.eval(x)));
    assert(minimum.eval(x) == std::min(f.eval(x),g.eval(x)));
  }

  auto cropped = f;
  cropped.pop_front(1);
  cropped.pop_back(1);
  assert(cropped.get_left() == 1 && cropped.get_right() == 3);
  assert(cropped.eval(1) == f.eval(1) && cropped.eval(3) == f.eval(3));
  cropped.shift(2,5);
  assert(cropped.eval(3) == f.eval(1)+5);

  Function decreasing;
  decreasing.push_back(2,-1,2);
  assert(decreasing.get_min_with_linear(0) == -1);
  Function jump;
  jump.push_back(2,1,-2);
  assert((Function::max_plus_convolution(jump,jump).to_vect(true) == std::vector<long long>{0,1,2,1,0}));
  Function end(2,10001);
  assert((jump+end).eval(2) == 10001);
  assert(Function::pointwise_max(jump,end).eval(2) == 10001);

  std::mt19937 rng(4401);
  for(int trial = 0; trial < 500; ++trial){
    Function a(int(rng()%11)-5,int(rng()%50000)-25000), b(int(rng()%11)-5,int(rng()%50000)-25000);
    for(auto* f : {&a,&b}){
      int n = rng()%9;
      while(n--) f->push_back(1+rng()%7,int(rng()%11)-5,int(rng()%31)-15);
    }
    auto x = a.to_vect(true), y = b.to_vect(true);
    std::vector<long long> expected(x.size()+y.size()-1,std::numeric_limits<long long>::lowest());
    for(size_t i = 0; i < x.size(); ++i) for(size_t j = 0; j < y.size(); ++j)
      expected[i+j] = std::max(expected[i+j],x[i]+y[j]);
    auto actual = Function::max_plus_convolution(a,b);
    assert(actual.get_left() == a.get_left()+b.get_left() && actual.get_right() == a.get_right()+b.get_right());
    assert(actual.to_vect(true) == expected);
  }

  std::cout << "piecewise_linear_function: all tests passed\n";
}
