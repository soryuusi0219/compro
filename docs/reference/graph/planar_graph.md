# planar_graph

[索引](../README.md) / [実装](../../../library/graph/planar_graph.hpp)

## 機能・前提条件

各頂点で半辺を角度順に並べ、次の半辺をたどって面の境界と符号付き面積を求める。

交差のない直線埋め込みから面・面積を構築する。座標をsetし辺を登録後buildする。型名は planar_graph。

面として扱うには、辺が互いの端点以外で交わらない連結な直線埋め込みを渡す。`get_areas()` は外周も含む符号付き倍面積。`detect_domain` は有界面の内部の点に面 ID を返し、外側では `-1` を返す。面の境界上の点は対象外。`get_area` に有効な面 ID を渡す。座標差・外積・倍面積の累積が `T` に収まるようにする。

頂点番号と面 ID は0始まり。

## インターフェース

```cpp
#include "library/graph/planar_graph.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T>
struct planar_graph;
planar_graph(int n);
planar_graph(vector<pair<T,T>> v);
void set(int i, pair<T,T> pt);
void add_edge(int i, int j);
int build();
int detect_domain(pair<T,T> pt);
T get_area(int id);
vector<T> get_areas();
```

## 計算量

隣接辺の角度ソートを含むbuild O(E log E+V)、点の面検出は最悪 O(E)、空間 O(V+E)。

## 依存関係

- [dsu.hpp](../data_structure/dsu.md)

## Verify・利用例

- [`unit/graph_misc`](../../../verify/unit/graph_misc.cpp)
