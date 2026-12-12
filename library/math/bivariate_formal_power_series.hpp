// https://github.com/soryuusi0219/compro/blob/main/library/math/bivariate_formal_power_series.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <numeric>
#include <optional>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "convolution2d.hpp"
#include "formal_power_series.hpp"
#include "internal/bivariate_fps_composition.hpp"
#include "internal/internal_bit.hpp"
#include "internal/internal_fps_composition.hpp"
#include "internal/internal_math.hpp"
#include "internal/modint_traits.hpp"
#include "mod_sqrt.hpp"
#include "modint_factorials.hpp"
#include "ntt.hpp"

namespace soryuusi {

template<class T, class Factorials = modint_factorials<T>>
class BivariateFormalPowerSeries {
  using Series = BivariateFormalPowerSeries;
  using FPS = FormalPowerSeries<T,Factorials>;
  using Graeffe = internal::BivariateGraeffe<T,Series>;
  int h = 0, w = 0;
  std::vector<T> values;

  inline static Factorials factorials{};

  static int doubled(int k, int limit) {return k+std::min(k,limit-k);}

  static Series constant_at(T value, int H, int W) {
    Series out(H,W);
    if(!out.empty()) out.values[0] = value;
    return out;
  }

  Series transpose_prefix(int H, int W) const {
    H = std::min(h,H);
    W = std::min(w,W);
    Series out(W,H);
    if(out.empty()) return out;
    if(H == h && W == w) internal::rect_transpose(values,out.values,h,w);
    else for(int i = 0; i < H; ++i) for(int j = 0; j < W; ++j) out(j,i) = (*this)(i,j);
    return out;
  }

  FPS row_series(int i, int W) const {
    if(i >= h || w == 0) return FPS{T(0)};
    auto line = row(i);
    return FPS(line.begin(),line.begin()+std::min(w,W));
  }

  FPS row_series(int W) const {return row_series(0,W);}

  static bool is_unit(T value) {return value != T(0) && std::gcd(std::uint64_t(value.val()),std::uint64_t(T::mod())) == 1;}

  static int product_length(int a, int b, long long last) {
    const long long degree = std::min((long long)a+b-2,last);
    return internal::rect_length(degree+1);
  }

  template<class GetRow>
  static Series compose_rows(int rows, int cols, GetRow get_row, const Series& g, int H, int W) {
    if(!internal::rect_area<T>(H,W) || rows == 0 || cols == 0) return Series(H,W);
    cols = std::min(cols,W);
    Series inner = g.pre(std::min(g.h,H),std::min(g.w,W));
    inner.shrink();
    if(inner.empty()) {
      Series result(H,W);
      std::copy_n(get_row(0).begin(),cols,result.values.begin());
      return result;
    }
    int x_order = inner.h, y_order = inner.w;
    int axis_order = W;
    long long order = (long long)inner.h+inner.w;
    std::vector<SparseTerm> terms;
    constexpr int sparse_limit = 8;
    terms.reserve(sparse_limit+1);
    for(int i = 0; i < inner.h; ++i) for(int j = 0; j < inner.w; ++j) if(inner(i,j) != T(0)) {
      x_order = std::min(x_order,i);
      y_order = std::min(y_order,j);
      order = std::min(order,(long long)i+j);
      if(i == 0) axis_order = std::min(axis_order,j);
      if(terms.size() <= sparse_limit) terms.push_back({i,j,inner(i,j)});
    }
    if(x_order) rows = std::min(rows,(H-1)/x_order+1);
    if(y_order) rows = std::min(rows,(W-1)/y_order+1);
    if(order) rows = std::min<long long>(rows,((long long)H+W-2)/order+1);
    if(axis_order) rows = std::min<long long>(rows,(long long)H+(W-1)/axis_order);
    while(rows > 0 && std::all_of(get_row(rows-1).begin(),get_row(rows-1).begin()+cols,[](const T& x) {return x == T(0);})) --rows;
    if(rows == 0) return Series(H,W);

    const bool sparse = terms.size() <= sparse_limit;
    if(rows >= (sparse ? 160 : 24) && std::size_t(H)*W >= 256 && Graeffe::fits(H,W,rows)) {
      const int nh = std::min<long long>(H,(long long)(rows-1)*(inner.h-1)+1);
      const int nw = std::min<long long>(W,(long long)(rows-1)*(inner.w-1)+cols);
      auto result = Graeffe(nw,rows).composition(nh,cols,get_row,inner);
      result.pred(H,W);
      return result;
    }

    Series result(1,cols);
    std::copy_n(get_row(rows-1).begin(),cols,result.values.begin());
    for(int i = rows-1; i-- > 0;) {
      int nh = product_length(result.h,inner.h,H-1), nw = product_length(result.w,inner.w,W-1);
      result = sparse ? result.mul_sparse(terms,nh,nw) : result.mul_trunc(inner,nh,nw);
      for(int j = 0; j < cols; ++j) result(0,j) += get_row(i)[j];
    }
    result.pred(H,W);
    return result;
  }

  Series stride_rows(int parity) const {
    if(h <= parity) return Series(0,w);
    Series out((h-parity-1)/2+1,w);
    for(int i = 0; i < out.h; ++i) std::copy_n(row(2*i+parity).begin(),w,out.row(i).begin());
    return out;
  }

  Series inverse_x_projected(int H, int W, int degree, const Series& unit_inverse) const {
    Series normalized = pre(std::min(h,degree),std::min(w,W));
    std::fill(normalized.row(0).begin(),normalized.row(0).end(),T(0));
    if(unit_inverse.w == 1) normalized *= unit_inverse(0,0);
    else normalized = normalized.mul_trunc(unit_inverse,normalized.h,W);
    auto projected = Graeffe(W,degree).project(degree,normalized);
    Series power(degree-1,W);
    for(int i = 1; i < degree; ++i) {
      const T scale = T(degree-1)*factorials.mint_inv(i);
      for(int j = 0; j < W; ++j) power(degree-1-i,j) = projected(i,j)*scale;
    }
    auto inverse = (power.log()*(-factorials.mint_inv(degree-1))).exp().shift_x(1);
    if(unit_inverse.w == 1) {
      const T slope = unit_inverse(0,0);
      if(slope != T(1)) {
        T scale = 1;
        for(int i = 1; i < degree; ++i) {
          scale *= slope;
          for(T& x : inverse.row(i)) x *= scale;
        }
      }
    } else {
      const FPS step = unit_inverse.row_series(W);
      FPS scaling{T(1)};
      for(int i = 1; i < degree; ++i) {
        (scaling *= step).pred(W);
        const FPS line = (inverse.row_series(i,W)*scaling).pre(W);
        std::copy_n(line.begin(),W,inverse.row(i).begin());
      }
    }
    if(H == degree) return inverse;

    // Taylor shift by -F(0,Y) over the coefficient ring. At most degree-H
    // nonconstant powers of the shift survive the Y truncation.
    Series powers(degree-H+1,W), reversed(degree,W);
    FPS shift = -row_series(W), term{T(1)};
    powers(0,0) = 1;
    for(int i = 1; i < powers.h; ++i) {
      (term *= shift).pred(W) *= factorials.mint_inv(i);
      std::copy_n(term.begin(),W,powers.row(i).begin());
    }
    T fact = 1;
    for(int i = 0; i < degree; ++i) {
      for(int j = 0; j < W; ++j) reversed(degree-1-i,j) = inverse(i,j)*fact;
      fact *= T(i+1);
    }
    const auto shifted = reversed.mul_trunc(powers,degree,W);
    Series out(H,W);
    T ifact = 1;
    for(int i = 0; i < H; ++i) {
      for(int j = 0; j < W; ++j) out(i,j) = shifted(degree-1-i,j)*ifact;
      if(i+1 < H) ifact *= factorials.mint_inv(i+1);
    }
    return out;
  }

  Series rows_from(int first) const {
    if(first >= h) return Series(0,w);
    if(w == 0) return Series(h-first,0);
    return Series(h-first,w,std::vector<T>(values.begin()+std::size_t(first)*w,values.end()));
  }

  void append_rows(const Series& other, T scale) {
    assert(w == other.w);
    for(const T& x : other.values) values.push_back(x*scale);
    h += other.h;
  }

  Series inv_ordered(int H, int W) const {
    if(H <= 1) return Series(H,W,row_series(W).inv(W));
    Series g(1,W,row_series(W).inv(W));
    g.values.reserve(internal::rect_area<T>(H,W));
    if constexpr (is_ntt_friendly_v<T>) {
      using NTT = NTTEngine<T>;
      constexpr int limit = 1 << NTT::rank2;
      const long long full_width = 2LL*W-1;
      std::vector<T> error, inverse;
      while(g.h < H) {
        const int k = g.h, next = doubled(k,H);
        if(next > limit/full_width) break;
        const int stride = static_cast<int>(full_width);
        const int len = soryuusi::bit_ceil(static_cast<unsigned>(next*stride));
        error.assign(len,T(0));
        inverse.assign(len,T(0));
        for(int i = 0; i < std::min(h,next); ++i) std::copy_n(row(i).begin(),std::min(w,W),error.data()+std::size_t(i)*stride);
        for(int i = 0; i < k; ++i) std::copy_n(g.row(i).begin(),W,inverse.data()+std::size_t(i)*stride);
        NTT::ntt(error);
        NTT::ntt(inverse);
        for(int i = 0; i < len; ++i) error[i] *= inverse[i];
        NTT::intt_unnormalized(error);
        // Wraparound can reach only rows below k. Keep the high x-band
        // and discard its y-tail before multiplying by the same spectrum.
        std::fill_n(error.begin(),k*stride,T(0));
        for(int i = k; i < next; ++i) std::fill(error.begin()+i*stride+W,error.begin()+(i+1)*stride,T(0));
        std::fill(error.begin()+next*stride,error.end(),T(0));
        NTT::ntt(error);
        for(int i = 0; i < len; ++i) error[i] *= inverse[i];
        NTT::intt_unnormalized(error);
        const T scale = NTT::inverse_size(len), correction = -scale*scale;
        for(int i = k; i < next; ++i) for(int j = 0; j < W; ++j) g.values.push_back(error[i*stride+j]*correction);
        g.h = next;
      }
    }
    while(g.h < H) {
      const int k = g.h, next = doubled(k,H), count = next-k;
      Series error = mul_trunc(g,next,W).rows_from(k);
      g.append_rows(g.mul_trunc(error,count,W),T(-1));
    }
    return g;
  }

  Series inv_few_rows(int H, int W) const {
    using NTT = NTTEngine<T>;
    const int len = soryuusi::bit_ceil(static_cast<unsigned>(2LL*W-1));
    const bool one_product = 3LL*W-2 <= len;
    Series g(H,W);
    const auto initial = row_series(W).inv(W);
    std::copy(initial.begin(),initial.end(),g.values.begin());
    const int source_rows = std::min(h,H)-1;
    std::vector<T> source(internal::rect_area<T>(source_rows,len)), inverse(internal::rect_area<T>(H-1,len)), sum(len);
    std::copy(initial.begin(),initial.end(),inverse.begin());
    NTT::ntt(inverse.begin(),inverse.begin()+len);
    for(int i = 1; i <= source_rows; ++i) {
      auto dest = source.begin()+std::size_t(i-1)*len;
      std::copy_n(row(i).begin(),std::min(w,W),dest);
      NTT::ntt(dest,dest+len);
    }
    const T scale = NTT::inverse_size(len);
    for(int i = 1; i < H; ++i) {
      std::fill(sum.begin(),sum.end(),T(0));
      for(int j = 1; j <= std::min(i,source_rows); ++j) {
        const T* a = source.data()+std::size_t(j-1)*len;
        const T* b = inverse.data()+std::size_t(i-j)*len;
        for(int k = 0; k < len; ++k) sum[k] += a[k]*b[k];
      }
      // The longer padding can hold the product of three y-polynomials.
      if(!one_product) {
        NTT::intt_unnormalized(sum);
        std::fill(sum.begin()+W,sum.end(),T(0));
        NTT::ntt(sum);
      }
      for(int k = 0; k < len; ++k) sum[k] *= inverse[k];
      NTT::intt_unnormalized(sum);
      const T correction = one_product ? -scale : -scale*scale;
      auto out = g.row(i);
      for(int j = 0; j < W; ++j) out[j] = sum[j]*correction;
      if(i+1 < H) {
        auto dest = inverse.begin()+std::size_t(i)*len;
        std::copy(out.begin(),out.end(),dest);
        NTT::ntt(dest,dest+len);
      }
    }
    return g;
  }

  Series log_ordered(int H, int W) const {
    auto base = row_series(W).log(W);
    if(H == 1) return Series(1,W,std::move(base));
    Series derivative = pre(std::min(h,H),std::min(w,W)).diff_x();
    Series out = derivative.mul_trunc(inv_ordered(H-1,W),H-1,W).integral_x();
    std::copy(base.begin(),base.end(),out.values.begin());
    return out;
  }

  Series exp_ordered(int H, int W) const {
    Series g(1,W,row_series(W).exp(W));
    g.values.reserve(internal::rect_area<T>(H,W));
    while(g.h < H) {
      const int k = g.h, next = doubled(k,H), count = next-k;
      Series error = g.log_ordered(next,W).rows_from(k);
      for(int i = 0; i < std::min(count,std::max(0,h-k)); ++i) {
        for(int j = 0; j < std::min(w,W); ++j) error(i,j) -= (*this)(i+k,j);
      }
      g.append_rows(g.mul_trunc(error,count,W),T(-1));
    }
    return g;
  }

  Series sqrt_ordered(int H, int W) const {
    Series g(1,W,row_series(W).sqrt(W));
    g.values.reserve(internal::rect_area<T>(H,W));
    if(H == 1) return g;
    const T half = T(2).inv();
    while(g.h < H) {
      const int k = g.h, next = doubled(k,H), count = next-k;
      Series error = g.mul_trunc(g,next,W).rows_from(k);
      for(int i = 0; i < std::min(count,std::max(0,h-k)); ++i) {
        for(int j = 0; j < std::min(w,W); ++j) error(i,j) -= (*this)(i+k,j);
      }
      g.append_rows(error.mul_trunc(g.inv_ordered(count,W),count,W),-half);
    }
    return g;
  }

  template<auto Op>
  Series oriented(int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    if(W == 1 && H > 1) return (transpose_prefix(H,W).*Op)(1,H).transpose_prefix(1,H);
    if(H > 1 && H < W) return (transpose_prefix(H,W).*Op)(W,H).transpose_prefix(W,H);
    return (this->*Op)(H,W);
  }

  template<bool Subtract>
  Series& combine(const Series& rhs) {
    if(this == &rhs) {
      if constexpr (Subtract) std::fill(values.begin(),values.end(),T(0));
      else for(auto& x : values) x += x;
      return *this;
    }
    pred(std::max(h,rhs.h),std::max(w,rhs.w));
    if(rhs.empty()) return *this;
    for(int i = 0; i < rhs.h; ++i) {
      auto out = row(i);
      auto in = rhs.row(i);
      for(int j = 0; j < rhs.w; ++j) {
        if constexpr (Subtract) out[j] -= in[j];
        else out[j] += in[j];
      }
    }
    return *this;
  }

public:
  struct SparseTerm {int x, y; T value;};

  BivariateFormalPowerSeries() = default;
  BivariateFormalPowerSeries(const Series&) = default;
  Series& operator=(const Series& rhs) {
    values = rhs.values;
    h = rhs.h;
    w = rhs.w;
    return *this;
  }
  BivariateFormalPowerSeries(Series&& rhs) noexcept : h(std::exchange(rhs.h,0)), w(std::exchange(rhs.w,0)), values(std::move(rhs.values)) {}
  Series& operator=(Series&& rhs) noexcept {
    if(this != &rhs) {
      values = std::move(rhs.values);
      h = std::exchange(rhs.h,0);
      w = std::exchange(rhs.w,0);
    }
    return *this;
  }
  BivariateFormalPowerSeries(int H, int W) : h(H), w(W), values(internal::rect_area<T>(H,W)) {}
  BivariateFormalPowerSeries(int H, int W, std::vector<T> coefficients) : h(H), w(W), values(std::move(coefficients)) {
    if(values.size() != internal::rect_area<T>(H,W)) throw std::invalid_argument("coefficient count differs from rectangle area");
  }
  explicit BivariateFormalPowerSeries(T constant) : h(1), w(1), values{constant} {}
  explicit BivariateFormalPowerSeries(const std::vector<std::vector<T>>& rows)
    : BivariateFormalPowerSeries(internal::rect_length(rows.size()),rows.empty() ? 0 : internal::rect_length(rows.front().size())) {
    auto out = values.begin();
    for(const auto& row : rows) {
      if(row.size() != std::size_t(w)) throw std::invalid_argument("ragged coefficient rectangle");
      out = std::copy(row.begin(),row.end(),out);
    }
  }

  int height() const {return h;}
  int width() const {return w;}
  std::size_t size() const {return values.size();}
  bool empty() const {return values.empty();}
  std::span<T> coefficients() {return values;}
  std::span<const T> coefficients() const {return values;}
  std::span<T> row(int i) {
    assert(0 <= i && i < h);
    return coefficients().subspan(std::size_t(i)*w,w);
  }
  std::span<const T> row(int i) const {
    assert(0 <= i && i < h);
    return coefficients().subspan(std::size_t(i)*w,w);
  }
  T& operator()(int i, int j) {
    assert(0 <= j && j < w);
    return row(i)[j];
  }
  const T& operator()(int i, int j) const {
    assert(0 <= j && j < w);
    return row(i)[j];
  }
  T coeff(int i, int j) const {return 0 <= i && i < h && 0 <= j && j < w ? (*this)(i,j) : T(0);}

  Series pre(int H, int W) const {
    Series out(H,W);
    const int cols = std::min(w,W);
    if(cols) for(int i = 0; i < std::min(h,H); ++i) std::copy_n(row(i).begin(),cols,out.row(i).begin());
    return out;
  }
  Series& pred(int H, int W) {
    if(W == w) {
      values.resize(internal::rect_area<T>(H,W));
      h = H;
    } else {
      *this = pre(H,W);
    }
    return *this;
  }
  Series& shrink() {
    int H = 0, W = 0;
    if(!empty()) for(int i = 0; i < h; ++i) for(int j = w; j > 0;) if((*this)(i,--j) != T(0)) {
      H = i+1;
      W = std::max(W,j+1);
      break;
    }
    return pred(H,W);
  }

  Series& operator+=(const Series& rhs) {return combine<false>(rhs);}
  Series& operator-=(const Series& rhs) {return combine<true>(rhs);}
  Series& operator+=(const T& scalar) {
    if(empty()) return *this = Series(scalar);
    values[0] += scalar;
    return *this;
  }
  Series& operator-=(const T& scalar) {
    if(empty()) return *this = Series(-scalar);
    values[0] -= scalar;
    return *this;
  }
  Series& operator*=(T scalar) {
    for(auto& x : values) x *= scalar;
    return *this;
  }
  Series& operator/=(T scalar) {return empty() ? *this : *this *= scalar.inv();}
  friend Series operator+(Series a, const Series& b) {a += b; return a;}
  friend Series operator-(Series a, const Series& b) {a -= b; return a;}
  friend Series operator+(Series a, const T& b) {a += b; return a;}
  friend Series operator-(Series a, const T& b) {a -= b; return a;}
  friend Series operator*(Series a, T b) {a *= b; return a;}
  friend Series operator/(Series a, T b) {a /= b; return a;}
  Series operator-() const {return *this*T(-1);}

  friend Series operator*(const Series& a, const Series& b) {
    if(a.empty() || b.empty()) return {};
    const int H = internal::rect_length((long long)a.h+b.h-1), W = internal::rect_length((long long)a.w+b.w-1);
    return a.mul_trunc(b,H,W);
  }
  Series& operator*=(const Series& g) {return *this = *this*g;}
  Series& operator/=(const Series& g) {return *this = *this/g;}
  friend Series operator/(const Series& f, const Series& g) {
    if(f.empty()) return f;
    return f.mul_trunc(g.inv(f.h,f.w),f.h,f.w);
  }
  Series mul_trunc(const Series& g, int H, int W) const {
    return Series(H,W,convolution2d_truncated<T>(values,h,w,g.values,g.h,g.w,H,W));
  }
  Series mul_sparse(const std::vector<SparseTerm>& terms) const {return mul_sparse(terms,h,w);}
  Series mul_sparse(const std::vector<SparseTerm>& terms, int H, int W) const {
    Series result(H,W);
    for(const auto& [x,y,value] : terms) {
      if(x < 0 || y < 0) throw std::invalid_argument("negative sparse exponent");
      if(x >= H || y >= W || empty() || value == T(0)) continue;
      const int nh = std::min(h,H-x), nw = std::min(w,W-y);
      for(int i = 0; i < nh; ++i) {
        const auto source = row(i);
        auto dest = result.row(i+x).subspan(y,nw);
        for(int j = 0; j < nw; ++j) dest[j] += source[j]*value;
      }
    }
    return result;
  }

  T eval(T x, T y) const {
    T result = 0;
    if(empty()) return result;
    for(int i = h; i-- > 0;) {
      T line = 0;
      for(int j = w; j-- > 0;) line = line*y+(*this)(i,j);
      result = result*x+line;
    }
    return result;
  }

  std::vector<T> mult_eval(const std::vector<T>& xs, const std::vector<T>& ys) const {
    const int H = internal::rect_length(xs.size()), W = internal::rect_length(ys.size());
    Series out(H,W);
    if(out.empty() || empty()) return std::move(out.values);
    Series along_y(W,h);
    for(int i = 0; i < h; ++i) {
      const auto evaluated = row_series(i,w).mult_eval(ys);
      for(int j = 0; j < W; ++j) along_y(j,i) = evaluated[j];
    }
    for(int j = 0; j < W; ++j) {
      const auto evaluated = along_y.row_series(j,h).mult_eval(xs);
      for(int i = 0; i < H; ++i) out(i,j) = evaluated[i];
    }
    return std::move(out.values);
  }

  static Series interpolation(const std::vector<T>& xs, const std::vector<T>& ys, std::span<const T> grid) {
    const int H = internal::rect_length(xs.size()), W = internal::rect_length(ys.size());
    if(grid.size() != internal::rect_area<T>(H,W)) throw std::invalid_argument("grid size differs from point count");
    if(grid.empty()) return Series(H,W);
    Series along_y(W,H);
    for(int i = 0; i < H; ++i) {
      auto line = grid.subspan(std::size_t(i)*W,W);
      const auto poly = FPS::interpolation(ys,std::vector<T>(line.begin(),line.end()));
      for(int j = 0; j < W; ++j) along_y(j,i) = poly[j];
    }
    Series out(W,H);
    for(int j = 0; j < W; ++j) {
      const auto line = along_y.row(j);
      const auto poly = FPS::interpolation(xs,std::vector<T>(line.begin(),line.end()));
      std::copy(poly.begin(),poly.end(),out.row(j).begin());
    }
    return out.transpose_prefix(W,H);
  }

  Series Taylor_shift_y(T offset) const {
    if(empty() || offset == T(0)) return *this;
    Series out(h,w);
    for(int i = 0; i < h; ++i) {
      const auto shifted = row_series(i,w).Taylor_shift(offset);
      std::copy(shifted.begin(),shifted.end(),out.row(i).begin());
    }
    return out;
  }
  Series Taylor_shift_x(T offset) const {
    if(empty() || offset == T(0)) return *this;
    return transpose_prefix(h,w).Taylor_shift_y(offset).transpose_prefix(w,h);
  }

  Series prefix_sum_y() const {
    if(empty()) return *this;
    Series out(h,internal::rect_length((long long)w+1));
    for(int i = 0; i < h; ++i) {
      const auto summed = row_series(i,w).prefix_sum();
      std::copy(summed.begin(),summed.end(),out.row(i).begin());
    }
    return out;
  }
  Series prefix_sum_x() const {
    if(empty()) return *this;
    auto out = transpose_prefix(h,w).prefix_sum_y();
    return out.transpose_prefix(out.h,out.w);
  }

  static Series composition(const FPS& f, const Series& g) {return composition(f,g,g.h,g.w);}
  static Series composition(const FPS& f, const Series& g, int H, int W) {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    if(H == 1 || g.h == 1) {
      Series out(1,W,f.composition(g.row_series(W),W));
      out.pred(H,W);
      return out;
    }
    if(W == 1 || g.w == 1) {
      Series out(H,1,f.composition(g.transpose_prefix(H,1).row_series(H),H));
      out.pred(H,W);
      return out;
    }
    if(W > H) return composition(f,g.transpose_prefix(H,W),W,H).transpose_prefix(W,H);
    return compose_rows(internal::rect_length(f.size()),1,[&](int i) {return std::span(&f[i],1);},g,H,W);
  }

  Series composition_y(const FPS& g) const {return composition_y(g,h,w);}
  Series composition_y(const FPS& g, int H, int W) const {
    Series out(H,W);
    if(out.empty() || empty()) return out;
    const internal::FPSCompositionPlan<FPS> plan(g,W);
    const int source_width = g.empty() || g[0] == T(0) ? std::min(w,W) : w;
    for(int i = 0; i < std::min(h,H); ++i) {
      const auto composed = plan.composition(row_series(i,source_width));
      std::copy(composed.begin(),composed.end(),out.row(i).begin());
    }
    return out;
  }
  Series composition_x(const FPS& g) const {return composition_x(g,h,w);}
  Series composition_x(const FPS& g, int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    const int source_height = g.empty() || g[0] == T(0) ? std::min(h,H) : h;
    return transpose_prefix(source_height,W).composition_y(g,W,H).transpose_prefix(W,H);
  }

  Series composition_x(const Series& g) const {return composition_x(g,h,w);}
  Series composition_x(const Series& g, int H, int W) const {
    if(W == 1 || g.w == 1) {
      const auto line = g.transpose_prefix(H,1);
      return composition_x(line.row_series(H),H,W);
    }
    return compose_rows(h,w,[&](int i) {return row(i);},g,H,W);
  }
  Series composition_y(const Series& g) const {return composition_y(g,h,w);}
  Series composition_y(const Series& g, int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    return transpose_prefix(H,w).composition_x(g.transpose_prefix(H,W),W,H).transpose_prefix(W,H);
  }

  Series compositional_inverse_x() const {return compositional_inverse_x(h,w);}
  Series compositional_inverse_x(int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    if(coeff(0,0) != T(0) || !is_unit(coeff(1,0))) throw std::invalid_argument("x reversion needs a zero constant and a unit x coefficient");
    if(W == 1) {
      auto line = transpose_prefix(std::max(H,2),1).row_series(std::max(H,2));
      return Series(H,1,line.compositional_inverse(H));
    }
    int order = 1;
    while(order < std::min(w,W) && (*this)(0,order) == T(0)) ++order;
    if(order == std::min(w,W)) order = W;
    const long long degree = (long long)H+(W-1)/order;
    const bool use_projection = H >= 64 && (order == W || h >= 32) && degree <= 2LL*H && degree <= std::numeric_limits<int>::max() &&
                                std::uint64_t(std::max<long long>(degree,W)) <= std::uint64_t(T::mod()) &&
                                (is_ntt_friendly_v<T> || internal::is_prime64_runtime(T::mod())) && Graeffe::fits(int(degree),W,int(degree));
    if(h <= 2 || order == W || use_projection) {
      auto unit_inverse = Series(1,W,row_series(1,W).inv(W));
      unit_inverse.shrink();
      if(h <= 2) {
        Series linear(2,std::min(w,W));
        for(int j = 0; j < linear.w; ++j) linear(0,j) = -(*this)(0,j);
        linear(1,0) = 1;
        return linear.mul_trunc(unit_inverse,H,W);
      }
      if(use_projection) return inverse_x_projected(H,W,int(degree),unit_inverse);
      if(order == W) {
        if(H == 1) return Series(H,W);
        Series g = unit_inverse.pre(1,W).shift_x(1);
        while(g.h < H) {
          const int k = g.h, next = k+std::min(k-1,H-k), count = next-k;
          // The chain rule gives F_x(g)*g_x = 1 mod X^(k-1).
          auto error = composition_x(g,next,W).rows_from(k);
          g.append_rows(error.mul_trunc(g.diff_x(),count,W),T(-1));
        }
        return g;
      }
    }
    Series g(T(0));
    const int source_rows = std::min<long long>(h,(long long)H+W), source_cols = std::min(w,W);
    const Series derivative = source_rows == h && source_cols == w ? diff_x() : pre(source_rows,source_cols).diff_x();
    const long long precision = (long long)H+W-1;
    // The x-axis substitution can move terms to the y-axis. Newton
    // doubles the total degree known to be correct inside the rectangle.
    for(long long known = 1; known < precision;) {
      const long long next = std::min(2*known,precision), count = next-known;
      const int nh = std::min<long long>(H,next), nw = std::min<long long>(W,next);
      const int dh = std::min<long long>(H,count), dw = std::min<long long>(W,count);
      Series error = -composition_x(g,nh,nw);
      if(nh > 1) error(1,0) += T(1);
      g += error.mul_trunc(derivative.composition_x(g,dh,dw).inv(dh,dw),nh,nw);
      known = next;
    }
    return g;
  }
  Series compositional_inverse_y() const {return compositional_inverse_y(h,w);}
  Series compositional_inverse_y(int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    return transpose_prefix(H,w).compositional_inverse_x(W,H).transpose_prefix(W,H);
  }

  Series shift_x(int k) const {
    const int H = internal::rect_length(std::max(0LL,(long long)h+k));
    Series out(H,w);
    if(!empty() && H > 0) {
      if(k >= 0) std::copy(values.begin(),values.end(),out.values.begin()+std::size_t(k)*w);
      else std::copy(values.begin()+std::size_t(h-H)*w,values.end(),out.values.begin());
    }
    return out;
  }
  Series shift_y(int k) const {
    const int W = internal::rect_length(std::max(0LL,(long long)w+k));
    Series out(h,W);
    if(!empty() && W > 0) for(int i = 0; i < h; ++i) {
      if(k >= 0) std::copy(row(i).begin(),row(i).end(),out.row(i).begin()+k);
      else std::copy_n(row(i).begin()+(w-W),W,out.row(i).begin());
    }
    return out;
  }
  Series diff_x() const {
    Series out(std::max(0,h-1),w);
    if(!out.empty()) for(int i = 1; i < h; ++i) for(int j = 0; j < w; ++j) out(i-1,j) = (*this)(i,j)*T(i);
    return out;
  }
  Series diff_y() const {
    Series out(h,std::max(0,w-1));
    if(!out.empty()) for(int i = 0; i < h; ++i) for(int j = 1; j < w; ++j) out(i,j-1) = (*this)(i,j)*T(j);
    return out;
  }
  Series integral_x() const {
    Series out(internal::rect_length((long long)h+1),w);
    if(!empty()) for(int i = 0; i < h; ++i) {
      const T inverse = factorials.mint_inv(i+1);
      for(int j = 0; j < w; ++j) out(i+1,j) = (*this)(i,j)*inverse;
    }
    return out;
  }
  Series integral_y() const {
    Series out(h,internal::rect_length((long long)w+1));
    if(empty()) return out;
    std::vector<T> inverse(w);
    for(int j = 0; j < w; ++j) inverse[j] = factorials.mint_inv(j+1);
    for(int i = 0; i < h; ++i) for(int j = 0; j < w; ++j) out(i,j+1) = (*this)(i,j)*inverse[j];
    return out;
  }

  Series inv() const {return inv(h,w);}
  Series inv(int H, int W) const {
    assert(H <= 0 || W <= 0 || coeff(0,0) != T(0));
    if constexpr (is_ntt_friendly_v<T>) {
      constexpr int limit = 1 << NTTEngine<T>::rank2;
      if(2 <= H && H <= 8 && W >= 128 && 2LL*W-1 <= limit) return inv_few_rows(H,W);
      if(2 <= W && W <= 8 && H >= 128 && 2LL*H-1 <= limit) return transpose_prefix(H,W).inv_few_rows(W,H).transpose_prefix(W,H);
    }
    return oriented<&Series::inv_ordered>(H,W);
  }
  Series log() const {return log(h,w);}
  Series log(int H, int W) const {
    assert(H <= 0 || W <= 0 || coeff(0,0) == T(1));
    return oriented<&Series::log_ordered>(H,W);
  }
  Series exp() const {return exp(h,w);}
  Series exp(int H, int W) const {
    assert(H <= 0 || W <= 0 || coeff(0,0) == T(0));
    if(empty()) return constant_at(T(1),H,W);
    return oriented<&Series::exp_ordered>(H,W);
  }
  Series sqrt() const {return sqrt(h,w);}
  Series sqrt(int H, int W) const {
    assert(H <= 0 || W <= 0 || coeff(0,0) == T(1));
    return oriented<&Series::sqrt_ordered>(H,W);
  }
  std::optional<Series> sqrt_general() const {return sqrt_general(h,w);}
  std::optional<Series> sqrt_general(int H, int W) const {
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    const T constant = coeff(0,0);
    if(constant == T(0) || T::mod() <= 2 || (!is_ntt_friendly_v<T> && !internal::is_prime64_runtime(T::mod()))) {
      throw std::invalid_argument("general square root needs a nonzero constant modulo an odd prime");
    }
    const T root = soryuusi::mod_sqrt(constant);
    if(root*root != constant) return std::nullopt;
    if(constant == T(1) && root == T(1)) return sqrt(H,W);
    return (pre(std::min(h,H),std::min(w,W))/constant).sqrt(H,W)*root;
  }

  static T Bostan_Mori(Series p, Series q, long long i, long long j) {
    if(i < 0 || j < 0 || !is_unit(q.coeff(0,0))) throw std::invalid_argument("Bostan-Mori needs nonnegative indices and a unit denominator constant");
    if(p.empty()) return T(0);
    p.pred(i < p.h ? int(i)+1 : p.h,j < p.w ? int(j)+1 : p.w).shrink();
    q.pred(i < q.h ? int(i)+1 : q.h,j < q.w ? int(j)+1 : q.w).shrink();
    if(p.empty()) return T(0);
    if(q.h != 1 && (q.w == 1 || i < j)) {
      p = p.transpose_prefix(p.h,p.w);
      q = q.transpose_prefix(q.h,q.w);
      std::swap(i,j);
    }
    if(q.h == 1) {
      if(i >= p.h) return T(0);
      return FPS::Bostan_Mori(p.row_series(int(i),p.w),q.row_series(q.w),j);
    }
    while(i) {
      Series reflected = q;
      for(int k = 1; k < q.h; k += 2) for(T& x : reflected.row(k)) x = -x;
      const int ph = product_length(p.h,q.h,i), pw = product_length(p.w,q.w,j);
      const int qh = product_length(q.h,q.h,i), qw = product_length(q.w,q.w,j);
      p = p.mul_trunc(reflected,ph,pw).stride_rows(i&1);
      if(p.empty()) return T(0);
      q = q.mul_trunc(reflected,qh,qw).stride_rows(0);
      i >>= 1;
    }
    return FPS::Bostan_Mori(p.row_series(p.w),q.row_series(q.w),j);
  }

  Series pow(long long k) const {return pow(k,h,w);}
  Series pow(long long k, int H, int W) const {
    assert(k >= 0);
    if(!internal::rect_area<T>(H,W)) return Series(H,W);
    if(k == 0) return constant_at(T(1),H,W);
    if(k == 1) return pre(H,W);
    Series base = pre(std::min(h,H),std::min(w,W));
    if(base.empty()) return Series(H,W);
    if(k == 2) return base.mul_trunc(base,H,W);

    int x = base.h, y = base.w;
    long long order = (long long)base.h+base.w-1;
    for(int i = 0; i < base.h; ++i) for(int j = 0; j < base.w; ++j) if(base(i,j) != T(0)) {
      x = std::min(x,i);
      y = std::min(y,j);
      order = std::min(order,(long long)i+j);
    }
    if(x == base.h || x > (H-1)/k || y > (W-1)/k || order > ((long long)H+W-2)/k) return Series(H,W);
    const int sx = int(x*k), sy = int(y*k), nh = H-sx, nw = W-sy;
    if(x) base = base.rows_from(x);
    if(y) base = base.shift_y(-y);

    const T c = base(0,0);
    const std::uint64_t modulus = T::mod();
    bool fast = c != T(0) && std::gcd(std::uint64_t(c.val()),modulus) == 1;
    const int limit = std::max(nh,nw);
    if(std::uint64_t(limit) > modulus) fast = false;
    if constexpr (!is_ntt_friendly_v<T>) {
      if(fast && !internal::is_prime64_runtime(modulus)) for(int i = 2; fast && i < limit; ++i) fast = std::gcd(std::uint64_t(i),modulus) == 1;
    }
    Series result;
    if(fast) {
      base /= c;
      result = (base.log(nh,nw)*T(k)).exp(nh,nw)*c.pow(k);
    } else {
      auto multiply = [nh,nw](const Series& a, const Series& b) {
        const int rows = std::min<long long>(nh,(long long)a.h+b.h-1), cols = std::min<long long>(nw,(long long)a.w+b.w-1);
        return a.mul_trunc(b,rows,cols);
      };
      result = Series(T(1));
      for(; k; k >>= 1) {
        if(k&1) result = multiply(result,base);
        if(k > 1) base = multiply(base,base);
      }
    }
    Series out(H,W);
    for(int i = 0; i < result.h; ++i) std::copy(result.row(i).begin(),result.row(i).end(),out.row(i+sx).begin()+sy);
    return out;
  }
};

}  // namespace soryuusi
