// https://github.com/soryuusi0219/compro/blob/main/library/data_structure/wavelet.hpp
#pragma once
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#include "static_bit_vector.hpp"
#include "internal/wavelet_partition.hpp"

namespace soryuusi {

using namespace std;

template<class T, int B = 31>
struct Wavelet{
  static_assert(B > 0 && (!std::numeric_limits<T>::is_integer || B <= std::numeric_limits<T>::digits));
  private:
    int n;
    int z[B];
    StaticBitVector data[B];
  public:
    Wavelet(vector<T> v) : n(v.size()){
      internal::WaveletPartition<T> partition(v);
      for(int k = B-1; k >= 0; --k) z[k] = partition.split(v,k,data[k],[](int){});
    }

    T get(int i) const {
      std::conditional_t<std::is_same_v<T,bool>,unsigned,T> res = 0;
      for(int k = B-1; k >= 0; k--){
        res <<= 1;
        int i0 = data[k].rank0(i);
        if(data[k].get(i)) res++, i += z[k] - i0;
        else i = i0;
      }
      return res;
    }

    int rank(int l, int r, T x) const {
      if(internal::wavelet_negative(x)) return 0;
      if(internal::wavelet_above_width<B>(x)) return 0;
      for(int k = B-1; k >= 0 && l < r; k--){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return r-l;
    }

    T range_kth(int l, int r, int x) const {
      std::conditional_t<std::is_same_v<T,bool>,unsigned,T> res = 0;
      for(int k = B-1; k >= 0; k--){
        res <<= 1;
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if(x >= r0 - l0) res++, x -= r0 - l0, l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return res;
    }

    int count_lt(int l, int r, T x) const {
      if constexpr(std::numeric_limits<T>::is_integer) {
        if(x <= 0) return 0;
        if(internal::wavelet_above_width<B>(x)) return r-l;
      }
      int res = 0;
      for(int k = B-1; k >= 0 && l < r; k--){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) res += r0 - l0, l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return res;
    }

    int count_interval(int l, int r, T xl, T xu) const {return count_lt(l,r,xu) - count_lt(l,r,xl);}

    // min v[i] s.t. v[i] >= x
    T next(int l, int r, T x, T default_value = -1) const {
      int cnt = count_lt(l,r,x);
      return cnt == r-l ? default_value : range_kth(l,r,cnt);
    }
    
    // max v[i] s.t. v[i] < x
    T prev(int l, int r, T x, T default_value = -1) const {
      int cnt = count_lt(l,r,x);
      return cnt == 0 ? default_value : range_kth(l,r,cnt-1);
    }
};

}  // namespace soryuusi
