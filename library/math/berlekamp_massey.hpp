// https://github.com/soryuusi0219/compro/blob/main/library/math/berlekamp_massey.hpp
#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace soryuusi {

// Returns c with a[i] = sum(c[j] * a[i-1-j]) for i >= c.size().
template<class T>
std::vector<T> berlekamp_massey(const std::vector<T>& a) {
  std::vector<T> c{T(1)}, previous{T(1)};
  std::size_t order = 0, shift = 1;
  T inverse = 1;
  for(std::size_t i = 0; i < a.size(); ++i, ++shift) {
    T discrepancy = a[i];
    for(std::size_t j = 1; j <= order; ++j) discrepancy += c[j]*a[i-j];
    if(discrepancy == T(0)) continue;

    const bool grows = order <= i-order;
    std::vector<T> saved;
    if(grows) {
      saved = c;
      order = i+1-order;
      c.resize(order+1);
    }
    const T scale = discrepancy*inverse;
    for(std::size_t j = 0; j < previous.size(); ++j) c[j+shift] -= scale*previous[j];
    if(grows) {
      previous = std::move(saved);
      inverse = T(1)/discrepancy;
      shift = 0;
    }
  }
  c.erase(c.begin());
  for(T& x : c) x = -x;
  return c;
}

}  // namespace soryuusi
