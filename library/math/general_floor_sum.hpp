// https://github.com/soryuusi0219/compro/blob/main/library/math/general_floor_sum.hpp
#pragma once
#include <cassert>
#include <type_traits>

namespace soryuusi {

using namespace std;


// culculate y^f(0)xy^(f(1)-f(0))x...x(y^f(n)-f(n-1)) where f(i) = floor((a*i+b)/m)
template<class S, auto op, auto e, auto pow>
S general_floor_sum(long long n, long long m, long long a, long long b, S x, S y){
  static_assert(is_invocable_r_v<S, decltype(op), S, S>, "op must be callable with (S, S) and return a value convertible to S");
  static_assert(is_invocable_r_v<S, decltype(e)>, "e must be callable with no arguments and return a value convertible to S");
  static_assert(is_invocable_r_v<S, decltype(pow), S, long long>, "pow must be callable with (S, long long) and return a value convertible to S");

  assert(n >= 0 && m > 0 && a >= 0 && b >= 0);
  const auto recurse = [&](auto&& self, long long n, long long m, long long a, __int128_t b, S x, S y) -> S {
    x = op(x,pow(y,a/m));
    a %= m;
    const S prefix = pow(y,static_cast<long long>(b/m));
    b %= m;
    const __int128_t top = static_cast<__int128_t>(a)*n+b;
    if(top < m) return op(prefix,pow(x,n));
    const S middle = self(self,static_cast<long long>(top/m-1),a,m,static_cast<__int128_t>(m)+a-b-1,y,x);
    return op(op(prefix,middle),op(y,pow(x,static_cast<long long>((top%m)/a))));
  };
  return recurse(recurse,n,m,a,b,x,y);
}

}  // namespace soryuusi
