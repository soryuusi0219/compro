# chromatic_number

[索引](../README.md) / [実装](../../../library/graph/chromatic_number.hpp)

## 機能・前提条件

部分集合 DP と包除原理で無向単純グラフの彩色数を厳密に求める。頂点数の上限は30。自己ループは不可。法 1,000,000,007 で求めた上界から、直下の色数で彩色できるかを整数で判定する。

## インターフェース

```cpp
#include "library/graph/chromatic_number.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
struct chromaticnumber;
chromaticnumber(int node_size);
void add_edge(int u, int v);
void remove_edge(int u, int v);
int color();
```

## 計算量

法による上界の探索は O(V·2^V) 時間。色数 k の厳密な判定は、独立集合数の異なる値の個数を D として O(D·k·⌈kV/32⌉) ワード演算。最初に O(2^V) 時間で集計し、判定を最大 V−2 回行う。全体の空間は O(2^V)。

## 依存関係

- [internal_bit.hpp](../math/internal/internal_bit.md)

## Verify・利用例

- [`library_checker/chromatic_number`](../../../verify/library_checker/graph/chromatic_number.cpp)

- [`unit/graph_misc`](../../../verify/unit/graph_misc.cpp)
