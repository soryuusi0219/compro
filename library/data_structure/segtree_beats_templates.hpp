// https://github.com/soryuusi0219/compro/blob/main/library/data_structure/segtree_beats_templates.hpp
#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <vector>

#include "segtree_beats.hpp"

namespace soryuusi {

namespace internal {

  // A composed action can shift an old child outside T before clamping it.
  template<class T>
  using beats_wide_value = std::conditional_t<std::numeric_limits<T>::is_integer && sizeof(T) < sizeof(std::int64_t),std::int64_t,std::conditional_t<std::numeric_limits<T>::is_integer && sizeof(T) == sizeof(std::int64_t),__int128_t,T>>;

  template<class Sum>
  using beats_wide_sum = std::conditional_t<std::numeric_limits<Sum>::is_integer && sizeof(Sum) <= sizeof(std::int64_t),__int128_t,Sum>;

  template<class T>
  T beats_bound(beats_wide_value<T> value){
    using W = beats_wide_value<T>;
    if constexpr (!std::is_same_v<W,T>) value = std::clamp(value,W(std::numeric_limits<T>::lowest()),W(std::numeric_limits<T>::max()));
    return static_cast<T>(value);
  }

  template<class T, class Sum>
  struct segtree_beats_chmin_chmax_add {
    using W = beats_wide_value<T>;
    using Acc = beats_wide_sum<Sum>;
    struct S {
      Sum sum = 0;
      int len = 0;
      T mx1 = std::numeric_limits<T>::lowest(), mx2 = std::numeric_limits<T>::lowest();
      int mxc = 0;
      T mn1 = std::numeric_limits<T>::max(), mn2 = std::numeric_limits<T>::max();
      int mnc = 0;
      bool fail = false;
      S() = default;
      S(T x, int count = 1) : sum(Sum(x)*count), len(count), mx1(x), mxc(count), mn1(x), mnc(count) {}
    };
    // x -> clamp(x + delta, lower, upper); missing bounds are unbounded.
    struct F {
      T delta = 0;
      std::optional<T> lower, upper;
      static F chmin(T x) { F f; f.upper = x; return f; }
      static F chmax(T x) { F f; f.lower = x; return f; }
      static F add(T x) { F f; f.delta = x; return f; }
    };

    static constexpr S (*op)(S,S) = [](S x, S y)->S {
      if(!x.len) return y;
      if(!y.len) return x;
      S ret;
      ret.sum = x.sum+y.sum;
      ret.len = x.len+y.len;
      if(x.mx1 == y.mx1) {
        ret.mx1 = x.mx1;
        ret.mx2 = std::max(x.mx2,y.mx2);
        ret.mxc = x.mxc+y.mxc;
      } else if(x.mx1 > y.mx1) {
        ret.mx1 = x.mx1;
        ret.mx2 = std::max(x.mx2,y.mx1);
        ret.mxc = x.mxc;
      } else {
        ret.mx1 = y.mx1;
        ret.mx2 = std::max(x.mx1,y.mx2);
        ret.mxc = y.mxc;
      }
      if(x.mn1 == y.mn1) {
        ret.mn1 = x.mn1;
        ret.mn2 = std::min(x.mn2,y.mn2);
        ret.mnc = x.mnc+y.mnc;
      } else if(x.mn1 < y.mn1) {
        ret.mn1 = x.mn1;
        ret.mn2 = std::min(x.mn2,y.mn1);
        ret.mnc = x.mnc;
      } else {
        ret.mn1 = y.mn1;
        ret.mn2 = std::min(x.mn1,y.mn2);
        ret.mnc = y.mnc;
      }
      return ret;
    };
    static constexpr S (*e)() = []()->S {return S();};
    static constexpr S (*mapping)(F,S) = [](F f, S x)->S {
      if(!x.len) return x;
      W mx1 = W(x.mx1)+W(f.delta), mn1 = W(x.mn1)+W(f.delta);
      W mx2 = x.mxc != x.len ? W(x.mx2)+W(f.delta) : W(x.mx2);
      W mn2 = x.mnc != x.len ? W(x.mn2)+W(f.delta) : W(x.mn2);
      Acc sum = Acc(x.sum)+Acc(f.delta)*x.len;
      if(f.lower && mn1 < W(*f.lower)) {
        const W bound = *f.lower;
        if(mx1 <= bound) return S(*f.lower,x.len);
        if(mn2 <= bound) { x.fail = true; return x; }
        sum += (Acc(*f.lower)-Acc(x.mn1)-Acc(f.delta))*x.mnc;
        if(mx2 == mn1) mx2 = bound;
        mn1 = bound;
      }
      if(f.upper && W(*f.upper) < mx1) {
        const W bound = *f.upper;
        if(bound <= mn1) return S(*f.upper,x.len);
        if(bound <= mx2) { x.fail = true; return x; }
        sum += (Acc(*f.upper)-Acc(x.mx1)-Acc(f.delta))*x.mxc;
        if(mn2 == mx1) mn2 = bound;
        mx1 = bound;
      }
      x.sum = static_cast<Sum>(sum);
      x.mx1 = static_cast<T>(mx1);
      x.mn1 = static_cast<T>(mn1);
      x.mx2 = static_cast<T>(mx2);
      x.mn2 = static_cast<T>(mn2);
      return x;
    };
    // composition(f,g) applies g first, then f.
    static constexpr F (*composition)(F,F) = [](F f, F g)->F {
      auto transform = [&](T value){
        W x = W(value)+W(f.delta);
        if(f.lower) x = std::max(x,W(*f.lower));
        if(f.upper) x = std::min(x,W(*f.upper));
        return beats_bound<T>(x);
      };
      g.delta += f.delta;
      if(g.lower) g.lower = transform(*g.lower);
      else g.lower = f.lower;
      if(g.upper) g.upper = transform(*g.upper);
      else g.upper = f.upper;
      return g;
    };
    static constexpr F (*id)() = []()->F {return F();};
    using Base = segtree_beats<S,op,e,F,mapping,composition,id>;
  };

  template<class T, class Sum>
  struct segtree_beats_chmin_add {
    using W = beats_wide_value<T>;
    using Acc = beats_wide_sum<Sum>;
    struct S {
      Sum sum = 0;
      int len = 0;
      T mx1 = std::numeric_limits<T>::lowest(), mx2 = std::numeric_limits<T>::lowest();
      int mxc = 0;
      T mn1 = std::numeric_limits<T>::max();
      bool fail = false;
      S() = default;
      S(T x, int count = 1) : sum(Sum(x)*count), len(count), mx1(x), mxc(count), mn1(x) {}
    };
    struct F {
      T delta = 0;
      std::optional<T> upper;
      static F chmin(T x) { F f; f.upper = x; return f; }
      static F add(T x) { F f; f.delta = x; return f; }
    };

    static constexpr S (*op)(S,S) = [](S x, S y)->S {
      if(!x.len) return y;
      if(!y.len) return x;
      S ret;
      ret.sum = x.sum+y.sum;
      ret.len = x.len+y.len;
      ret.mn1 = std::min(x.mn1,y.mn1);
      if(x.mx1 == y.mx1) {
        ret.mx1 = x.mx1;
        ret.mx2 = std::max(x.mx2,y.mx2);
        ret.mxc = x.mxc+y.mxc;
      } else if(x.mx1 > y.mx1) {
        ret.mx1 = x.mx1;
        ret.mx2 = std::max(x.mx2,y.mx1);
        ret.mxc = x.mxc;
      } else {
        ret.mx1 = y.mx1;
        ret.mx2 = std::max(x.mx1,y.mx2);
        ret.mxc = y.mxc;
      }
      return ret;
    };
    static constexpr S (*e)() = []()->S {return S();};
    static constexpr S (*mapping)(F,S) = [](F f, S x)->S {
      if(!x.len) return x;
      W mx1 = W(x.mx1)+W(f.delta), mn1 = W(x.mn1)+W(f.delta);
      W mx2 = x.mxc != x.len ? W(x.mx2)+W(f.delta) : W(x.mx2);
      Acc sum = Acc(x.sum)+Acc(f.delta)*x.len;
      if(f.upper && W(*f.upper) < mx1) {
        const W bound = *f.upper;
        if(bound <= mn1) return S(*f.upper,x.len);
        if(bound <= mx2) { x.fail = true; return x; }
        sum += (Acc(*f.upper)-Acc(x.mx1)-Acc(f.delta))*x.mxc;
        mx1 = bound;
      }
      x.sum = static_cast<Sum>(sum);
      x.mx1 = static_cast<T>(mx1);
      x.mn1 = static_cast<T>(mn1);
      x.mx2 = static_cast<T>(mx2);
      return x;
    };
    // composition(f,g) applies g first, then f.
    static constexpr F (*composition)(F,F) = [](F f, F g)->F {
      auto transform = [&](T value){
        W x = W(value)+W(f.delta);
        if(f.upper) x = std::min(x,W(*f.upper));
        return beats_bound<T>(x);
      };
      g.delta += f.delta;
      if(g.upper) g.upper = transform(*g.upper);
      else g.upper = f.upper;
      return g;
    };
    static constexpr F (*id)() = []()->F {return F();};
    using Base = segtree_beats<S,op,e,F,mapping,composition,id>;
  };

  template<class T, class Sum>
  struct segtree_beats_chmax_add {
    using W = beats_wide_value<T>;
    using Acc = beats_wide_sum<Sum>;
    struct S {
      Sum sum = 0;
      int len = 0;
      T mx1 = std::numeric_limits<T>::lowest();
      T mn1 = std::numeric_limits<T>::max(), mn2 = std::numeric_limits<T>::max();
      int mnc = 0;
      bool fail = false;
      S() = default;
      S(T x, int count = 1) : sum(Sum(x)*count), len(count), mx1(x), mn1(x), mnc(count) {}
    };
    struct F {
      T delta = 0;
      std::optional<T> lower;
      static F chmax(T x) { F f; f.lower = x; return f; }
      static F add(T x) { F f; f.delta = x; return f; }
    };

    static constexpr S (*op)(S,S) = [](S x, S y)->S {
      if(!x.len) return y;
      if(!y.len) return x;
      S ret;
      ret.sum = x.sum+y.sum;
      ret.len = x.len+y.len;
      ret.mx1 = std::max(x.mx1,y.mx1);
      if(x.mn1 == y.mn1) {
        ret.mn1 = x.mn1;
        ret.mn2 = std::min(x.mn2,y.mn2);
        ret.mnc = x.mnc+y.mnc;
      } else if(x.mn1 < y.mn1) {
        ret.mn1 = x.mn1;
        ret.mn2 = std::min(x.mn2,y.mn1);
        ret.mnc = x.mnc;
      } else {
        ret.mn1 = y.mn1;
        ret.mn2 = std::min(x.mn1,y.mn2);
        ret.mnc = y.mnc;
      }
      return ret;
    };
    static constexpr S (*e)() = []()->S {return S();};
    static constexpr S (*mapping)(F,S) = [](F f, S x)->S {
      if(!x.len) return x;
      W mx1 = W(x.mx1)+W(f.delta), mn1 = W(x.mn1)+W(f.delta);
      W mn2 = x.mnc != x.len ? W(x.mn2)+W(f.delta) : W(x.mn2);
      Acc sum = Acc(x.sum)+Acc(f.delta)*x.len;
      if(f.lower && mn1 < W(*f.lower)) {
        const W bound = *f.lower;
        if(mx1 <= bound) return S(*f.lower,x.len);
        if(mn2 <= bound) { x.fail = true; return x; }
        sum += (Acc(*f.lower)-Acc(x.mn1)-Acc(f.delta))*x.mnc;
        mn1 = bound;
      }
      x.sum = static_cast<Sum>(sum);
      x.mx1 = static_cast<T>(mx1);
      x.mn1 = static_cast<T>(mn1);
      x.mn2 = static_cast<T>(mn2);
      return x;
    };
    // composition(f,g) applies g first, then f.
    static constexpr F (*composition)(F,F) = [](F f, F g)->F {
      auto transform = [&](T value){
        W x = W(value)+W(f.delta);
        if(f.lower) x = std::max(x,W(*f.lower));
        return beats_bound<T>(x);
      };
      g.delta += f.delta;
      if(g.lower) g.lower = transform(*g.lower);
      else g.lower = f.lower;
      return g;
    };
    static constexpr F (*id)() = []()->F {return F();};
    using Base = segtree_beats<S,op,e,F,mapping,composition,id>;
  };

}  // namespace internal

// Query sum, minimum (mn1), and maximum (mx1). Sum can be wider than T.
template<class T, class Sum = T>
struct SegtreeBeatsChminChmaxAdd : internal::segtree_beats_chmin_chmax_add<T,Sum>::Base {
  using Operations = internal::segtree_beats_chmin_chmax_add<T,Sum>;
  using Base = typename Operations::Base;
  using value_type = typename Operations::S;
  using action_type = typename Operations::F;
  using Base::Base;

  SegtreeBeatsChminChmaxAdd() = default;
  template<class U> requires std::is_same_v<T,U>
  SegtreeBeatsChminChmaxAdd(const std::vector<U>& v) : Base(std::vector<value_type>(v.begin(),v.end())) {}

  void chmin(int l, int r, T x) { this->apply(l, r, action_type::chmin(x)); }
  void chmax(int l, int r, T x) { this->apply(l, r, action_type::chmax(x)); }
  void add(int l, int r, T x) { this->apply(l, r, action_type::add(x)); }
};

template<class T, class Sum = T>
struct SegtreeBeatsChminAdd : internal::segtree_beats_chmin_add<T,Sum>::Base {
  using Operations = internal::segtree_beats_chmin_add<T,Sum>;
  using Base = typename Operations::Base;
  using value_type = typename Operations::S;
  using action_type = typename Operations::F;
  using Base::Base;

  SegtreeBeatsChminAdd() = default;
  template<class U> requires std::is_same_v<T,U>
  SegtreeBeatsChminAdd(const std::vector<U>& v) : Base(std::vector<value_type>(v.begin(),v.end())) {}

  void chmin(int l, int r, T x) { this->apply(l, r, action_type::chmin(x)); }
  void add(int l, int r, T x) { this->apply(l, r, action_type::add(x)); }
};

template<class T, class Sum = T>
struct SegtreeBeatsChmaxAdd : internal::segtree_beats_chmax_add<T,Sum>::Base {
  using Operations = internal::segtree_beats_chmax_add<T,Sum>;
  using Base = typename Operations::Base;
  using value_type = typename Operations::S;
  using action_type = typename Operations::F;
  using Base::Base;

  SegtreeBeatsChmaxAdd() = default;
  template<class U> requires std::is_same_v<T,U>
  SegtreeBeatsChmaxAdd(const std::vector<U>& v) : Base(std::vector<value_type>(v.begin(),v.end())) {}

  void chmax(int l, int r, T x) { this->apply(l, r, action_type::chmax(x)); }
  void add(int l, int r, T x) { this->apply(l, r, action_type::add(x)); }
};

}  // namespace soryuusi
