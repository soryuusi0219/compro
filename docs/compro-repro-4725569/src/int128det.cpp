#include "library/math/matrix.hpp"
#include "library/math/matrix_characteristic_polynomial.hpp"
#include "library/math/bitmatrix.hpp"
#include <iostream>
int main(){
    soryuusi::Matrix<__int128_t> m(2,2);
    m[0][0]=2; m[0][1]=m[1][0]=m[1][1]=1;
    std::cout<<(long long)m.det()<<"\n";
    std::cout<<"parity of 2 "<<soryuusi::BitMatrix(m).get(0,0)<<"\n";
    soryuusi::Matrix<double> a(3,3); a[0][0]=1e20; a[1][2]=1e-16; a[2][1]=1;
    for(double x:soryuusi::characteristic_polynomial(a))std::cout<<x<<" ";std::cout<<"\n";
}
