// https://github.com/soryuusi0219/compro/blob/main/library/math/determinant_sparse.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>
#include <random>
#include <tuple>
#include <utility>
#include <vector>

#include "black_box_linear_algebra.hpp"
#include "internal/internal_math.hpp"
#include "internal/modint_traits.hpp"

namespace soryuusi {

namespace internal {

template<class T>
struct SparseDeterminantMatrix {
  int n;
  std::vector<std::size_t> start;
  std::vector<std::pair<int,T>> entries;

  SparseDeterminantMatrix(int n, const std::vector<std::tuple<int,int,T>>& values) : n(n), start(std::size_t(n)+1), entries(values.size()) {
    for(const auto& [row,column,value] : values) {
      assert(0 <= row && row < n && 0 <= column && column < n);
      ++start[row+1];
    }
    std::partial_sum(start.begin(),start.end(),start.begin());
    auto cursor = start;
    for(const auto& [row,column,value] : values) entries[cursor[row]++] = {column,value};

    // Stable row bucketing preserves the original last-write-wins semantics.
    std::vector<int> seen(n,-1);
    std::vector<std::size_t> position(n);
    std::size_t size = 0;
    for(int row = 0; row < n; ++row) {
      const std::size_t begin = start[row];
      start[row] = size;
      for(std::size_t i = begin; i < start[row+1]; ++i) {
        const auto [column,value] = entries[i];
        if(seen[column] != row) {
          seen[column] = row;
          position[column] = size++;
        }
        entries[position[column]] = {column,value};
      }
      size = std::remove_if(entries.begin()+start[row],entries.begin()+size,[](const auto& edge) {return edge.second == T(0);})-entries.begin();
    }
    start[n] = size;
    entries.resize(size);
  }

  static T permutation_sign(std::vector<int> permutation) {
    bool odd = false;
    for(int i = 0; i < (int)permutation.size(); ++i) while(permutation[i] != i) {
      std::swap(permutation[i],permutation[permutation[i]]);
      odd = !odd;
    }
    return odd ? T(-1) : T(1);
  }

  // All off-diagonal entries are in the row or column of the center.
  T arrowhead_det(int center) const {
    std::vector<T> spoke(n);
    T center_value = 0;
    for(std::size_t i = start[center]; i < start[center+1]; ++i) {
      const auto& [column,value] = entries[i];
      if(column == center) center_value = value;
      else spoke[column] = value;
    }
    T product = 1, correction = 0;
    for(int row = 0; row < n; ++row) if(row != center) {
      T diagonal = 0, incoming = 0;
      for(std::size_t i = start[row]; i < start[row+1]; ++i) {
        const auto& [column,value] = entries[i];
        if(column == row) diagonal = value;
        else incoming = value;
      }
      correction = correction*diagonal + product*incoming*spoke[row];
      product *= diagonal;
    }
    return center_value*product-correction;
  }

  std::optional<T> structured_det() const {
    if(entries.size() < std::size_t(n)) return T(0);
    std::vector<bool> column_present(n);
    bool upper = true, lower = true;
    T diagonal = 1, permutation_product = 1;
    int center_row = -2, center_column = -2;
    const bool one_per_row = entries.size() == std::size_t(n);
    for(int row = 0; row < n; ++row) {
      if(start[row] == start[row+1]) return T(0);
      T pivot = 0;
      for(std::size_t i = start[row]; i < start[row+1]; ++i) {
        const auto& [column,value] = entries[i];
        column_present[column] = true;
        upper &= row <= column;
        lower &= row >= column;
        if(row == column) pivot = value;
        else if(center_row == -2) {
          center_row = row;
          center_column = column;
        } else {
          if(center_row != row && center_row != column) center_row = -1;
          if(center_column != row && center_column != column) center_column = -1;
        }
      }
      diagonal *= pivot;
      if(one_per_row) permutation_product *= entries[start[row]].second;
    }
    if(upper || lower) return diagonal;
    if(std::find(column_present.begin(),column_present.end(),false) != column_present.end()) return T(0);
    if(one_per_row) {
      std::vector<int> permutation(n);
      for(int row = 0; row < n; ++row) permutation[row] = entries[start[row]].first;
      return permutation_product*permutation_sign(std::move(permutation));
    }
    if(center_row >= 0) return arrowhead_det(center_row);
    if(center_column >= 0) return arrowhead_det(center_column);
    return std::nullopt;
  }

  // Expand at rows or columns with just one entry, then compact the CSR.
  T peel() {
    std::vector<int> row_degree(n), column_degree(n);
    std::vector<std::pair<int,bool>> queue;
    for(const auto& [column,value] : entries) ++column_degree[column];
    for(int i = 0; i < n; ++i) {
      row_degree[i] = start[i+1]-start[i];
      if(row_degree[i] == 1) queue.emplace_back(i,false);
      if(column_degree[i] == 1) queue.emplace_back(i,true);
    }
    if(queue.empty()) return T(1);

    std::vector<std::size_t> column_start(std::size_t(n)+1);
    for(int i = 0; i < n; ++i) column_start[i+1] = column_start[i]+column_degree[i];
    auto cursor = column_start;
    std::vector<std::pair<int,T>> transpose(entries.size());
    for(int row = 0; row < n; ++row) for(std::size_t i = start[row]; i < start[row+1]; ++i) {
      const auto& [column,value] = entries[i];
      transpose[cursor[column]++] = {row,value};
    }

    T product = 1;
    std::vector<int> permutation(n,-1);
    for(std::size_t head = 0; head < queue.size(); ++head) {
      const auto [index,is_column] = queue[head];
      int row = index, column = index;
      if(is_column) {
        if(column_degree[column] < 0) continue;
        if(column_degree[column] == 0) return T(0);
        std::size_t i = column_start[column];
        while(row_degree[transpose[i].first] < 0) ++i;
        row = transpose[i].first;
        product *= transpose[i].second;
      } else {
        if(row_degree[row] < 0) continue;
        if(row_degree[row] == 0) return T(0);
        std::size_t i = start[row];
        while(column_degree[entries[i].first] < 0) ++i;
        column = entries[i].first;
        product *= entries[i].second;
      }
      permutation[row] = column;
      row_degree[row] = column_degree[column] = -1;
      for(std::size_t i = start[row]; i < start[row+1]; ++i) {
        const int j = entries[i].first;
        if(column_degree[j] > 0 && --column_degree[j] <= 1) queue.emplace_back(j,true);
      }
      for(std::size_t i = column_start[column]; i < column_start[column+1]; ++i) {
        const int j = transpose[i].first;
        if(row_degree[j] > 0 && --row_degree[j] <= 1) queue.emplace_back(j,false);
      }
    }

    std::vector<int> columns, index(n);
    for(int i = 0; i < n; ++i) if(column_degree[i] >= 0) {
      index[i] = columns.size();
      columns.push_back(i);
    }
    int rows = 0;
    std::size_t size = 0;
    for(int row = 0; row < n; ++row) if(row_degree[row] >= 0) {
      permutation[row] = columns[rows];
      const auto first = start[row], last = start[row+1];
      start[rows++] = size;
      for(std::size_t i = first; i < last; ++i) {
        const auto [column,value] = entries[i];
        if(column_degree[column] >= 0) entries[size++] = {index[column],value};
      }
    }
    n = rows;
    start.resize(std::size_t(n)+1);
    start[n] = size;
    entries.resize(size);
    return product*permutation_sign(std::move(permutation));
  }

  T eliminate() const {
    std::vector<std::vector<T>> matrix(n,std::vector<T>(n));
    std::vector<int> order(n), permutation(n), columns;
    std::iota(order.begin(),order.end(),0);
    std::sort(order.begin(),order.end(),[&](int a, int b) {return start[a+1]-start[a] < start[b+1]-start[b];});
    for(int i = 0; i < n; ++i) for(std::size_t j = start[i]; j < start[i+1]; ++j) matrix[i][entries[j].first] = entries[j].second;

    T det = 1;
    for(int step = 0; step < n; ++step) {
      const int row = order[step];
      auto& pivot = matrix[row];
      int first = 0;
      while(first < n && pivot[first] == T(0)) ++first;
      if(first == n) return T(0);
      permutation[row] = first;
      det *= pivot[first];
      if(step+1 == n) break;

      const T inverse = T(1)/pivot[first];
      columns.clear();
      for(int j = first+1; j < n; ++j) if(pivot[j] != T(0)) columns.push_back(j);
      for(int i = step+1; i < n; ++i) {
        auto& current = matrix[order[i]];
        if(current[first] == T(0)) continue;
        const T factor = current[first]*inverse;
        current[first] = T(0);
        if(columns.size()*2 >= std::size_t(n-first)) {
          for(int j = first+1; j < n; ++j) current[j] -= factor*pivot[j];
        } else {
          for(int j : columns) current[j] -= factor*pivot[j];
        }
      }
    }
    return det*permutation_sign(std::move(permutation));
  }

  template<class URBG>
  std::optional<T> wiedemann(URBG& rng) const {
    std::uniform_int_distribution<std::uint64_t> sample(1,T::mod()-1);
    auto scaled = entries;
    T product = 1;
    for(int row = 0; row < n; ++row) {
      const T scale = T::raw(sample(rng));
      product *= scale;
      for(std::size_t i = start[row]; i < start[row+1]; ++i) scaled[i].second *= scale;
    }
    const auto apply = [&](const std::vector<T>& input, std::vector<T>& output) {
      for(int row = 0; row < n; ++row) {
        std::size_t i = start[row], end = start[row+1];
        if constexpr (is_static_modint_like_v<T> && std::uint64_t(T::mod()) <= (1ULL<<31)) {
          constexpr std::size_t batch = T::mod() <= (1ULL<<30) ? 16 : 4;
          std::uint64_t sum = 0;
          for(; end-i >= batch; i += batch) {
            for(std::size_t j = 0; j < batch; ++j) sum += std::uint64_t(scaled[i+j].second.val())*input[scaled[i+j].first].val();
            sum %= T::mod();
          }
          for(; i < end; ++i) sum += std::uint64_t(scaled[i].second.val())*input[scaled[i].first].val();
          output[row] = T::raw(sum%T::mod());
        } else {
          T sum = 0;
          for(; i < end; ++i) sum += scaled[i].second*input[scaled[i].first];
          output[row] = sum;
        }
      }
    };
    return determinant_from_projection(n,product,black_box_minimal_polynomial<T>(n,apply,rng));
  }
};

}  // namespace internal

template<class T>
T determinant_sparse(int n, std::vector<std::tuple<int,int,T>> values) {
  assert(n >= 0);
  if(n == 0) return T(1);
  internal::SparseDeterminantMatrix<T> matrix(n,values);
  if(const auto result = matrix.structured_det()) return *result;
  T factor = 1;
  if(n >= 96 && matrix.entries.size() <= std::size_t(n)*8) {
    factor = matrix.peel();
    if(factor == T(0) || matrix.n == 0) return factor;
    if(matrix.n != n) {
      if(const auto result = matrix.structured_det()) return factor*(*result);
      n = matrix.n;
    }
  }
  if constexpr (internal::is_modint_like_v<T>) {
    const auto area = std::uint64_t(n)*n;
    const auto mod = std::uint64_t(T::mod());
    if(n >= 96 && matrix.entries.size() <= area/4 && std::uint64_t(n)*4 < mod && internal::is_prime64_runtime(mod)) {
      auto& rng = internal::black_box_rng();
      for(int attempt = 0; attempt < 2; ++attempt) {
        if(const auto result = matrix.wiedemann(rng)) return factor*(*result);
      }
    }
  }
  return factor*matrix.eliminate();
}

}  // namespace soryuusi
