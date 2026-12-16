# berlekamp_massey

[索引](../README.md) / [実装](../../../library/math/berlekamp_massey.hpp)

## 機能・前提条件

体上の初項列に合う最短の線形漸化式を求める。係数型 `T` には体の四則演算と零判定が必要。形式的冪級数ライブラリの `find_linear_recurrence` と同じ係数順を使う。

## インターフェース

```cpp
template<class T>
std::vector<T> berlekamp_massey(const std::vector<T>& a);
```

返り値を `c`、その長さを $d$ とすると、与えられた範囲で $a_i=\sum_{j=0}^{d-1} c_j a_{i-1-j}$ が $i\ge d$ について成り立つ。$d$ は最短の次数で、末尾の 0 も次数に含む。空列と全項が 0 の列の返り値は空。

## 計算量

入力長 $N$ に対し最悪 $O(N^2)$ 回の体演算、$O(N)$ の補助空間。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

```cpp
auto c = soryuusi::berlekamp_massey(std::vector<Mint>{0, 1, 1, 2, 3, 5});
// c = {1, 1}
```

- [空列、退化した列、二元体での最短性の全探索](../../../verify/unit/black_box_linear_algebra.cpp)
- [Library Checker の疎行列式](../../../verify/library_checker/linear_algebra/sparse_matrix_det.cpp)
