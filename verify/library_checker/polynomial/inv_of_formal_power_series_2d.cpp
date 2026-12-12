#include "library/math/bivariate_formal_power_series.hpp"
#include "library/math/modint.hpp"
#include "library/utility/fastio.hpp"

int main() {
  using Mint = soryuusi::modint998244353;
  int h,w;
  soryuusi::cin >> h >> w;
  soryuusi::BivariateFormalPowerSeries<Mint> f(h,w);
  for(auto& c : f.coefficients()) {
    int value;
    soryuusi::cin >> value;
    c = Mint::raw(value);
  }
  auto g = f.inv();
  for(int i = 0; i < h; ++i) for(int j = 0; j < w; ++j) soryuusi::cout << g(i,j).val() << (j+1 == w ? '\n' : ' ');
}
