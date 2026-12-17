#include "library/string/lyndon_factorization.hpp"
int main(){
    std::vector<unsigned char> s{0x41,0xff};
    return soryuusi::LyndonFactorization(s).size()!=2;
}
