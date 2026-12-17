# convolution_bit_xor_general

[索引](../README.md) / [実装](../../../library/math/convolution_bit_xor_general.hpp)

## 機能・前提条件

2が可逆でない係数環にも対応するXOR畳み込み。次数別の配列に持ち上げて計算する。

入力長が異なるときは、短い列を0で埋めて扱う。

固定幅の整数係数を使う場合は、各変換・積・和の途中値も係数型に収まること。

## インターフェース

```cpp
#include "library/math/convolution_bit_xor_general.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class T>
vector<T> convolution_bitxor_general(vector<T> a, vector<T> b);
```

## 計算量

長さ L=2^B に O(LB²) 時間、O(LB) 空間を上界とする。

監査の乱数入力を Core i7-12700、GCC 15.2、`-std=c++20 -O2` で1回予熱し、7回の CPU 時間の中央値を比較した。符号なし係数で長さ 16,384 は 4.856 → 4.294 ms、65,536 は 25.057 → 21.593 ms。全測定でチェックサムが一致した。

## 依存関係

- [internal_bit.hpp](internal/internal_bit.md)

## Verify・利用例

- [`library_checker/bitwise_xor_convolution_general`](../../../verify/library_checker/convolution/bitwise_xor_convolution_general.cpp)
