# black_box_linear_algebra

[索引](../README.md) / [実装](../../../library/math/black_box_linear_algebra.hpp)

## 機能・前提条件

素数法の modint 上で、行列ベクトル積を与えて Wiedemann 法による最小多項式の候補や行列式を求める。行列本体は保持しない。行列は $n\times n$、$n\ge0$ とする。

## インターフェース

```cpp
template<class T, class Apply, class URBG = std::mt19937_64>
std::vector<T> black_box_minimal_polynomial(int n, Apply&& apply, URBG& rng = /* library RNG */);

template<class T, class Apply, class URBG = std::mt19937_64>
std::optional<T> black_box_determinant(int n, Apply&& apply, URBG& rng = /* library RNG */);
```

- `apply(const std::vector<T>& input, std::vector<T>& output)` は長さ $n$ の既存の別バッファ `output` を $A\,\mathrm{input}$ で全て上書きする。
- `black_box_minimal_polynomial` は $u^\mathsf{T} A^k v$ の最短漸化式を定数項から並んだモニック多項式に変換する。返り値は行列の最小多項式を割り切る。射影で因子を見落とすと次数が下がる。
- `black_box_determinant` はランダムな可逆対角行列 $D$ を使って $AD$ を処理する。得られた多項式の定数項が 0 なら特異と確定し、次数が $n$ なら特性多項式と確定する。どちらも成立しない場合は `std::nullopt` を返す。値が返れば行列式は厳密。
- 乱数器を省略するとライブラリのスレッドローカルな乱数器を使う。乱数器を明示すると呼び出し側でシードを固定できる。$n=0$ の最小多項式は ${1}$、行列式は 1。

## 計算量

1回の呼び出しにつき最大 $2n-1$ 回の行列ベクトル積と $O(n^2)$ 回の体演算、$O(n)$ の補助空間を使う。行列式を確定できる確率は法と入力に依存する。[Wiedemann 法と可逆対角前処理](https://kaltofen.math.ncsu.edu/bibliography/01/KaVi01.pdf)

## 依存関係

- [berlekamp_massey.hpp](berlekamp_massey.md)
- [modint_traits.hpp](internal/modint_traits.md)

## Verify・利用例

```cpp
auto det = soryuusi::black_box_determinant<Mint>(n, [&](const auto& v, auto& out) {
  for(int i = 0; i < n; ++i) out[i] = diagonal[i]*v[i];
});
```

- [射影、確定した行列式、特異、確定不能の場合](../../../verify/unit/black_box_linear_algebra.cpp)
