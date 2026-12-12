#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <span>
#include <string_view>
#include <vector>

#include "library/math/bivariate_formal_power_series.hpp"
#include "library/math/convolution2d.hpp"
#include "library/math/formal_power_series.hpp"
#include "library/math/internal/internal_bit.hpp"
#include "library/math/modint.hpp"
#include "library/math/modint_factorials.hpp"

template<class Mint>
int bench(std::string_view method, int h, int w, int hb, int wb, int H, int W) {
  using namespace soryuusi;
  using Clock = std::chrono::steady_clock;
  using Series = BivariateFormalPowerSeries<Mint>;
  using FPS = FormalPowerSeries<Mint>;
  std::mt19937 rng(720193);
  Series f(h,w), g(hb,wb);
  for(auto& v : f.coefficients()) v = Mint(rng());
  for(auto& v : g.coefficients()) v = Mint(rng());
  f(0,0) = method == "exp" ? 0 : 1;
  if(method == "graph") {
    modint_factorials<Mint> factorials(h*(h+1)/2+w);
    f = Series(h,w);
    f(0,0) = 1;
    for(int i = 1; i < h; ++i) for(int j = 0; j < w; ++j) f(i,j) = factorials.nCk(i*(i+1)/2+j-1,j)*factorials.ifact(i);
  }
  std::vector<Mint> product;
  Series answer;
  unsigned ph = 0, pw = 0;
  std::size_t packed = 0;
  const auto start = Clock::now();
  if(method == "inv") answer = f.inv(H,W);
  else if(method == "exp") answer = f.exp(H,W);
  else if(method == "log") answer = f.log(H,W);
  else if(method == "sqrt") answer = f.sqrt(H,W);
  else if(method == "pow") answer = f.pow(12345,H,W);
  else if(method == "axis-compose" || method == "axis-compose-per-row") {
    FPS inner(g.row(0).begin(),g.row(0).end());
    inner[0] = 0;
    if(method == "axis-compose") answer = f.composition_y(inner,H,W);
    else {
      answer = Series(H,W);
      for(int i = 0; i < std::min(h,H); ++i) {
        FPS line(f.row(i).begin(),f.row(i).end());
        const auto composed = line.composition(inner,W);
        std::copy(composed.begin(),composed.end(),answer.row(i).begin());
      }
    }
  } else if(method == "compose" || method == "compose-xadic" || method == "compose-constant") {
    if(method != "compose-constant") g(0,0) = 0;
    if(method == "compose-xadic") std::fill(g.row(0).begin(),g.row(0).end(),Mint(0));
    answer = f.composition_x(g,H,W);
  } else if(method == "compose-y") {
    g(0,0) = 0;
    answer = f.composition_y(g,H,W);
  } else if(method == "compose-scalar") {
    g(0,0) = 0;
    answer = Series::composition(FPS(f.row(0).begin(),f.row(0).end()),g,H,W);
  } else if((method == "revert" || method == "revert-xadic") && h >= 2) {
    if(method == "revert-xadic") std::fill(f.row(0).begin(),f.row(0).end(),Mint(0));
    f(0,0) = 0;
    f(1,0) = 1;
    answer = f.compositional_inverse_x(H,W);
  } else if(method == "graph" && H >= 2 && H == W && h == H && w == W) {
    const auto c = f.diff_x().shift_x(1)/f;
    const auto d = c.shift_y(1).exp(H-1,W).shift_x(1);
    answer = c.composition_x(d.compositional_inverse_x());
  } else if(method == "rational") answer = Series(Series::Bostan_Mori(g,f,H-1,W-1));
  else if(method == "rational-dense") answer = Series(g.mul_trunc(f.inv(H,W),H,W)(H-1,W-1));
  else {
    auto a = internal::rect_coefficients<Mint>(f.coefficients(),h,w), b = internal::rect_coefficients<Mint>(g.coefficients(),hb,wb);
    a.clip(H,W);
    b.clip(H,W);
    ph = soryuusi::bit_ceil(static_cast<unsigned>(a.h+b.h-1));
    pw = soryuusi::bit_ceil(static_cast<unsigned>(a.w+b.w-1));
    packed = soryuusi::bit_ceil((std::size_t(a.h)+b.h-1)*(std::size_t(a.w)+b.w-1));
    if(method == "packed") product = internal::rect_product_packed(a,b,H,W);
    else if(method == "direct") product = internal::rect_product_direct(a,b,H,W);
    else if(method == "auto") product = convolution2d_truncated<Mint>(a.data,h,w,b.data,hb,wb,H,W);
    else if constexpr (is_ntt_friendly_v<Mint>) {
      if(method != "separable") return 2;
      product = internal::rect_product_ntt(a,b,H,W,ph,pw);
    } else return 2;
  }
  const std::chrono::duration<double,std::milli> elapsed = Clock::now()-start;
  const std::span<const Mint> result = !product.empty() ? std::span<const Mint>(product) : answer.coefficients();
  std::uint64_t checksum = 0;
  for(const auto x : result) checksum = checksum*1'000'000'007+x.val();
  std::cout << std::fixed << std::setprecision(4) << elapsed.count() << ' ' << checksum << ' ' << ph << ' ' << pw << ' ' << packed << '\n';
  return 0;
}

int main(int argc, char** argv) {
  if(argc != 8 && argc != 9) {
    std::cerr << "usage: bivariate_fps METHOD HA WA HB WB H W [crt]\n";
    return 2;
  }
  const std::string_view method = argv[1];
  const int h = std::atoi(argv[2]), w = std::atoi(argv[3]), hb = std::atoi(argv[4]), wb = std::atoi(argv[5]), H = std::atoi(argv[6]), W = std::atoi(argv[7]);
  if(std::min({h,w,hb,wb,H,W}) <= 0) return 2;
  if(argc == 9 && std::string_view(argv[8]) == "crt") return bench<soryuusi::modint1000000007>(method,h,w,hb,wb,H,W);
  return bench<soryuusi::modint998244353>(method,h,w,hb,wb,H,W);
}
