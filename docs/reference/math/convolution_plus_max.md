# convolution_plus_max

[索引](../README.md) / [実装](../../../library/math/convolution_plus_max.hpp)

## 機能・前提条件

通常のmax-plusではなく c[k]=Σ(i+j=k) max(a[i],b[j]) を計算する。値でソートし畳み込みと列挙を併用する。

整数を対象とし、CRT を使う各ブロックの係数は絶対値が `998244353*754974721/2` 未満であること。結果と加算の途中値は `T` に収まること。

## インターフェース

```cpp
#include "library/math/convolution_plus_max.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T>
vector<T> plus_max_convolution(vector<T> a, vector<T> b);
```

## 計算量

L=N+M、ブロックBに O(LB+L² log L/B) 時間、O(L) 作業空間。CRT中間値の範囲に注意。

## 依存関係

- [convolution.hpp](convolution.md)

- [internal_bit.hpp](internal/internal_bit.md)
- [internal_math.hpp](internal/internal_math.md)

## Verify・利用例

- [`unit/math_misc`](../../../verify/unit/math_misc.cpp)
