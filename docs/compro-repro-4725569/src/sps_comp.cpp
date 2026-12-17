#include "library/math/set_power_series.hpp"
#include <iostream>
int main(){
 soryuusi::SetPowerSeries<int> f(4096,0);
 std::vector<int>poly(13,0);
 auto v=soryuusi::composition(poly,f);
 std::cout<<v.back()<<"\n";
}
