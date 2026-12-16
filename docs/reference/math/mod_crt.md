# mod_crt

[索引](../README.md) / [実装](../../../library/math/mod_crt.hpp)

## 機能・前提条件

`modcrt` は互いに素な正の法の合同式を Garner 法で復元し、最小非負解を正の `final_mod` で割った余りを返す。一般の法も扱う CRT は [math.hpp](math.md) を参照。

## インターフェース

```cpp
#include "library/math/mod_crt.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
inline long long modcrt(const std::vector<long long>& residues, const std::vector<long long>& moduli, long long final_mod);
```

## 計算量

法の数 K、最大法 M に対して O(K²+K log M) 時間、O(K) 空間。

## 依存関係

- [math.hpp](math.md)

## Verify・利用例

- [`library_checker/sum_of_floor_of_linear`](../../../verify/library_checker/number_theory/sum_of_floor_of_linear.cpp)
