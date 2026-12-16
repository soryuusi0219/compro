# determinant_sparse

[索引](../README.md) / [実装](../../../library/math/determinant_sparse.hpp)

## 機能・前提条件

疎行列を `(行, 列, 値)` のタプル列で与えて行列式を求める。添字は $0$ 始まり。同じ位置が複数回現れる場合は、最後の値を採用する。省略した位置は 0。$0\times0$ 行列の行列式は 1。

係数は体を前提とする。小規模・高密度の行列や、小さい素数法の行列は消去法を使う。大きく疎な素数法の行列は可逆対角前処理を施した Wiedemann 法を最大2回試し、行列式を確定できなければ消去法で求める。空行・空列、三角行列、置換と対角の積、矢じり型行列は直接処理する。また、疎な場合は非零成分が1個の行・列で余因子展開してから計算する。

前処理後の次数が96以上、非零数が全要素の4分の1以下、法が次数の4倍より大きい素数の場合に Wiedemann 法を試す。計測した密度20%の入力では Wiedemann、密度50%以上では消去法が速かった。小さい行列では CSR の前処理や乱数の準備を含めた差が小さかった。

## インターフェース

```cpp
#include "library/math/determinant_sparse.hpp"
```

```cpp
template<class T>
T determinant_sparse(int n, std::vector<std::tuple<int,int,T>> values);
```

## 計算量

入力タプル数を $M$、重複と0を除いた非零数を $E$、行列の次数を $N$ とする。前処理は $O(M+N)$ 時間。Wiedemann の1試行は $O(N(E+N))$ 時間で、$E=O(N)$ なら $O(N^2)$。確定時の補助空間は $O(M+N)$。消去法に切り替えた場合の最悪時間は $O(M+N^3)$、補助空間は $O(M+N^2)$。

### 計測

Core i7-12700 の CPU 4、GCC 15.2.0、`-std=c++20 -O2 -DNDEBUG`。Library Checker の固定版 `sparse_matrix_det` 24ケースを変更前後の実行ファイルで交互に各5回測り、全出力の一致を確認した。実行時間は起動と入出力込みで、表にはケース別中央値の合計・1回の最大値とピーク RSS の最大値を示す。

| 入力 | 中央値の合計 ms（前 → 後） | 最大時間 ms（前 → 後） | 最大 RSS KiB（前 → 後） |
| --- | ---: | ---: | ---: |
| 全24ケース | 1511.56 → 224.00 | 245.59 → 39.81 | 38908 → 4352 |
| 置換にランダムな項を加えた5ケース | 1053.76 → 180.41 | 245.59 → 39.81 | 38776 → 4352 |
| 置換行列5ケース | 309.88 → 12.01 | 72.40 → 3.60 | 38888 → 4032 |
| 矢じり型の `hack2_00` | 51.99 → 2.60 | 52.28 → 3.11 | 38908 → 4028 |

経路を固定して比較した $800\times800$ のランダム入力では、密度20%で消去法199.84 ms、Wiedemann 法108.30 ms、密度50%で消去法208.93 ms、Wiedemann 法262.13 ms だった。いずれも対角成分を含め、同じ入力を各3回測った中央値。

## 依存関係

- [black_box_linear_algebra.hpp](black_box_linear_algebra.md)
- [internal_math.hpp](internal/internal_math.md)
- [modint_traits.hpp](internal/modint_traits.md)

## Verify・利用例

- [`library_checker/sparse_matrix_det`](../../../verify/library_checker/linear_algebra/sparse_matrix_det.cpp)
- [密行列の行列式との比較、重複、構造別の経路](../../../verify/unit/black_box_linear_algebra.cpp)
