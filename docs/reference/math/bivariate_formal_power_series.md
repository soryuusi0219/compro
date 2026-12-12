# bivariate_formal_power_series

[索引](../README.md) / [実装](../../../library/math/bivariate_formal_power_series.hpp)

## 機能・前提条件

modint を係数とする2変数の形式的冪級数と有限多項式。高さ `h` は $x$ の係数数、幅 `w` は $y$ の係数数で、`f(i,j)` は $x^i y^j$ の係数。内部では `i*w+j` に並ぶ。末尾の0も格納し、`size()` は面積。動的 modint の法は係数を作る前に設定し、係数・事前計算の使用中は固定する。

精度 `(H,W)` は $R[x,y]/(x^H,y^W)$ であり、結果は正確に `H×W`。入力の不足分は0。精度を省略すると元の形状を使う。0の軸を指定すると、形状を保った空の結果が得られる。範囲外を0として読むには `coeff(i,j)` を使う。

## インターフェース

```cpp
#include "library/math/bivariate_formal_power_series.hpp"

template<class T, class Factorials = modint_factorials<T>>
class BivariateFormalPowerSeries;
```

- 空の既定構築、零矩形 `Series(h,w)`、平坦な係数列 `Series(h,w,vector<T>)`、定数 `Series(T)`、長方形の `vector<vector<T>>` から構築できる。入れ子配列が空なら形状は `(0,0)`。負の寸法、不揃いな行、面積と係数数の不一致には `std::invalid_argument`。表現範囲を超える寸法・面積には `std::length_error`。
- `height()`、`width()`、`size()`、`empty()` で形状・係数数を取得する。`operator()(i,j)` は範囲内の係数への参照。`row(i)`、`coefficients()` は可変または const の `std::span` を返す。再確保、形状変更、代入、ムーブで参照・範囲が無効になる。
- `pre(H,W)` は形状を変えたコピー。`pred(H,W)` はその場で変更する。`shrink()` は全非零係数を含む原点からの最小矩形まで縮め、零多項式は `(0,0)` にする。

| 操作 | 仕様 |
| --- | --- |
| `f+g`、`f-g`、`-f` | 加減算では各軸が両辺の最大値。符号反転は形状を保つ。 |
| `f+a`、`f-a`、`f*a`、`f/a` | スカラーの加減算は定数項に作用し、空入力では1係数の定数項を作る。乗除算は各係数に作用し、正の面積で除算するスカラーは可逆とする。 |
| `f*g`、`f.mul_trunc(g,H,W)` | それぞれ完全積、指定矩形までの積。完全積の入力の片方が空なら形状は `(0,0)`。 |
| `f/g` | 左辺の形状までの級数除算。正の面積では `g(0,0)` が可逆であること。 |
| `shift_x(k)`、`shift_y(k)` | $k\ge0$ で指定した軸の先頭に0を追加し、$k<0$ で先頭の係数を除く。 |
| `diff_x()`、`diff_y()` | 軸別微分。微分軸の長さが $n$ なら結果の長さは $\max(0,n-1)$。 |
| `integral_x()`、`integral_y()` | 積分定数0の軸別積分。積分軸の長さが $n$ なら結果の長さは $n+1$。非空入力では $1,\dots,n$ が可逆であること。 |
| `eval(x,y)` | 二重 Horner 法で有限多項式として評価する。 |

二項演算には対応する複合代入がある。`f *= f` と `f /= f` でも使える。

| 級数演算 | 前提・結果 |
| --- | --- |
| `inv(H,W)` | 定数項が可逆な級数の逆数。 |
| `log(H,W)` | 定数項1の級数の対数。 |
| `exp(H,W)` | 定数項0の級数の指数関数。 |
| `pow(k,H,W)` | $k\ge0$ の整数冪。0乗は1。定数項や小標数によって対数・指数が使えない場合も二分累乗で処理する。 |
| `sqrt(H,W)` | 定数項1の級数の定数項1の平方根。面積が2以上なら2が可逆であること。 |

各行に現在の形状を用いるオーバーロードもある。逆元・定数項の条件は正の出力面積に適用する。対数・指数は $1,\dots,H-1$ と $1,\dots,W-1$ が可逆であること。素数法 $p$ では $H,W\le p$ で足りる。微積分・対数・指数では `Factorials` の `mint_inv(i)` を使う。

### 疎積と有限多項式

| 操作 | 仕様 |
| --- | --- |
| `f.mul_sparse(terms,H,W)` | `vector<Series::SparseTerm>` の各項 `{x,y,value}` を $\mathrm{value}\,X^xY^y$ として掛ける。順不同・重複可。負の指数には `std::invalid_argument`。精度の省略時は `f` の形状。 |
| `f.Taylor_shift_x(a)`、`f.Taylor_shift_y(a)` | それぞれ $f(X+a,Y)$、$f(X,Y+a)$ を返し、形状を保つ。シフト軸の長さ $n$ に対して $1,\ldots,n-1$ が可逆であること。 |
| `f.prefix_sum_x()`、`f.prefix_sum_y()` | それぞれ格納された多項式に対する $\sum_{i=0}^{X-1}f(i,Y)$、$\sum_{j=0}^{Y-1}f(X,j)$ の多項式を返す。非空なら処理軸の長さ $n$ が $n+1$ になり、$1,\ldots,n$ が可逆であること。空入力では形状を保つ。 |
| `f.mult_eval(xs,ys)` | `vector<T>` を返し、`i*ys.size()+j` 番目は `f.eval(xs[i],ys[j])`。点の重複可。 |
| `Series::interpolation(xs,ys,grid)` | 同じ行優先順の `span<const T>` を受け取り、次数が各軸の点数未満の補間多項式を返す。軸内の異なる添字の点の差がすべて可逆であること。格子の面積と係数数の不一致には `std::invalid_argument`。 |

### 合成・逆合成

ここで `FPS` は `FormalPowerSeries<T,Factorials>`。合成は格納されたすべての外側係数を使う有限多項式演算で、内側の定数項が非零でも使える。形式的冪級数として合成するときは内側の定数項を0とし、必要な外側係数を与える。

| 操作 | 仕様 |
| --- | --- |
| `Series::composition(F,g,H,W)` | 1変数の `FPS F` を外側に取り、$F(g(X,Y))$ を返す。精度の省略時は `g` の形状。 |
| `f.composition_x(g,H,W)`、`f.composition_y(g,H,W)` | `g` が1変数なら $f(g(X),Y)$、$f(X,g(Y))$。2変数なら $f(g(X,Y),Y)$、$f(X,g(X,Y))$。精度の省略時は `f` の形状。 |
| `f.compositional_inverse_x(H,W)`、`f.compositional_inverse_y(H,W)` | それぞれ X、Y だけを戻す形式的逆級数を指定矩形で返す。精度の省略時は `f` の形状。正の面積では $f(0,0)=0$ かつ対象軸の一次係数が可逆であること。条件を外れると `std::invalid_argument`。 |

X 方向の逆級数 $g$ は $f(g(X,Y),Y)=g(f(X,Y),Y)=X$ を形式的に満たす。ただし $f(0,Y)\ne0$ なら、$g(f(X,Y),Y)$ の $H\times W$ 係数を計算するときに $g$ の $X^H$ 以上の係数も寄与し得る。両方向を同じ出力精度で計算するには `f.compositional_inverse_x(H+W-1,W)` を使うと十分。$f(0,Y)=0$ なら元の精度で十分。Y 方向は軸を交換し、必要に応じて精度を `(H,H+W-1)` とする。

### 一般平方根・有理級数

- `f.sqrt_general(H,W)` は奇素数法で定数項が非零の級数の平方根を `std::optional<Series>` で返す。平方根が2つある場合は定数項の平方根の一方を選ぶ。定数項が平方非剰余なら `std::nullopt`。精度を省略すると元の形状。空精度では指定形状の空級数を返し、正の面積で定数項が0または法が奇素数以外の場合は `std::invalid_argument`。
- `Series::Bostan_Mori(p,q,i,j)` は $[X^iY^j]p/q$ を返す。指数は非負の `long long`、`q(0,0)` が可逆であること。違反には `std::invalid_argument`。格納する係数数の上限は通常の矩形と同じ。

## 計算量

係数アクセスは O(1)。形状変更、基本演算、評価、軸別の微積分は入出力の面積に対して線形。積は [convolution2d](convolution2d.md) の計算量に従う。

- 逆数・対数・指数・平方根は軸を一つずつ扱い、Newton 法で必要な精度を倍増する。通常の高速畳み込み経路では $M_2(H,W)=O(HW\log(HW+2))$ として $O(M_2(H,W))$ 時間・$O(HW)$ 作業領域。一軸だけの指数を持つ精度は1変数版へ委譲する。
- 逆数の NTT 経路は、打ち切り外の高次の積が不要な帯にだけ巡回することを利用し、一段でスペクトルを再利用する。固定軸が長く他方が少数行のときは、行のスペクトルを共有する漸化式を使う。短い軸を $r$、長い軸の変換長を $q$ として $O(rq\log(q+1)+r^2q)$ 時間、$O(rq)$ 作業領域。適用できない変換長では通常の打ち切り積による更新に切り替える。
- 整数冪は対数・指数経路で $O(M_2(H,W)+\log(k+2))$ 時間、二分累乗経路で $O(M_2(H,W)\log(k+2))$ 時間。共通の単項式因子・総次数の下界を先に調べ、結果が矩形外に出る場合は0を返す。
- 疎積は $S$ 項で $O(HW+S+SHW)$ 時間。各項で指定矩形内へずらして足せる係数だけを処理する。軸別 Taylor shift と累積和は、処理する軸の長さ $n$、他の軸の長さ $m$ で $O(mM(n))$ 時間。$M(n)$ は [1変数 FPS](formal_power_series.md) の畳み込み時間。
- 格子評価は、1変数の評価時間を長さ $n$、点数 $q$ に対して $E(n,q)$ とすると、$O(hE(w,|ys|)+|ys|E(h,|xs|)+|xs||ys|)$ 時間。補間は各軸の1変数補間時間 $I$ に対して $O(|xs|I(|ys|)+|ys|I(|xs|)+|xs||ys|)$ 時間。
- 軸に1変数級数を代入する合成では、同じ内側の級数に対する1変数合成の前計算を全行または全列で共有する。2変数の内側に対しては、寄与する外側の項数を $m$ として、走査に加え、[係数帯の Graeffe 反復](internal/bivariate_fps_composition.md) で $O(M_2(H,W)\log(\min(H,m)+1)+M_2(m,W))$ 時間。後項は X 方向の代入で $g(0,Y)=0$ なら不要。少数項や高速経路の制約を外れる場合は Horner 法を使い、$O(m M_2(H,W))$ 時間・$O(HW)$ 作業領域。疎な内側では各積を非零項のシフト加算で行う。
- 軸別逆合成は総次数を倍増する Newton 法を使う。逆合成軸で割り切れる入力は、その軸の精度だけを伸ばせる。各更新の費用は合成と矩形積、および必要な精度までの微分の合成・級数除算で決まる。大きい入力で必要な整数が可逆かつ補助精度の増加が小さい場合は、power projection と Lagrange 反転、軸別 Taylor shift で求める。X 方向では $F(0,Y)$ の最小 Y 次数を $s$ として補助精度 $D=H+\lfloor(W-1)/s\rfloor$、$F(0,Y)=0$ なら $D=H$ で、通常の高速積の下で $\widetilde O(DW)$ 時間。逆合成軸以外の精度が1なら1変数逆合成を使う。
- 一般平方根は定数項の平方根を求めた後に定数項1へ正規化し、上記の平方根を1回計算する。
- 有理級数は、大きい指数側を Bostan–Mori 法で半減し、もう一方は要求次数で打ち切る。各段で2回の矩形畳み込みを行い、最後に1変数の Bostan–Mori 法で取り出す。打ち切り前は固定軸の次数が段ごとに最大2倍になるため、両指数の対数だけでは計算量を抑えられない。
- 直接積・分割畳み込みへ切り替わる場合は、各段の打ち切り積を実際の方式で評価する。階乗表の拡張時間・領域は上記に加わる。

## 依存関係

- [convolution2d.hpp](convolution2d.md)
- [formal_power_series.hpp](formal_power_series.md)
- [mod_sqrt.hpp](mod_sqrt.md)
- [modint_factorials.hpp](modint_factorials.md)
- [ntt.hpp](ntt.md)
- [internal_bit.hpp](internal/internal_bit.md)
- [bivariate_fps_composition.hpp](internal/bivariate_fps_composition.md)
- [internal_fps_composition.hpp](internal/internal_fps_composition.md)
- [internal_math.hpp](internal/internal_math.md)
- [modint_traits.hpp](internal/modint_traits.md)

## Verify・利用例

```cpp
using Mint = soryuusi::modint998244353;
using Series = soryuusi::BivariateFormalPowerSeries<Mint>;
Series f(2, 2, {1, 3, 2, 0});  // 1 + 2x + 3y
auto inv = f.inv(4, 5);
auto log = f.log(4, 5);
auto power = f.pow(12, 4, 5);
Series g(2, 2, {0, 3, 2, 1});  // 2x + 3y + xy
auto inverse_x = g.compositional_inverse_x(4, 5);
auto composed = g.composition_x(inverse_x, 4, 5);  // x
```

- [Library Checker の逆数](../../../verify/library_checker/polynomial/inv_of_formal_power_series_2d.cpp)
- [係数漸化式、1変数 FPS、境界条件との照合](../../../verify/unit/bivariate_formal_power_series.cpp)
- [拡張演算と直接計算の照合](../../../verify/unit/bivariate_fps_extensions.cpp)
