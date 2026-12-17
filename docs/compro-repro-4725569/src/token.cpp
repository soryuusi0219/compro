#include "library/utility/fastio.hpp"
#include <iostream>
#include <iomanip>
int main(){
    soryuusi::Instream<64> in;
    for(int i=0;i<3;++i) std::cout<<std::quoted(in.nextToken())<<"\n";
}
