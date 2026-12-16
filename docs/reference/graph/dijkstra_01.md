# dijkstra_01

[索引](../README.md) / [実装](../../../library/graph/dijkstra_01.hpp)

## 機能・前提条件

dequeには頂点番号を入れ、確定頂点の再走査を省く。

辺重みが0または1の最短路。distanceの後にpathで経路復元。

距離計算の後、`path(s)` は始点1個、未到達頂点への `path(v)` は空列を返す。

## インターフェース

```cpp
#include "library/graph/dijkstra_01.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
struct Dijkstra01;
Dijkstra01(int n_);
Dijkstra01(int n_, int m);
void add_edge(int u, int v, bool cost, bool undirected = false);
vector<int> distance(int v);
vector<int> path(int v);
```

## 計算量

O(V+E) 時間・空間。

## 依存関係

- [static_graph.hpp](static_graph.md)

## Verify・利用例

- [`unit/csr_graph`](../../../verify/unit/csr_graph.cpp)
- [`unit/graph_algorithms`](../../../verify/unit/graph_algorithms.cpp)
