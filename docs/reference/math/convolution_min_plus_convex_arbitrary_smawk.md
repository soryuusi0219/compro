# convolution_min_plus_convex_arbitrary_smawk

[索引](../README.md) / [実装](../../../library/math/convolution_min_plus_convex_arbitrary_smawk.hpp)

## 機能・前提条件

一方が凸列の min-plus 畳み込みを SMAWK で計算する。monotone minima 版と同時に include できる。

片方が空なら空列を返す。有効な候補和は `T` に収まること。比較関数を反転する場合は、順序に対応する凸性・凹性も反転する。

## インターフェース

```cpp
#include "library/math/convolution_min_plus_convex_arbitrary_smawk.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T, class Compare = less<T>>
vector<pair<int,T>> SMAWK(int h, int w, const function<T(long long, long long)>& f, const Compare &comp = Compare());
template<class T, class Compare = less<T>>
vector<T> min_plus_convolution_conv_arb(const vector<T> a, const vector<T> b, const Compare &comp = Compare());
```

## 計算量

L=N+M に対し O(L) 回の評価、O(L) 空間。

## 依存関係

- [smawk.hpp](../utility/smawk.md)

## Verify・利用例

- [`library_checker/min_plus_convolution_convex_arbitrary_smawk`](../../../verify/library_checker/convolution/min_plus_convolution_convex_arbitrary_smawk.cpp)
