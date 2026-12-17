// https://github.com/soryuusi0219/compro/blob/main/library/math/light/fps_light.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <vector>

#include "../convolution.hpp"
#include "../internal/modint_traits.hpp"

namespace soryuusi {

using namespace std;
using ll = long long;
using vll = vector<ll>;

template <class Mint, internal::is_static_modint_like_t<Mint>* = nullptr>
struct FPS : vector<Mint>{
  using mint = Mint;
  using vm = vector<mint>;
  using vm::vm;
  using vm::begin;
  using vm::end;
  using vm::front;
  using vm::insert;
  using vm::resize;
  using vm::size;
  FPS(const vm& v){resize(v.size());for(size_t i = 0; i < v.size(); ++i) (*this)[i] = v[i];}
  FPS(const vll& v){resize(v.size());for(size_t i = 0; i < v.size(); ++i) (*this)[i] = v[i];}
  FPS& operator+=(const FPS& x){
    if(x.size() > size()) resize(x.size());
    for(size_t i = 0; i < x.size(); ++i) (*this)[i]+=x[i];
    return *this;
  }
  FPS& operator-=(const FPS& x){
    if(x.size() > size()) resize(x.size());
    for(size_t i = 0; i < x.size(); ++i) (*this)[i]-=x[i];
    return *this;
  }
  FPS& operator*=(mint m){
    for(size_t i = 0; i < size(); ++i) (*this)[i] *= m;
    return *this;
  }
  FPS& operator/=(const mint& m){
    mint mi = m.inv(); 
    for(size_t i = 0; i < size(); ++i) (*this)[i] *= mi;
    return *this;
  }
  FPS operator+(const FPS& x) const {FPS result(*this); result += x; return result;}
  FPS operator-(const FPS& x) const {FPS result(*this); result -= x; return result;}
  FPS operator-() const {return (*this)*mint(-1);}
  FPS operator*(mint m) const {FPS result(*this); result *= m; return result;}
  FPS operator/(mint m) const {FPS result(*this); result /= m; return result;}
  FPS operator*(const FPS& x) const {return convolution(*this, x);}
  FPS operator/(const FPS& x) const {
    FPS ret = (*this) * x.inv(size());
    ret.resize(size());
    return ret;
  }
  FPS& operator*=(const FPS& x){return *this = (*this * x);}
  FPS& operator/=(const FPS& other){return *this = (*this) / other;}

  FPS pre(ll k) const {return FPS(begin(), begin() + min((ll)size(), k));}
  
  FPS inv(ll N = -1) const {
    if(N == -1) N = size();
    if(N == 0) return {};
    FPS g = {front().inv()};
    ll k = 1;
    while(k < N){
      k = min(2*k,N);
      g *= -pre(k)*g+FPS{2};
      g.resize(k);
    }
    return g;
  }
  FPS diff() const {
    if(size() == 0) return {};
    FPS res(begin()+1, end());
    for(size_t i = 0; i < res.size(); ++i) res[i] *= i+1;
    return res;
  }
  FPS integral() const {
    FPS ret(*this);
    for(size_t i = 0; i < size(); ++i) ret[i] /= (i+1);
    ret.insert(ret.begin(),0);
    return ret;
  }
  FPS log(ll N = -1) const {
    if(N == 0 || (N < 0 && size() == 0)) return {};
    FPS res(*this);
    if(N >= 0) res.resize(N);
    return (res.diff()/res).integral();
  }
  FPS exp(ll N = -1) const {
    if(N == -1) N = size();
    if(N == 0) return {};
    FPS g = {1};
    ll k = 1;
    while(k < N){
      k = min(2*k,N);
      g = (pre(k)-g.log(k)+FPS{1})*g;
      g.resize(k);
    }
    return g;
  }
  FPS pow(ll k, ll N = -1) const {
    if(N == -1) N = size();
    assert(k >= 0);
    if(N == 0) return {};
    if(k == 0){
      FPS result(N);
      result[0] = 1;
      return result;
    }
    ll first = 0;
    while(first < N && first < (ll)size() && (*this)[first] == mint(0)) ++first;
    if(first > (N-1)/k || first == (ll)size()) return FPS(N);
    const ll shift = first*k, precision = N-shift;
    const mint a = (*this)[first];
    FPS result(begin()+first,end());
    result.resize(precision);
    result = ((result/a).log(precision)*mint(k)).exp(precision)*a.pow(k);
    result.insert(result.begin(),shift,mint(0));
    return result;
  }
};

}  // namespace soryuusi
