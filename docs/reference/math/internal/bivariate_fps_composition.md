# bivariate_fps_composition

[索引](../../README.md) / [実装](../../../../library/math/internal/bivariate_fps_composition.hpp)

## 機能・前提条件

[2変数 FPS](../bivariate_formal_power_series.md) の内部で使う Kinoshita–Li 法の実装。Y の精度を $W$ に固定し、$1-Zg(X,Y)$ を分母とする有理級数の X 方向に Graeffe 反復を適用する。合成は Z の上端の係数帯、power projection は X の指定係数を必要な Z 次数まで求める。[Kinoshita–Li](https://arxiv.org/abs/2404.05177)

NTT では X を最内側にパックし、隣接する周波数の交換で $Q(-X)$ を表す。同じ分母の変換を降下と復元で共有し、偶数次だけの変換には半分の長さを使う。CRT 経路では各段の積を符号付き整数として復元してから対象の法に戻す。係数の整数上界や変換長は実行前に検査する。

## インターフェース

- `internal::BivariateGraeffe<T,Series>(W,m)` は Y の精度 $W$ と Z の精度 $m$ を受け取る。$W>0$、$m\ge2$ を前提とする。`fits(H,W,m)` で内部の添字と CRT 復元範囲を検査する。
- `composition(H,cols,get_row,g)` は外側の $m$ 行を `get_row(i)` で読み、X に $g$ を代入した $H\times W$ 矩形を返す。各行は少なくとも `cols` 係数、$1\le\text{cols}\le W$。$g$ は空でなく、X・Y の精度はそれぞれ $H,W$ 以下。
- `project(H,g)` は $[X^{H-1}]g(X,Y)^i$ を $i=0,\ldots,m-1$ の行に並べる。$g(0,Y)=0$ が必要で、入力サイズの条件は合成と同じ。

## 計算量

高速な矩形積の時間を $M_2(H,W)$ として、合成と射影は $O(M_2(H,W)\log(\min(H,m)+1)+M_2(m,W))$ 時間。$g(0,Y)=0$ の場合に最後の Z 方向の除算は不要。合成の作業領域は $O((H\log(\min(H,m)+1)+m)W)$、射影は各段の入力を順次破棄して $O((H+m)W)$。分母の変換を保持する領域は最大 $2^{23}$ 個の32 bit 残基に制限し、これを超える段は係数領域の矩形積で処理する。

## 依存関係

- [convolution.hpp](../convolution.md)
- [convolution2d.hpp](../convolution2d.md)
- [ntt.hpp](../ntt.md)
- [internal_bit.hpp](internal_bit.md)
- [internal_math.hpp](internal_math.md)
- [modint_traits.hpp](modint_traits.md)

## Verify・利用例

- [2変数合成の Horner 法との比較と逆合成の両方向の確認](../../../../verify/unit/bivariate_fps_extensions.cpp)
- 利用者は [2変数 FPS](../bivariate_formal_power_series.md) の公開 API から呼び出す。
