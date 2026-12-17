#include "library/math/matrix.hpp"
#include "library/math/determinant_sparse.hpp"
#include "library/math/gf2.hpp"
#include "library/math/nimber.hpp"
#include <iostream>
template<class T> void test() {
    soryuusi::Matrix<T> m(2,2);
    m[0][1] = m[1][0] = T(1);
    std::cout<<m.det()<<" "<<m.lu_decompose().det()<<" "
             <<soryuusi::determinant_sparse<T>(2,{{0,1,1},{1,0,1}})<<"\n";
}
int main(){test<soryuusi::Nimber>(); test<soryuusi::GF2<8>>();}
