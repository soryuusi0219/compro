#include "library/math/set_power_series.hpp"
#include <iostream>
int main(){
 soryuusi::SetPowerSeries<int> f(4096,0),g(4096,0);
 auto v=soryuusi::power_projection(f,g,13);
 std::cout<<v.back()<<"\n";
}
