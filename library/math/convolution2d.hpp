// https://github.com/soryuusi0219/compro/blob/main/library/math/convolution2d.hpp
#pragma once
#include <algorithm>
#include <cstddef>
#include <limits>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

#include "convolution.hpp"
#include "convolution_mod.hpp"
#include "internal/internal_bit.hpp"
#include "internal/modint_traits.hpp"
#include "ntt.hpp"

namespace soryuusi::internal {

template<class T>
std::size_t rect_area(int h, int w) {
  if(h < 0 || w < 0) throw std::invalid_argument("negative rectangle dimension");
  if(w && std::size_t(h) > std::vector<T>().max_size()/std::size_t(w)) throw std::length_error("rectangle too large");
  return std::size_t(h)*w;
}

inline int rect_length(long long n) {
  if(n > std::numeric_limits<int>::max()) throw std::length_error("rectangle dimension too large");
  return static_cast<int>(n);
}

template<class T>
struct RectCoefficients {
  std::span<const T> data;
  int h, w, stride;

  const T* row(int i) const {return data.data()+std::size_t(i)*stride;}
  bool empty() const {return h == 0 || w == 0;}
  void clip(int H, int W) {
    h = std::min(h,H);
    w = std::min(w,W);
  }
};

template<class T>
RectCoefficients<T> rect_coefficients(std::span<const T> a, int h, int w) {
  if(a.size() != rect_area<T>(h,w)) throw std::invalid_argument("coefficient count differs from rectangle area");
  return {a,h,w,w};
}

template<class T>
void rect_transpose(const std::vector<T>& src, std::vector<T>& dst, int h, int w) {
  constexpr int block = 32;
  for(int i = 0; i < h; i += std::min(block,h-i)) {
    for(int j = 0; j < w; j += std::min(block,w-j)) {
      const int ni = i+std::min(block,h-i), nj = j+std::min(block,w-j);
      for(int x = i; x < ni; ++x) for(int y = j; y < nj; ++y) dst[std::size_t(y)*h+x] = src[std::size_t(x)*w+y];
    }
  }
}

template<class T>
std::vector<T> rect_product_direct(RectCoefficients<T> a, RectCoefficients<T> b, int h, int w) {
  std::vector<T> c(rect_area<T>(h,w));
  for(int i = 0; i < a.h; ++i) for(int j = 0; j < a.w; ++j) {
    const T value = a.row(i)[j];
    if(value == T(0)) continue;
    const int rows = std::min(b.h,h-i), cols = std::min(b.w,w-j);
    for(int k = 0; k < rows; ++k) {
      T* row = c.data()+std::size_t(i+k)*w+j;
      const T* rhs = b.row(k);
      for(int l = 0; l < cols; ++l) row[l] += value*rhs[l];
    }
  }
  return c;
}

template<class T>
bool rect_same_input(RectCoefficients<T> a, RectCoefficients<T> b) {
  return a.data.data() == b.data.data() && a.h == b.h && a.w == b.w && a.stride == b.stride;
}

template<class T>
std::vector<T> rect_unpack(const std::vector<T>& v, int stride, int h, int w, int rows, int cols) {
  std::vector<T> result(rect_area<T>(h,w));
  for(int i = 0; i < rows; ++i) std::copy_n(v.data()+std::size_t(i)*stride,cols,result.data()+std::size_t(i)*w);
  return result;
}

template<class T>
bool rect_crt_fits(std::size_t terms) {
  constexpr __uint128_t capacity = __uint128_t(167772161)*469762049*754974721;
  const auto bound = T::mod()-1;
  return bound == 0 || terms <= (capacity-1)/bound/bound;
}

template<class T>
std::vector<T> rect_product_packed(RectCoefficients<T> a, RectCoefficients<T> b, int h, int w) {
  const long long rows = (long long)a.h+b.h-1, stride = (long long)a.w+b.w-1;
  if(rows > std::numeric_limits<int>::max()/stride) return rect_product_direct(a,b,h,w);
  if constexpr (!is_ntt_friendly_v<T>) {
    const std::size_t terms = std::size_t(std::min(a.h,b.h))*std::min(a.w,b.w);
    if(!rect_crt_fits<T>(terms)) return rect_product_direct(a,b,h,w);
  }
  auto pack = [&](RectCoefficients<T> x) {
    std::vector<T> out(std::size_t(x.h-1)*stride+x.w);
    for(int i = 0; i < x.h; ++i) std::copy_n(x.row(i),x.w,out.data()+std::size_t(i)*stride);
    return out;
  };
  auto left = pack(a);
  std::vector<T> product;
  if constexpr (is_ntt_friendly_v<T>) {
    if(rect_same_input(a,b)) product = soryuusi::convolution_square(std::move(left));
    else product = soryuusi::convolution(std::move(left),pack(b));
  } else {
    if(rect_same_input(a,b)) product = soryuusi::convolution_mod(left,left);
    else product = soryuusi::convolution_mod(left,pack(b));
  }
  if(h == rows && w == stride) return product;
  return rect_unpack(product,static_cast<int>(stride),h,w,std::min(h,static_cast<int>(rows)),std::min(w,static_cast<int>(stride)));
}

template<class T>
void rect_ntt_rows(std::vector<T>& buf, int rows, int width, bool inverse = false) {
  if(width == 1) return;
  using NTT = NTTEngine<T>;
  auto row = buf.begin();
  for(int i = 0; i < rows; ++i, row += width) {
    if(inverse) NTT::intt_unnormalized(row,row+width);
    else NTT::ntt(row,row+width);
  }
}

template<class T>
std::vector<T> rect_product_ntt(RectCoefficients<T> a, RectCoefficients<T> b, int h, int w, int ph, int pw) {
  const auto area = rect_area<T>(ph,pw);
  std::vector<T> scratch(area);
  auto transform = [&](RectCoefficients<T> x) {
    std::vector<T> buf(area);
    for(int i = 0; i < x.h; ++i) std::copy_n(x.row(i),x.w,buf.data()+std::size_t(i)*pw);
    rect_ntt_rows(buf,ph,pw);
    rect_transpose(buf,scratch,ph,pw);
    rect_ntt_rows(scratch,pw,ph);
    buf.swap(scratch);
    return buf;
  };
  auto first = transform(a);
  if(rect_same_input(a,b)) {
    for(auto& x : first) x *= x;
  } else {
    auto second = transform(b);
    for(std::size_t i = 0; i < area; ++i) first[i] *= second[i];
  }
  rect_ntt_rows(first,pw,ph,true);
  rect_transpose(first,scratch,pw,ph);
  rect_ntt_rows(scratch,ph,pw,true);
  const T scale = NTTEngine<T>::inverse_size(ph)*NTTEngine<T>::inverse_size(pw);
  const int rows = std::min<long long>(h,(long long)a.h+b.h-1), cols = std::min<long long>(w,(long long)a.w+b.w-1);
  std::vector<T> result(rect_area<T>(h,w));
  for(int i = 0; i < rows; ++i) for(int j = 0; j < cols; ++j) result[std::size_t(i)*w+j] = scratch[std::size_t(i)*pw+j]*scale;
  return result;
}

template<class T>
std::vector<T> rect_product(RectCoefficients<T> a, RectCoefficients<T> b, int h, int w) {
  const auto area = rect_area<T>(h,w);
  a.clip(h,w);
  b.clip(h,w);
  if(a.empty() || b.empty()) return std::vector<T>(area);
  const auto left = std::size_t(a.h)*a.w, right = std::size_t(b.h)*b.w;
  if(left > right) std::swap(a,b);
  const auto small = std::min(left,right), large = std::max(left,right);
  if(small <= 4 || small <= 4096/large) return rect_product_direct(a,b,h,w);
  if constexpr (is_ntt_friendly_v<T>) {
    const long long rows = (long long)a.h+b.h-1, cols = (long long)a.w+b.w-1;
    constexpr int limit = 1 << NTTEngine<T>::rank2;
    if(rows <= limit && cols <= limit && static_cast<__uint128_t>(rows)*cols > limit) {
      const int ph = soryuusi::bit_ceil(static_cast<unsigned>(rows)), pw = soryuusi::bit_ceil(static_cast<unsigned>(cols));
      return rect_product_ntt(a,b,h,w,ph,pw);
    }
  }
  return rect_product_packed(a,b,h,w);
}

}  // namespace soryuusi::internal

namespace soryuusi {

template<class T>
std::vector<T> convolution2d(std::span<const T> a, int ha, int wa, std::span<const T> b, int hb, int wb) {
  const auto left = internal::rect_coefficients(a,ha,wa), right = internal::rect_coefficients(b,hb,wb);
  if(left.empty() || right.empty()) return {};
  return internal::rect_product(left,right,internal::rect_length((long long)ha+hb-1),internal::rect_length((long long)wa+wb-1));
}

template<class T>
std::vector<T> convolution2d_truncated(std::span<const T> a, int ha, int wa, std::span<const T> b, int hb, int wb, int H, int W) {
  return internal::rect_product(internal::rect_coefficients(a,ha,wa),internal::rect_coefficients(b,hb,wb),H,W);
}

}  // namespace soryuusi
