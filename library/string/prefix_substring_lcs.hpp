// https://github.com/soryuusi0219/compro/blob/main/library/string/prefix_substring_lcs.hpp
#pragma once
#include <vector>
#include <algorithm>
#include <numeric>
#include <cassert>

#include "../data_structure/wavelet.hpp"

namespace soryuusi{

template<class S>
struct PrefixSubstringLCS {
  static constexpr int B = 20; // |T| < 2^B
  std::vector<Wavelet<int,B>> wav;
  int n, m;
  PrefixSubstringLCS(const S& s, const S& t) : n(s.size()), m(t.size()) {
    assert(t.size() < (1u<<B));
    if(!m || !n) return;
    wav.reserve(n);
    std::vector<int> h(m);
    std::iota(h.begin(),h.end(),1);
    for(int i = 0; i < n; ++i){
      int v = 0;
      for(int j = 0; j < m; ++j) if(s[i] == t[j] || v > h[j]) std::swap(v,h[j]);
      wav.emplace_back(h);
    }
  }
  // LCS of s[0,a) & t[l,r)
  int query(int a, int l, int r) const {
    assert(0 <= a && a <= n && 0 <= l && l <= r && r <= m);
    if(a == 0 || l == r) return 0;
    return wav[a-1].count_lt(l,r,l+1);
  }
};

}  // namespace soryuusi
