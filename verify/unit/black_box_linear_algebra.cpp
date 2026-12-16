#include <cassert>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "library/math/berlekamp_massey.hpp"
#include "library/math/black_box_linear_algebra.hpp"
#include "library/math/determinant_sparse.hpp"
#include "library/math/matrix.hpp"
#include "library/math/modint.hpp"

using namespace soryuusi;
using Mint = modint998244353;

void recurrence_cases() {
  using Bit = static_modint<2>;
  assert(berlekamp_massey(std::vector<Mint>{}).empty());
  assert(berlekamp_massey(std::vector<Mint>{0,0,0}).empty());
  assert(berlekamp_massey(std::vector<Mint>{1,0,0}) == std::vector<Mint>{0});
  assert(berlekamp_massey(std::vector<Mint>{0,1,1,2,3,5,8}) == (std::vector<Mint>{1,1}));
  for(int n = 1; n <= 7; ++n) for(int mask = 0; mask < (1<<n); ++mask) {
    std::vector<Bit> a(n);
    for(int i = 0; i < n; ++i) a[i] = (mask>>i)&1;
    const auto c = berlekamp_massey(a);
    const auto fits = [&](const std::vector<Bit>& candidate) {
      for(int i = candidate.size(); i < n; ++i) {
        Bit sum = 0;
        for(int j = 0; j < (int)candidate.size(); ++j) sum += candidate[j]*a[i-1-j];
        if(sum != a[i]) return false;
      }
      return true;
    };
    assert(fits(c));
    for(int k = 0; k < (int)c.size(); ++k) for(int b = 0; b < (1<<k); ++b) {
      std::vector<Bit> v(k);
      for(int j = 0; j < k; ++j) v[j] = (b>>j)&1;
      assert(!fits(v));
    }
  }
}

void black_box_cases(std::mt19937_64& rng) {
  const auto apply = [](const std::vector<Mint>& v, std::vector<Mint>& w) {
    w[0] = 2*v[0];
    w[1] = 3*v[1];
    w[2] = 5*v[2];
  };
  const auto polynomial = black_box_minimal_polynomial<Mint>(3,apply,rng);
  assert(polynomial == (std::vector<Mint>{-30,31,-10,1}));
  assert(black_box_determinant<Mint>(3,apply,rng) == Mint(30));
  assert(black_box_determinant<Mint>(0,apply,rng) == Mint(1));

  using Bit = static_modint<2>;
  const auto identity = [](const std::vector<Bit>& v, std::vector<Bit>& w) {w = v;};
  assert(!black_box_determinant<Bit>(3,identity,rng));
  const auto singular = [](const std::vector<Mint>& v, std::vector<Mint>& w) {w[0] = v[1]; w[1] = 0;};
  assert(black_box_determinant<Mint>(2,singular,rng) == Mint(0));
}

template<class T>
void compare(int n, const std::vector<std::tuple<int,int,T>>& entries, std::mt19937_64& rng) {
  Matrix<T> dense(n,n);
  for(const auto& [i,j,value] : entries) dense[i][j] = value;
  const T expected = dense.det();
  assert(determinant_sparse(n,entries) == expected);

  internal::SparseDeterminantMatrix<T> csr(n,entries);
  assert(csr.eliminate() == expected);
  if(const auto det = csr.wiedemann(rng)) assert(*det == expected);
  if(const auto det = csr.structured_det()) assert(*det == expected);
  else {
    const T factor = csr.peel();
    assert((factor == T(0) ? T(0) : factor*csr.eliminate()) == expected);
  }
}

template<class T>
void sparse_cases(std::mt19937_64& rng) {
  using Edge = std::tuple<int,int,T>;
  compare<T>(0,{},rng);
  compare<T>(3,{{0,1,2},{1,2,3},{2,0,5},{0,1,7}},rng);
  compare<T>(3,{{0,1,2},{1,2,3},{2,0,5},{0,1,0}},rng);
  compare<T>(4,{{1,0,1},{0,1,1},{1,2,1},{0,0,1},{2,0,1},{1,3,1},{3,0,1},{3,3,1}},rng);
  // Arrowhead with two missing diagonal entries, including the center.
  compare<T>(4,{{0,2,1},{1,1,1},{1,2,1},{2,0,1},{2,3,1},{3,2,1},{3,3,1}},rng);
  for(int n = 1; n <= 14; ++n) for(int rep = 0; rep < 30; ++rep) {
    std::vector<Edge> entries;
    for(int i = 0; i < n; ++i) {
      if(rep%3 != 0) entries.emplace_back(i,(i+1)%n,T(1));
      for(int j = 0, count = rng()%5; j < count; ++j) entries.emplace_back(i,rng()%n,T(rng()%9));
    }
    compare(n,entries,rng);
  }
  const int n = 128;
  std::vector<Edge> entries;
  for(int i = 0; i < n; ++i) {
    entries.emplace_back(i,i,T(1));
    entries.emplace_back(i,(i+1)%n,T(1));
    entries.emplace_back(i,(i+11)%n,T(rng()%7));
  }
  compare(n,entries,rng);
}

int main() {
  std::mt19937_64 rng(20261215);
  recurrence_cases();
  black_box_cases(rng);
  sparse_cases<Mint>(rng);
  sparse_cases<static_modint<2>>(rng);
  dynamic_modint<7>::set_mod(1000000007);
  sparse_cases<dynamic_modint<7>>(rng);
  sparse_cases<static_modint64<2305843009213693951ULL>>(rng);
}
