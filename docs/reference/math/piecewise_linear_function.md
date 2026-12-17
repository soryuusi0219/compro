# piecewise_linear_function

[索引](../README.md) / [実装](../../../library/math/piecewise_linear_function.hpp)

## 機能・前提条件

長さ・傾き・jumpの列で区分線形関数を表す。平行移動、線形結合、評価、包絡などを扱う。

定義域は両端を含む整数区間で、長さ0は1点を表す。線形結合と点ごとの最小・最大は定義域の共通部分で計算する。共通部分が空の場合は既定のゼロ値1点を返す。max-plus 畳み込みの定義域は両入力の区間の和。座標の右端 + 1、傾きの差、値の差や途中評価も `T` に収まること。

`get_min_with_linear(a)` は整数点での `f(x)+a*x` の最小を返し、ジャンプ直前も調べる。第2引数に `false` を渡す場合はジャンプのない関数を用いる。

## インターフェース

```cpp
#include "library/math/piecewise_linear_function.hpp"
```

主要な宣言（補助型・補助関数を含む抜粋）:

```cpp
template <class T>
struct PiecewiseLinearFunction;
struct Segment;
PiecewiseLinearFunction(T start_x = 0, T init_y = 0);
inline T get_len() const;
inline T get_left() const;
inline T get_right() const;
inline PiecewiseLinearFunction& shift_x(T dx);
inline PiecewiseLinearFunction& shift_y(T dy);
inline PiecewiseLinearFunction& shift(T dx, T dy);
inline size_t size() const;
PiecewiseLinearFunction& add_linear(T a, T b);
T get_min_with_linear(T a, bool has_jmp = true) const;
T eval(T x) const;
vector<T> to_vect(bool include_right = false);
void push_back(T length, T slope, T jump = 0);
void push_front(T length, T slope, T jump = 0);
void pop_front(T len);
void pop_back(T len);
static PiecewiseLinearFunction linear_combine(PiecewiseLinearFunction F, PiecewiseLinearFunction G, T a = 1, T b = 1);
friend PiecewiseLinearFunction operator+(const PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
friend PiecewiseLinearFunction operator-(const PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
friend PiecewiseLinearFunction& operator+=(PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
friend PiecewiseLinearFunction& operator-=(PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
friend PiecewiseLinearFunction& operator*=(PiecewiseLinearFunction& f, T c);
friend PiecewiseLinearFunction operator*(PiecewiseLinearFunction f, T c);
PiecewiseLinearFunction operator-() const;
void merge_max_straight(T& bk, T len, T f_y0, T g_y0, T f_slope, T g_slope);
static PiecewiseLinearFunction max_of_scalar_multiple(PiecewiseLinearFunction F, PiecewiseLinearFunction G, T a = 1, T b = 1);
static PiecewiseLinearFunction pointwise_max(const PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
static PiecewiseLinearFunction pointwise_min(const PiecewiseLinearFunction& f, const PiecewiseLinearFunction& g);
static PiecewiseLinearFunction max_plus_convolution(const PiecewiseLinearFunction& F, const PiecewiseLinearFunction& G);
```

## 計算量

区間数 S のeval/最小値 O(S)、線形結合・包絡は入力区間数の和に比例する走査。空間は出力区間数に比例。

max-plus 畳み込みでは各区間対が高々2本の直線区間を生む。P = (N+1)(M+1) として、各マージは両入力の区間数に比例する。合計時間は全マージで処理した区間数の和で上界 O(P²)。座標幅に比例する処理は行わない。

## 依存関係

標準ライブラリのみ。

## Verify・利用例

- [`unit/piecewise_linear_function`](../../../verify/unit/piecewise_linear_function.cpp)
