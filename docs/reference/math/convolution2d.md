# convolution2d

[索引](../README.md) / [実装](../../../library/math/convolution2d.hpp)

## 機能・前提条件

modint の長方形係数配列を二次元畳み込みする。高さは $x$、幅は $y$ の係数数で、位置 `i*w+j` は $x^iy^j$ の係数。入力範囲の長さは面積と一致させ、寸法は非負とする。動的 modint の法は演算中に固定する。

## インターフェース

```cpp
#include "library/math/convolution2d.hpp"

template<class T>
std::vector<T> convolution2d(std::span<const T> a, int ha, int wa, std::span<const T> b, int hb, int wb);

template<class T>
std::vector<T> convolution2d_truncated(std::span<const T> a, int ha, int wa, std::span<const T> b, int hb, int wb, int H, int W);
```

- `convolution2d` は完全積を返す。非空入力の結果は高さ `ha+hb-1`、幅 `wa+wb-1`。入力のどちらかが空なら空配列。
- `convolution2d_truncated` は積の左上 `H×W` を返す。積の範囲より外を0で埋める。片方が空のときも `H*W` 個の0を返す。出力軸のいずれかが0なら空配列。
- `std::vector<T>` から呼ぶときは `convolution2d<T>(a,ha,wa,b,hb,wb)` のように係数型を明示する。負の寸法・面積と係数数の不一致には `std::invalid_argument` を送出する。完全積の寸法や必要面積が表現範囲を超える場合は `std::length_error`。

## 計算量

打ち切り積では入力を必要な矩形まで切り、以下の入力寸法は切り詰め後の値とする。

- 長さ $L=(h_a+h_b-1)(w_a+w_b-1)$ に詰める方式は、通常の NTT または CRT で $O(L\log(L+2))$ 時間、$O(L)$ 作業領域。詰めるときの stride は入力幅の和から1を引いた値。出力領域の初期化・抽出に $O(HW)$ 時間と領域が加わる。
- 一次元での詰め込みが NTT の最大長を超え、各軸が変換可能な静的 NTT 法では分離型 NTT を使う。各軸の変換長を $P,Q$ として $O(PQ(1+\log P+\log Q)+HW)$ 時間、$O(PQ+HW)$ 領域。一次元の分割畳み込みへ進む経路は [convolution](convolution.md) の分割時の評価に従う。
- 小さい入力、詰め込みが一次元 API の添字範囲を超える入力、および CRT 復元範囲外では直接積。最悪 $O(h_aw_ah_bw_b+HW)$ 時間、$O(HW)$ 領域。法 $m$ に対して、畳み込み係数の整数値の上界 $\min(h_a,h_b)\min(w_a,w_b)(m-1)^2$ が補助素数の積未満であれば CRT を用いる。

## 依存関係

- [convolution.hpp](convolution.md)
- [convolution_mod.hpp](convolution_mod.md)
- [ntt.hpp](ntt.md)
- [internal_bit.hpp](internal/internal_bit.md)
- [modint_traits.hpp](internal/modint_traits.md)

## Verify・利用例

```cpp
using Mint = soryuusi::modint998244353;
std::vector<Mint> a = {1, 2, 3, 4}, b = {5, 6};
auto c = soryuusi::convolution2d<Mint>(a, 2, 2, b, 1, 2);
// c = {5, 16, 12, 15, 38, 24} で形状は 2×3
```

- [完全積・打ち切り積と直接計算の照合](../../../verify/unit/convolution2d.cpp)
- [2変数逆数の公式 verify](../../../verify/library_checker/polynomial/inv_of_formal_power_series_2d.cpp)
