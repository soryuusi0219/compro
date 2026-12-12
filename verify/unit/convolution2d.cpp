#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

#include "library/math/convolution2d.hpp"
#include "library/math/internal/internal_bit.hpp"
#include "library/math/modint.hpp"

template<class T>
std::vector<T> naive(const std::vector<T>& a, int ha, int wa, const std::vector<T>& b, int hb, int wb, int H, int W) {
  std::vector<T> answer(H*W);
  for(int i = 0; i < ha; ++i) for(int j = 0; j < wa; ++j)
    for(int k = 0; k < hb && i+k < H; ++k) for(int l = 0; l < wb && j+l < W; ++l) answer[(i+k)*W+j+l] += a[i*wa+j]*b[k*wb+l];
  return answer;
}

template<class T>
void check(int ha, int wa, int hb, int wb, int H, int W, std::mt19937& rng) {
  using namespace soryuusi;
  std::vector<T> a(ha*wa), b(hb*wb);
  for(auto& x : a) x = T::raw(T::mod()-1-rng()%std::min<std::uint64_t>(T::mod(),10));
  for(auto& x : b) x = T::raw(T::mod()-1-rng()%std::min<std::uint64_t>(T::mod(),10));
  const auto expected = naive(a,ha,wa,b,hb,wb,H,W);
  assert(convolution2d_truncated<T>(a,ha,wa,b,hb,wb,H,W) == expected);
  const auto full = convolution2d<T>(a,ha,wa,b,hb,wb);
  if(a.empty() || b.empty()) {
    assert(full.empty());
    return;
  }
  assert(full == naive(a,ha,wa,b,hb,wb,ha+hb-1,wa+wb-1));
  if(!H || !W) return;
  auto left = internal::rect_coefficients<T>(a,ha,wa), right = internal::rect_coefficients<T>(b,hb,wb);
  left.clip(H,W);
  right.clip(H,W);
  assert(internal::rect_product_packed(left,right,H,W) == expected);
  if constexpr (is_ntt_friendly_v<T>) {
    const int ph = soryuusi::bit_ceil(static_cast<unsigned>(left.h+right.h-1));
    const int pw = soryuusi::bit_ceil(static_cast<unsigned>(left.w+right.w-1));
    assert(internal::rect_product_ntt(left,right,H,W,ph,pw) == expected);
    assert(convolution2d_truncated<T>(a,ha,wa,a,ha,wa,H,W) == naive(a,ha,wa,a,ha,wa,H,W));
  }
}

int main() {
  using namespace soryuusi;
  using T = modint998244353;
  std::mt19937 rng(817293);
  for(int i = 0; i < 150; ++i) check<T>(rng()%10,rng()%12,rng()%12,rng()%9,rng()%16,rng()%17,rng);
  check<T>(31,27,18,30,41,23,rng);
  check<T>(1,130,1,119,1,150,rng);
  check<T>(119,1,132,1,150,1,rng);
  check<modint1000000007>(18,33,22,31,39,28,rng);
  dynamic_modint<3>::set_mod(1000000007);
  check<dynamic_modint<3>>(20,27,21,25,36,39,rng);
  using Big = static_modint64<1000000000000000003ULL>;
  assert(!internal::rect_crt_fits<Big>(1));
  check<Big>(16,10,14,17,20,25,rng);

  std::vector<T> a = {0,0,1,0,0,0}, b = {0,1,0,0,0,0};
  assert(convolution2d_truncated<T>(a,2,3,b,2,3,2,3) == std::vector<T>(6));
  assert(convolution2d<T>(a,2,3,b,2,3)[3] == 1);
  bool rejected = false;
  try { convolution2d<T>(a,2,2,b,2,3); }
  catch(const std::invalid_argument&) { rejected = true; }
  assert(rejected);
  rejected = false;
  try { internal::rect_length((long long)std::numeric_limits<int>::max()+1); }
  catch(const std::length_error&) { rejected = true; }
  assert(rejected);
}
