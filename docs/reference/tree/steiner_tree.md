# steiner_tree

[索引](../README.md) / [実装](../../../library/tree/steiner_tree.hpp)

## 機能・前提条件

少数のterminalを結ぶ最小Steiner木。重み非負グラフに部分集合DP＋Dijkstraを使い辺を復元する。各部分集合で二分割をまとめて評価し、Dijkstraのヒープ領域を使い回す。すべてのterminalを結べない場合は `{infty,{}}` を返す。コスト型は番兵を含むDPの加算を表現できるように選ぶ。

有向辺を使う場合、各端点から `terminals[0]` へ到達する最小費用の木を求める。返す辺は実際の辺の向きに従い、費用0の余分な辺は省く。既定の番兵は `min(2^60, numeric_limits<T>::max()/2)`。有限解は番兵未満とし、緩和の候補も `T` に収まるようにする。

## インターフェース

```cpp
#include "library/tree/steiner_tree.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T, T e = 0, T infty = static_cast<T>(std::min<long double>(1LL<<60,std::numeric_limits<T>::max()/2)), class INT = int>
struct steiner_tree;
steiner_tree(int n_);
steiner_tree(const vector<vector<pair<INT,T>>>& G0);
void add_edge(int u, int v, T cost, bool undirected = true);
pair<T,vector<tuple<INT,INT,T>>> solve(const vector<INT>& terminals);
```

## 計算量

terminal数Kに O(3^K V+2^K(V+E) log V) 時間、O(2^K V+E) 空間。

## 依存関係

- [static_graph.hpp](../graph/static_graph.md)
- [internal_bit.hpp](../math/internal/internal_bit.md)

## Verify・利用例

- [`library_checker/minimum_steiner_tree`](../../../verify/library_checker/graph/minimum_steiner_tree.cpp)

- [`unit/graph_misc`](../../../verify/unit/graph_misc.cpp)
