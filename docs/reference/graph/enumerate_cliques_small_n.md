# enumerate_cliques_small_n

[索引](../README.md) / [実装](../../../library/graph/enumerate_cliques_small_n.hpp)

## 機能・前提条件

128 bit 整数で隣接を保持するクリーク列挙。無向単純グラフで `0 ≤ n ≤ 128`。`solve` は非空クリークの頂点マスクをそれぞれ1回渡す。通常版と同時に include できる。旧小頂点数版の型名 `EnumerateCliques` は `EnumerateCliques128` に変更した。

## インターフェース

```cpp
#include "library/graph/enumerate_cliques_small_n.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
struct EnumerateCliques128;
using bit = __uint128_t;
static inline int ctz(bit x);
EnumerateCliques128(int n_);
void add_edge(int u, int v);
template<class F>
void solve(F f);
template<class T>
T weighted_sum(const vector<T>& weight);
```

## 計算量

最悪 O(poly(V) 2^V) 時間、隣接 O(V) word と再帰状態。V≤128のbit幅内で使う。

## 依存関係

- [internal_bit.hpp](../math/internal/internal_bit.md)

## Verify・利用例

- [`library_checker/enumerate_cliques_small_n`](../../../verify/library_checker/graph/enumerate_cliques_small_n.cpp)

- [`unit/graph_misc`](../../../verify/unit/graph_misc.cpp)
