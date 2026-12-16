# prime_table

[索引](../README.md) / [実装](../../../library/math/prime_table.hpp)

## 機能・前提条件

`PrimeTable(n)` は n 以下の素数をすべて含む昇順の共有キャッシュを返す。ふるいのブロック境界や過去の呼び出しにより n より大きい素数も含む。n 以下だけが必要なら `upper_bound(begin,end,n)` で終端を求める。後続呼び出しでイテレータや要素参照は無効になり得る。利用側でキャッシュの内容は変更しない。

## インターフェース

```cpp
#include "library/math/prime_table.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
inline std::vector<int>& PrimeTable(int n);
```

## 計算量

篩の走査は上限Nに O(N log N) を上界とする。保持空間 O(N)。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

- [`library_checker/enumerate_primes`](../../../verify/library_checker/number_theory/enumerate_primes.cpp)
- [`library_checker/enumerate_primes_linear_sieve`](../../../verify/library_checker/number_theory/enumerate_primes_linear_sieve.cpp)
