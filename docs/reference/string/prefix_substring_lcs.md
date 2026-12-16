# prefix_substring_lcs

[索引](../README.md) / [実装](../../../library/string/prefix_substring_lcs.hpp)

## 機能・前提条件

S の接頭辞と T の部分文字列 の最長共通部分列長クエリ。string以外にも `const` で `size()` と添字アクセスができる列を渡せる。一方が空のときは 0 を返す。

内部で20 bit の順位を使うため、`|T| < 2^20` が必要。

## インターフェース

```cpp
#include "library/string/prefix_substring_lcs.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template<class S>
struct PrefixSubstringLCS;
PrefixSubstringLCS(const S& s, const S& t);
int query(int a, int l, int r)
```

## 計算量

構築 `O(|S||T|B)` 、問い合わせ `O(B)` 、空間 `O(|S||T|B)` bit

## 依存関係

- [`wavelet.hpp`](../data_structure/wavelet.md)

## Verify・利用例

- [`library_checker/prefix_substring_lcs`](../../../verify/library_checker/string/prefix_substring_lcs.cpp)
