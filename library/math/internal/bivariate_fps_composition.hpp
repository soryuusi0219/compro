// https://github.com/soryuusi0219/compro/blob/main/library/math/internal/bivariate_fps_composition.hpp
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#include "../convolution.hpp"
#include "../convolution2d.hpp"
#include "../ntt.hpp"
#include "internal_bit.hpp"
#include "internal_math.hpp"
#include "modint_traits.hpp"

namespace soryuusi::internal {

// Coefficient bands of P(Z,Y)/(1-Z*g(X,Y)), following Kinoshita–Li.
// Outside the packed products, (z,x) is stored in row z*nx+x and Y in the columns.
template<class T, class Series>
class BivariateGraeffe {
  int width, orders;

  struct Layer {
    int nx, nz, nn, qz;
    std::size_t cache;
    int yw, xstride;

    std::size_t offset(int z, int x, int y) const {return (std::size_t(z)*yw+y)*xstride+x;}
  };

  static int half(int n) {return n/2+n%2;}

  Layer layer(const Series& q, int nx, std::size_t cache) const {
    const int nz = q.height()/nx;
    return {nx,nz,half(nx),int(std::min<long long>(orders,2LL*nz-1)),cache,0,0};
  }

  Series denominator(const Series& g, int nx) const {
    Series q(2*nx,std::min(width,g.width()));
    q(0,0) = 1;
    for(int i = 0; i < g.height(); ++i) for(int j = 0; j < q.width(); ++j) q(nx+i,j) = -g(i,j);
    return q;
  }

  static int packed_rows(int nz, int nx, int stride) {return (nz-1)*stride+nx;}

  static Series pack(const Series& a, int nx, int stride, int step = 1, bool reflect = false) {
    const int nz = a.height()/nx;
    Series out(packed_rows(nz,(nx-1)*step+1,stride),a.width());
    for(int z = 0; z < nz; ++z) for(int x = 0; x < nx; ++x) {
      auto src = a.row(z*nx+x);
      auto dest = out.row(z*stride+x*step);
      if(reflect && (x&1)) for(int y = 0; y < a.width(); ++y) dest[y] = -src[y];
      else std::copy(src.begin(),src.end(),dest.begin());
    }
    return out;
  }

  static Series unpack_even(const Series& a, int nx, int nz, int stride) {
    Series out(nx*nz,a.width());
    for(int z = 0; z < nz; ++z) for(int x = 0; x < nx; ++x) {
      auto line = a.row(z*stride+2*x);
      std::copy(line.begin(),line.end(),out.row(z*nx+x).begin());
    }
    return out;
  }

  template<class Mint>
  static std::vector<Mint> spectrum(const Series& a, const Layer& l, int size, int nx, int nz, int step = 1) {
    std::vector<Mint> result(size/step);
    for(int z = 0; z < nz; ++z) for(int x = 0; x < nx; ++x) {
      auto src = a.row(z*nx+x);
      for(int y = 0; y < a.width(); ++y) {
        if constexpr (std::is_same_v<Mint,T>) result[l.offset(z,step*x,y)/step] = src[y];
        else result[l.offset(z,step*x,y)/step] = Mint(src[y].val());
      }
    }
    NTTEngine<Mint>::ntt(result);
    return result;
  }

  template<class Mint>
  static std::vector<Mint> double_denominator(const std::vector<Mint>& q) {
    const int n = q.size()/2;
    std::vector<Mint> product(n);
    // Adjacent slots evaluate at opposite roots. The product is even,
    // so its coefficients come from a half-length inverse.
    for(int i = 0; i < n; ++i) product[i] = q[2*i]*q[2*i+1];
    NTTEngine<Mint>::intt(product);
    return product;
  }

  template<class Mint>
  static std::vector<Mint> multiply_reflected(const Series& p, const std::vector<Mint>& q, const Layer& l, int nx, int nz, int step) {
    const int size = q.size();
    auto product = spectrum<Mint>(p,l,size,nx,nz,step);
    if(step == 2) {
      product.resize(size);
      for(int i = size/2; i-- > 0;) {
        const Mint value = product[i];
        product[2*i] = value*q[2*i+1];
        product[2*i+1] = value*q[2*i];
      }
    } else {
      for(int i = 0; i < size; ++i) product[i] *= q[i^1];
    }
    NTTEngine<Mint>::intt_unnormalized(product);
    return product;
  }

  template<class Read>
  static Series reduced(const Layer& l, int w, Read coefficient) {
    Series next(l.nn*l.qz,w);
    for(int z = 0; z < l.qz; ++z) for(int x = 0; x < l.nn; ++x) {
      auto dest = next.row(z*l.nn+x);
      for(int y = 0; y < w; ++y) dest[y] = coefficient(l.offset(z,2*x,y)/2);
    }
    return next;
  }

  template<class Down, class Up>
  Series with_layer(const Series& q, Layer l, int input_x, int input_z, int input_step, int first, int count, Down down, Up up) const {
    const int down_width = std::min(width,2*q.width()-1);
    l.xstride = 2*l.nx;
    l.yw = width+q.width()-1;
    const auto q_last = l.offset(l.nz-1,l.nx-1,q.width()-1);
    const auto input_last = l.offset(input_z-1,(input_x-1)*input_step,width-1);
    const auto first_index = l.offset(first,0,0);
    const auto last_index = l.offset(first+count-1,l.nx-1,width-1);
    // Any wraparound in the second product falls below the requested band.
    const auto need = std::max({2*q_last+1,input_last+1,last_index+1,q_last+input_last+1-first_index});
    if constexpr (is_ntt_friendly_v<T>) {
      using NTT = NTTEngine<T>;
      if(256 <= need && need <= (1U<<NTT::rank2)) {
        const int size = soryuusi::bit_ceil(static_cast<unsigned>(need));
        if(std::size_t(size)+l.cache <= (1U<<23)) {
          auto qf = spectrum<T>(q,l,size,l.nx,l.nz);
          auto next = [&] {
            const auto product = double_denominator(qf);
            return reduced(l,down_width,[&](std::size_t i) {return product[i];});
          }();
          const auto input = down(std::move(next),l.cache+size);
          const auto product = multiply_reflected(input,qf,l,input_x,input_z,input_step);
          const T scale = NTT::inverse_size(size);
          return up([&](int z, int x, int y) {return product[l.offset(z,x,y)]*scale;},width);
        }
      }
    } else if(512 <= need && need <= (1U<<24)) {
      const int size = soryuusi::bit_ceil(static_cast<unsigned>(need));
      if(std::size_t(size)*3+l.cache <= (1U<<23)) {
        constexpr std::uint64_t p0 = 167772161, p1 = 469762049, p2 = 754974721, p01 = p0*p1;
        constexpr auto inv0 = inv_gcd(p0,p1).second, inv01 = inv_gcd(p01,p2).second;
        const std::uint64_t mod = T::mod(), reduced_p01 = p01%mod;
        const T capacity = T::raw(__uint128_t(p01)*p2%mod);
        // Reflection introduces negative integer coefficients. Lift from the
        // centered CRT interval; fits() bounds twice the magnitude.
        auto restore = [&](std::uint64_t a, std::uint64_t b, std::uint64_t c) {
          const std::uint64_t lo = a+(b+p1-a)*inv0%p1*p0, hi = (c+p2-lo%p2)*inv01%p2;
          const std::uint64_t value = mod <= UINT32_MAX ? (lo+hi*reduced_p01)%mod : (lo+__uint128_t(hi)*reduced_p01)%mod;
          return T::raw(value)-(hi > p2/2 || (hi == p2/2 && lo > p01/2) ? capacity : T(0));
        };
        using M0 = convolution_mint<p0>;
        using M1 = convolution_mint<p1>;
        using M2 = convolution_mint<p2>;
        const auto f0 = spectrum<M0>(q,l,size,l.nx,l.nz);
        const auto f1 = spectrum<M1>(q,l,size,l.nx,l.nz);
        const auto f2 = spectrum<M2>(q,l,size,l.nx,l.nz);
        auto next = [&] {
          const auto a = double_denominator(f0);
          const auto b = double_denominator(f1);
          const auto c = double_denominator(f2);
          return reduced(l,down_width,[&](std::size_t i) {return restore(a[i].val(),b[i].val(),c[i].val());});
        }();
        const auto input = down(std::move(next),l.cache+std::size_t(size)*3);
        const auto a = multiply_reflected(input,f0,l,input_x,input_z,input_step);
        const auto b = multiply_reflected(input,f1,l,input_x,input_z,input_step);
        const auto c = multiply_reflected(input,f2,l,input_x,input_z,input_step);
        const M0 s0 = NTTEngine<M0>::inverse_size(size);
        const M1 s1 = NTTEngine<M1>::inverse_size(size);
        const M2 s2 = NTTEngine<M2>::inverse_size(size);
        return up([&](int z, int x, int y) {
          const auto i = l.offset(z,x,y);
          return restore((a[i]*s0).val(),(b[i]*s1).val(),(c[i]*s2).val());
        },width);
      }
    }
    const int stride = 2*l.nx-1;
    auto reflected = pack(q,l.nx,stride,1,true);
    Series next;
    {
      auto direct = pack(q,l.nx,stride);
      const auto squared = direct.mul_trunc(reflected,packed_rows(l.qz,l.nx,stride),down_width);
      next = unpack_even(squared,l.nn,l.qz,stride);
    }
    auto input = pack(down(std::move(next),l.cache),input_x,stride,input_step);
    const int out_width = std::min(width,input.width()+q.width()-1);
    const auto product = input.mul_trunc(reflected,packed_rows(first+count,l.nx,stride),out_width);
    return up([&](int z, int x, int y) {return product(z*stride+x,y);},out_width);
  }

  Series compose(const Series& p, Series q, int nx, int first, bool zero, std::size_t cache) const {
    const int count = orders-first;
    if(nx == 1) {
      if(zero) return p.shift_x(-first);
      return p.mul_trunc(q.inv(orders,width),orders,width).shift_x(-first);
    }
    const Layer l = layer(q,nx,cache);
    const int start = std::min(first,l.nz-1), child_first = first-start;
    auto down = [&](Series next, std::size_t reserved) {return compose(p,std::move(next),l.nn,child_first,zero,reserved);};
    auto up = [&](auto coefficient, int w) {
      Series out(nx*count,w);
      for(int z = 0; z < count; ++z) for(int x = 0; x < nx; ++x) {
        auto dest = out.row(z*nx+x);
        for(int y = 0; y < w; ++y) dest[y] = coefficient(z+start,x,y);
      }
      return out;
    };
    return with_layer(q,l,l.nn,orders-child_first,2,start,count,down,up);
  }

public:
  BivariateGraeffe(int W, int m) : width(W), orders(m) {}

  static bool fits(int H, int W, int m) {
    // Packed row indices use int. Large target moduli need an exact CRT lift.
    const auto terms = __uint128_t(8)*std::max(H,m)*W;
    return H <= std::numeric_limits<int>::max()/16 && W <= std::numeric_limits<int>::max()/8 && m <= std::numeric_limits<int>::max()/4 &&
           terms <= std::numeric_limits<std::size_t>::max()/2 && (is_ntt_friendly_v<T> || rect_crt_fits<T>(static_cast<std::size_t>(terms)));
  }

  template<class GetRow>
  Series composition(int H, int cols, GetRow get_row, const Series& g) const {
    Series p(orders,cols);
    for(int i = 0; i < orders; ++i) std::copy_n(get_row(i).begin(),cols,p.row(orders-1-i).begin());
    const auto constant = g.row(0);
    const bool zero = std::all_of(constant.begin(),constant.end(),[](T c) {return c == T(0);});
    auto out = compose(p,denominator(g,H),H,orders-1,zero,0);
    out.pred(H,width);
    return out;
  }

  // Returns [X^(H-1)] g^i for 0 <= i < orders. Here g(0,Y) is zero.
  Series project(int H, const Series& g) const {
    Series p(H,1), q = denominator(g,H);
    p(0,0) = 1;
    for(int nx = H; nx > 1;) {
      const Layer l = layer(q,nx,0);
      const int input_z = p.height()/nx, nz = std::min(orders,input_z+l.nz-1), parity = (nx-1)&1;
      Series next_q;
      auto down = [&](Series next, std::size_t) {
        next_q = std::move(next);
        return std::move(p);
      };
      auto up = [&](auto coefficient, int w) {
        Series out(l.nn*nz,w);
        for(int z = 0; z < nz; ++z) for(int x = 0; x < l.nn; ++x) {
          auto dest = out.row(z*l.nn+x);
          for(int y = 0; y < w; ++y) dest[y] = coefficient(z,2*x+parity,y);
        }
        return out;
      };
      p = with_layer(q,l,nx,input_z,1,0,nz,down,up);
      q = std::move(next_q);
      nx = l.nn;
    }
    p.pred(orders,width);
    return p;
  }
};

}  // namespace soryuusi::internal
