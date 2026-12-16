// https://github.com/soryuusi0219/compro/blob/main/library/data_structure/wavelet_segtree.hpp
#pragma once
#include <cassert>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#include "segtree.hpp"
#include "static_bit_vector.hpp"
#include "internal/wavelet_partition.hpp"

namespace soryuusi {

using namespace std;

template<class T, class U, auto op, auto e, int B = 31>
struct Wavelet_Segtree{
  static_assert(B > 0 && (!std::numeric_limits<T>::is_integer || B <= std::numeric_limits<T>::digits));
  static_assert(is_invocable_r_v<U, decltype(op), U, U>, "op must be callable with (U, U) and return a value convertible to U");
  static_assert(is_invocable_r_v<U, decltype(e)>, "e must be callable with no arguments and return a value convertible to U");

  private:
    int n;
    int z[B];
    int aggregate[B];
    StaticBitVector data[B];
    Segtree<U,op,e> seg[B];
  public:
    Wavelet_Segtree(vector<T> v, vector<U> w) : n(v.size()) {
      assert(v.size() == w.size());
      internal::WaveletPartition<T> partition(v);
      vector<U> next_weights;
      next_weights.reserve(n);
      int slot = -1;
      for(int k = B-1; k >= 0; --k) {
        next_weights.clear();
        z[k] = partition.split(v,k,data[k],[&](int i){ next_weights.push_back(w[i]); });
        if(z[k] != 0 && z[k] != n) {
          w.swap(next_weights);
          slot = k;
        }
        if(slot < 0) slot = k;
        if(slot == k) seg[k] = Segtree<U,op,e>(w);
        aggregate[k] = slot;
      }
    }

    pair<T,U> get(int i){
      T res = 0;
      for(int k = B-1; k >= 0; --k){
        res <<= 1;
        int i0 = data[k].rank0(i);
        if(data[k].get(i)) res++, i += z[k] - i0;
        else i = i0;
      }
      return {res, seg[aggregate[0]].get(i)};
    }
    
    void set(int i, U x){
      for(int k = B-1; k >= 0; --k){
        if(aggregate[k] != k) continue;
        int i0 = data[k].rank0(i);
        if(data[k].get(i)) i += z[k] - i0;
        else i = i0;
        seg[k].set(i,x);
      }
    }

    int rank(int l, int r, T x) const {
      if constexpr(std::is_signed_v<T>) if(x < 0) return 0;
      if constexpr(std::is_integral_v<T> && B < std::numeric_limits<T>::digits) {
        if(x >> B) return 0;
      }
      for(int k = B-1; k >= 0 && l < r; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return r-l;
    }

    U prod_with_val(int l, int r, T x) const {
      if constexpr(std::is_signed_v<T>) if(x < 0) return e();
      if constexpr(std::is_integral_v<T> && B < std::numeric_limits<T>::digits) {
        if(x >> B) return e();
      }
      for(int k = B-1; k >= 0 && l < r; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return seg[aggregate[0]].prod(l,r);
    }

    T range_kth(int l, int r, int x) const {
      T res = 0;
      for(int k = B-1; k >= 0; --k){
        res <<= 1;
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if(x >= r0 - l0) res++, x -= r0 - l0, l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return res;
    }

    int count_lt(int l, int r, T x) const {
      if constexpr(std::is_integral_v<T>) {
        if(x <= 0) return 0;
        if constexpr(B < std::numeric_limits<T>::digits) {
          if(x >> B) return r-l;
        }
      }
      int res = 0;
      for(int k = B-1; k >= 0 && l < r; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) res += r0 - l0, l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return res;
    }

    U prod_lt(int l, int r, T x) const {
      if constexpr(std::is_integral_v<T>) {
        if(x <= 0) return e();
        if constexpr(B < std::numeric_limits<T>::digits) {
          if(x >> B) return prod_geq(l,r,0);
        }
      }
      U res = e();
      for(int k = B-1; k >= 0; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) res = op(res,seg[aggregate[k]].prod(l0,r0)), l += z[k] - l0, r += z[k] - r0;
        else l = l0, r = r0;
      }
      return res;
    }

    U prod_geq(int l, int r, T x) const {
      if constexpr(std::is_signed_v<T>) if(x < 0) x = 0;
      if constexpr(std::is_integral_v<T> && B < std::numeric_limits<T>::digits) {
        if(x >> B) return e();
      }
      U res = e();
      for(int k = B-1; k >= 0; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if((x >> k) & 1) l += z[k] - l0, r += z[k] - r0;
        else res = op(res,seg[aggregate[k]].prod(l + z[k] - l0, r + z[k] - r0)), l = l0, r = r0;
      }
      return op(res,seg[aggregate[0]].prod(l,r));
    }

    int count_interval(int l, int r, T xl, T xu) const {return count_lt(l,r,xu) - count_lt(l,r,xl);}
    U prod_interval(int l, int r, T xl, T xu) const {
      if constexpr(std::is_integral_v<T>) {
        if constexpr(std::is_signed_v<T>) if(xl < 0) xl = 0;
        if(xl >= xu) return e();
        if constexpr(B < std::numeric_limits<T>::digits) {
          if(xu >> B) return prod_geq(l,r,xl);
        }
      } else if(xl == xu) return e();
      U res = e();
      int k = B-1;
      for(; k >= 0; --k){
        int l0 = data[k].rank0(l), r0 = data[k].rank0(r);
        if(((xl^xu) >> k) & 1){
          l += z[k] - l0, r += z[k] - r0;
          for(--k; k >= 0; --k){
            int l1 = data[k].rank0(l0), r1 = data[k].rank0(r0);
            if((xl >> k) & 1) l0 += z[k] - l1, r0 += z[k] - r1;
            else res = op(res,seg[aggregate[k]].prod(l0 + z[k] - l1, r0 + z[k] - r1)), l0 = l1, r0 = r1;
            int l2 = data[k].rank0(l), r2 = data[k].rank0(r);
            if((xu >> k) & 1) res = op(res,seg[aggregate[k]].prod(l2,r2)), l += z[k] - l2, r += z[k] - r2;
            else l = l2, r = r2;
          }
          return op(res,seg[aggregate[0]].prod(l0,r0));
        }else{
          if((xl >> k) & 1) l += z[k] - l0, r += z[k] - r0;
          else l = l0, r = r0;
        }
      }
      return e();
    }
    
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
