# lyndon_factorization

[索引](../README.md) / [実装](../../../library/string/lyndon_factorization.hpp)

## 機能・前提条件

`size()` と添字アクセスを持つ列を辞書順非増加の Lyndon 語列に分解する。境界は0始まりで、末尾には列の長さが入る。

辞書順は列の要素型の比較に従う。高位 bit を含むデータで0〜255のバイト順が必要なら、要素を `unsigned char` にする。

## インターフェース

```cpp
#include "library/string/lyndon_factorization.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class Sequence>
vector<int> LyndonFactorization(const Sequence& s);
vector<int> LyndonFactorization(const string& s);
```

## 計算量

O(N) 時間・空間。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

- [`library_checker/lyndon_factorization`](../../../verify/library_checker/string/lyndon_factorization.cpp)
- [`unit/string_algorithms`](../../../verify/unit/string_algorithms.cpp)
