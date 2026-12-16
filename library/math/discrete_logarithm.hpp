// https://github.com/soryuusi0219/compro/blob/main/library/math/discrete_logarithm.hpp
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <type_traits>
#include <vector>

#include "../data_structure/hash_table.hpp"

namespace soryuusi {

using namespace std;

template<typename F, typename S, auto pow, auto inv, auto apply, auto hash>
long long DiscreteLogarithm(F f, S s, S t, long long MX){
  static_assert(is_invocable_r_v<F, decltype(pow), F, long long>, "pow must be callable with (F, long long) and return a value convertible to F");
  static_assert(is_invocable_r_v<uint64_t, decltype(hash), S>, "hash must be callable with (S) and return a value convertible to uint64_t");
  static_assert(is_invocable_r_v<F, decltype(inv), F>, "inv must be callable with (F) and return a value convertible to F");
  static_assert(is_invocable_r_v<S, decltype(apply), F, S>, "apply must be callable with (F, S) and return a value convertible to S");

  if(MX < 0) return -1;
  if(s == t) return 0;
  const long long b = sqrtl(MX)+1;
  HashTable<S,long long,hash> table(b);
  const F invf = inv(f);
  for(long long j = 0; j < b; ++j) {
    if(!table.contains(t)) table[t] = j;
    if(j+1 < b) t = apply(invf,t);
  }
  const F step = pow(f,b);
  for(long long lo = 0;; lo += b, s = apply(step,s)) {
    const long long j = table.get(s,-1);
    if(j >= 0 && j <= MX-lo) return lo+j;
    if(MX-lo < b) break;
  }
  return -1;
}

template<typename F, typename S, auto pow, auto apply, auto hash>
long long DiscreteLogarithm_Monoid(F f, S s, S t, long long MX){
  static_assert(is_invocable_r_v<F, decltype(pow), F, long long>, "pow must be callable with (F, long long) and return a value convertible to F");
  static_assert(is_invocable_r_v<uint64_t, decltype(hash), S>, "hash must be callable with (S) and return a value convertible to uint64_t");
  static_assert(is_invocable_r_v<S, decltype(apply), F, S>, "apply must be callable with (F, S) and return a value convertible to S");

  if(MX < 0) return -1;
  if(s == t) return 0;
  const long long b = sqrtl(MX)+1;
  HashTable<S,long long,hash> table(b);
  S target = t;
  for(long long j = 0; j < b; ++j) {
    table[target] = j;
    if(j+1 < b) target = apply(f,target);
  }
  const F step = pow(f,b);
  int hits = 0;
  for(long long lo = 0; lo < MX;) {
    const S end = apply(step,s);
    const long long length = min(b,MX-lo);
    if(table.contains(end)) {
      S current = s;
      for(long long j = 1; j <= length; ++j) if((current = apply(f,current)) == t) return lo+j;
      // Two matching endpoints either certify that t is unreachable or bound
      // its first appearance by the end of the second matching block.
      if(++hits == 2) break;
    }
    lo += length;
    s = end;
  }
  return -1;
}

}  // namespace soryuusi
