// https://github.com/soryuusi0219/compro/blob/main/library/math/black_box_linear_algebra.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "berlekamp_massey.hpp"
#include "internal/modint_traits.hpp"

namespace soryuusi {

namespace internal {

inline std::mt19937_64& black_box_rng() {
  static thread_local std::mt19937_64 rng(std::random_device{}());
  return rng;
}

template<class T>
T wiedemann_dot(const std::vector<T>& a, const std::vector<T>& b) {
  const int n = a.size();
  if constexpr (is_static_modint_like_v<T> && std::uint64_t(T::mod()) <= (1ULL<<31)) {
    // Reduce in batches so the scalar product needs fewer modular divisions.
    constexpr int batch = T::mod() <= (1ULL<<30) ? 16 : 4;
    std::uint64_t sum = 0;
    int i = 0;
    for(; i <= n-batch; i += batch) {
      for(int j = 0; j < batch; ++j) sum += std::uint64_t(a[i+j].val())*b[i+j].val();
      sum %= T::mod();
    }
    for(; i < n; ++i) sum += std::uint64_t(a[i].val())*b[i].val();
    return T::raw(sum%T::mod());
  } else {
    T sum = 0;
    for(int i = 0; i < n; ++i) sum += a[i]*b[i];
    return sum;
  }
}

}  // namespace internal

// apply(input, output) writes A*input into a distinct, preallocated output.
// Returns a monic divisor of the matrix minimal polynomial in ascending order.
template<class T, class Apply, class URBG = std::mt19937_64>
std::vector<T> black_box_minimal_polynomial(int n, Apply&& apply, URBG& rng = internal::black_box_rng()) {
  assert(n >= 0);
  if(n == 0) return {T(1)};
  std::uniform_int_distribution<std::uint64_t> sample(0,T::mod()-1);
  std::vector<T> left(n), right(n), next(n), sequence(std::size_t(n)*2);
  for(T& x : left) x = T::raw(sample(rng));
  for(T& x : right) x = T::raw(sample(rng));
  for(std::size_t k = 0; k < sequence.size(); ++k) {
    sequence[k] = internal::wiedemann_dot(left,right);
    if(k+1 < sequence.size()) {
      apply(std::as_const(right),next);
      right.swap(next);
    }
  }
  auto recurrence = berlekamp_massey(sequence);
  std::reverse(recurrence.begin(),recurrence.end());
  for(T& x : recurrence) x = -x;
  recurrence.push_back(T(1));
  return recurrence;
}

namespace internal {

template<class T>
std::optional<T> determinant_from_projection(int n, T diagonal_product, const std::vector<T>& polynomial) {
  if(polynomial[0] == T(0)) return T(0);
  if(polynomial.size()-1 != std::size_t(n)) return std::nullopt;
  return (n&1 ? -polynomial[0] : polynomial[0])/diagonal_product;
}

}  // namespace internal

template<class T, class Apply, class URBG = std::mt19937_64>
std::optional<T> black_box_determinant(int n, Apply&& apply, URBG& rng = internal::black_box_rng()) {
  assert(n >= 0);
  if(n == 0) return T(1);
  std::uniform_int_distribution<std::uint64_t> sample(1,T::mod()-1);
  std::vector<T> diagonal(n), scaled(n);
  T product = 1;
  for(T& x : diagonal) {
    x = T::raw(sample(rng));
    product *= x;
  }
  auto apply_scaled = [&](const std::vector<T>& input, std::vector<T>& output) {
    for(int i = 0; i < n; ++i) scaled[i] = diagonal[i]*input[i];
    apply(std::as_const(scaled),output);
  };
  return internal::determinant_from_projection(n,product,black_box_minimal_polynomial<T>(n,apply_scaled,rng));
}

}  // namespace soryuusi
