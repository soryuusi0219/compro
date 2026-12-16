// https://github.com/soryuusi0219/compro/blob/main/library/math/prime_table.hpp
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

namespace soryuusi {

inline std::vector<int>& PrimeTable(int n) {
  constexpr int block_size = 32768;
  constexpr int base_limit = 46340;
  const int requested = (std::max(2,n)+1LL)/2;
  static int left = 1;
  static std::vector<int> primes = {2};
  if (left >= requested) return primes;
  static auto composites = []{
    std::array<bool,base_limit+1> sieve{};
    std::vector<std::pair<int,int>> result;
    for (int i = 3; i <= base_limit; i += 2) {
      if (sieve[i]) continue;
      result.emplace_back(i,i*i/2);
      for (int j = i*i; j <= base_limit; j += 2*i) sieve[j] = true;
    }
    return result;
  }();
  constexpr int limit = (std::numeric_limits<int>::max()+1LL)/2;
  const int right = std::min(limit,1+((requested-1+block_size-1)/block_size)*block_size);
  const double bound = 2.0*right;
  primes.reserve(static_cast<int>(bound/std::log(bound)*1.1));
  while (left < right) {
    int end = std::min(left+block_size,right);
    std::array<bool,block_size> block{};
    for (auto& [prime,index] : composites) {
      if (prime*prime/2 >= end) break;
      for (; index < end; index += prime) block[index-left] = true;
    }
    for (int i = left; i < end; ++i) if (!block[i-left]) primes.emplace_back(i*2+1);
    left = end;
  }
  return primes;
}

}  // namespace soryuusi
