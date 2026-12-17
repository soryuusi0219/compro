# static_rectangle_add_rectangle_sum

[索引](../README.md) / [実装](../../../library/data_structure/static_rectangle_add_rectangle_sum.hpp)

## 機能・前提条件

長方形加算と長方形和を全て登録してsolveするオフライン処理。半開座標区間を使う。

Y座標を圧縮し、Fenwick木に長方形の寄与を表すXY・Y・X・定数の4係数を保持する。端点の係数を集約してから座標を代入する。`solve()` の答えは質問の登録順。

中間係数には重みと両座標の積がある。入力座標の差や最終的な問い合わせ結果に加え、こうした係数と累積値も重み型で表現できること。

整数座標との積は、係数をその整数倍した値に一致すること。`GF2<D>` など、整数からの変換がビット列の解釈になる重み型では、座標をそのまま係数へ変換する使い方は対象外。

## インターフェース

```cpp
#include "library/data_structure/static_rectangle_add_rectangle_sum.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class S, class X = int, class Y = int>
struct StaticRectangleAddRectangleSum;
StaticRectangleAddRectangleSum();
StaticRectangleAddRectangleSum(int n, int q_);
void add_rectangle(X xl, X xr, Y yl, Y yr, S w);
void add_query(X xl, X xr, Y yl, Y yr);
vector<S> solve();
```

## 計算量

更新 N・質問 Q に O((N+Q) log(N+Q)) 時間、O(N+Q) 空間。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

- [`unit/rectangle_queries`](../../../verify/unit/rectangle_queries.cpp)
- [`library_checker/static_rectangle_add_rectangle_sum`](../../../verify/library_checker/data_structure/static_rectangle_add_rectangle_sum.cpp)
