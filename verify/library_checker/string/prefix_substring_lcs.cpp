#include "library/string/prefix_substring_lcs.hpp"
#include "library/utility/fastio.hpp"
#include <string>

int main(){
  int q;
  std::string s,t;
  soryuusi::cin >> q >> s >> t;
  soryuusi::PrefixSubstringLCS lcs(s,t);
  while(q--){
    int a,b,c;
    soryuusi::cin >> a >> b >> c;
    soryuusi::cout << lcs.query(a,b,c) << '\n';
  }
}
