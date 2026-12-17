# convolution_min_plus_convex_arbitrary_monotone_minima

[索引](../README.md) / [実装](../../../library/math/convolution_min_plus_convex_arbitrary_monotone_minima.hpp)

## 機能・前提条件

一方が凸列の min-plus 畳み込みを monotone minima で計算する。SMAWK 版と同時に include できる。

片方が空なら空列を返す。有効な候補和は `T` に収まること。比較関数を反転する場合は、順序に対応する凸性・凹性も反転する。

末尾の `INF` 引数は既存呼び出しとの互換性のために残している。値の範囲を制限する必要はない。

## インターフェース

```cpp
#include "library/math/convolution_min_plus_convex_arbitrary_monotone_minima.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T, class Compare = less<T>>
vector<T> min_plus_convolution_conv_arb_monotone_minima(const vector<T> a, const vector<T> b, const Compare &comp = Compare(), T INF = numeric_limits<T>::max());
```

## 計算量

L=N+M に対し O(L log L) 時間、O(L) 空間。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

- [`library_checker/min_plus_convolution_convex_arbitrary_monotone_minima`](../../../verify/library_checker/convolution/min_plus_convolution_convex_arbitrary_monotone_minima.cpp)
