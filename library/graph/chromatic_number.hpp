// https://github.com/soryuusi0219/compro/blob/main/library/graph/chromatic_number.hpp
#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

#include "../math/internal/internal_bit.hpp"

namespace soryuusi {

using namespace std;

struct chromaticnumber {
    int V;
    vector<unsigned int> adj;
    const static unsigned int MOD = 1000000007;
    chromaticnumber(int node_size) : V(node_size), adj(V, 0){
        assert(0 <= V && V <= 30);
        for(int i = 0; i < V; ++i){
            adj[i] = (1 << i);
        }
    }
    void add_edge(int u, int v){
        assert(u != v);
        adj[u] |= (1 << v), adj[v] |= (1 << u);
    }
    void remove_edge(int u, int v){
        assert(u != v);
        adj[u] &= ~(1 << v), adj[v] &= ~(1 << u);
    }
    int color(){
        if(V <= 1) return V;
        const unsigned count = 1U << V;
        vector<unsigned> independent(count);
        independent[0] = 1;
        for(unsigned mask = 1; mask < count; ++mask){
            const int v = soryuusi::countr_zero(mask);
            independent[mask] = independent[mask & (mask-1)] + independent[mask & ~adj[v]];
        }

        int upper = V;
        {
            vector<unsigned> powers(count);
            for(unsigned mask = 0; mask < count; ++mask)
                powers[mask] = ((V-soryuusi::popcount(mask))&1) ? MOD-1 : 1;
            for(int k = 1; k < V; ++k){
                std::uint64_t sum = 0;
                for(unsigned mask = 0; mask < count; ++mask){
                    powers[mask] = std::uint64_t(powers[mask])*independent[mask]%MOD;
                    sum += powers[mask];
                }
                if(sum%MOD){
                    upper = k;
                    break;
                }
            }
        }
        if(upper <= 2) return upper;

        // Combine masks with equal independent-set counts before the exact check.
        vector<int> multiplicity(independent.back()+1);
        for(unsigned mask = 0; mask < count; ++mask)
            multiplicity[independent[mask]] += ((V-soryuusi::popcount(mask))&1) ? -1 : 1;
        auto possible = [&](int k){
            // At most (2^k-1)^V covers exist. Their count fits in k*V bits.
            const int words = (k*V+31)/32;
            vector<std::uint32_t> sum(words), power(words);
            for(unsigned x = 1; x < multiplicity.size(); ++x){
                const int coefficient = multiplicity[x];
                if(coefficient == 0) continue;
                fill(power.begin(),power.end(),coefficient < 0 ? UINT32_MAX : 0);
                power[0] = static_cast<std::uint32_t>(coefficient);
                for(int j = 0; j < k; ++j){
                    std::uint64_t carry = 0;
                    for(auto& word : power){
                        const auto value = std::uint64_t(word)*x+carry;
                        word = static_cast<std::uint32_t>(value);
                        carry = value >> 32;
                    }
                }
                std::uint64_t carry = 0;
                for(int j = 0; j < words; ++j){
                    const auto value = std::uint64_t(sum[j])+power[j]+carry;
                    sum[j] = static_cast<std::uint32_t>(value);
                    carry = value >> 32;
                }
            }
            return any_of(sum.begin(),sum.end(),[](auto word){return word != 0;});
        };
        while(upper > 2 && possible(upper-1)) --upper;
        return upper;
    }
};

}  // namespace soryuusi
