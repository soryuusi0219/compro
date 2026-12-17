#include "library/math/piecewise_linear_function.hpp"
#include "library/math/set_power_series.hpp"
#include "library/math/gf2.hpp"
#include "library/math/light/fps_light.hpp"
#include "library/math/modint.hpp"
#include <iostream>
int main(){
    using T=soryuusi::GF2<8>;
    using S=soryuusi::SetPowerSeries<T>;
    S f{1,1},g{1,0};
    std::cout<<"pow "<<f.pow(3)[1]<<" repeated "<<(f*f*f)[1]<<"\n";
    std::cout<<"composition "<<soryuusi::composition(std::vector<T>{0,0,1},f)[1]<<" power projection "<<soryuusi::power_projection(f,g,3)[2]<<" squared "<<(f*f)[1]<<"\n";
    S p{0,1,1,0}; std::cout<<"composition2 "<<soryuusi::composition(std::vector<T>{0,0,1},p)[3]<<" repeated "<<(p*p)[3]<<"\n";
    soryuusi::PiecewiseLinearFunction<int> F;
    F.push_back(2,-1,2);
    std::cout<<"min "<<F.get_min_with_linear(0)<<" with_jump "<<F.get_min_with_linear(0,true)<<"\n";
    using P=soryuusi::FPS<soryuusi::modint998244353>;
    P x{1};
    (x+=P{2})+=P{4};
    std::cout<<"augmented "<<x[0]<<"\n";
}
