# chromatic_polynomial

[索引](../README.md) / [実装](../../../library/graph/chromatic_polynomial.hpp)

## 機能・前提条件

独立集合の表は、集合から1頂点を除いたときの表と、その頂点の隣接ビット列から作る。

小さいグラフの彩色多項式を `FormalPowerSeries` で返す。各下降階乗の係数は頂点集合を非空独立集合へ分割する方法の数。係数の計算に除算を使わないため、標数が頂点数以下の体や合成数法にも対応する。指数時間のため頂点数を小さくする。

## インターフェース

```cpp
#include "library/graph/chromatic_polynomial.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<typename T, typename INT>
FormalPowerSeries<T> chromatic_polynomial(const vector<vector<INT>>& G);
```

## 計算量

頂点数 V に対し O(V² 2^V) 回の係数演算、O(V 2^V) 空間を上界とする。

## 依存関係

- [internal_bit.hpp](../math/internal/internal_bit.md)
- [formal_power_series.hpp](../math/formal_power_series.md)
- [set_power_series.hpp](../math/set_power_series.md)

## Verify・利用例

- [`library_checker/chromatic_polynomial`](../../../verify/library_checker/graph/chromatic_polynomial.cpp)

- [`unit/graph_misc`](../../../verify/unit/graph_misc.cpp)
