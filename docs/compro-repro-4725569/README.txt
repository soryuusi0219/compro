compro | 監査記録と再現用サンプル
2026-12-17 JST / 報告書 compro-audit-4725569.pdf の補足資料

監査対象   https://github.com/soryuusi0219/compro/tree/4725569d544c87e5080d1ebb4f21e4cc2c813dba
固定入力   https://github.com/yosupo06/library-checker-problems/tree/9e8d25b9fe1b8eac878b3e3b6a9d205a06b6f653
既修正分   https://github.com/soryuusi0219/compro/pull/13
対象の CI  https://github.com/soryuusi0219/compro/actions/runs/49916296480

1. 最初に読むファイル
  findings.csv   優先度別の 18 項目。入力・実際の結果・対策・再現例のファイル名・該当行への固定リンク。
  observed.txt   run.py --extra の観測値と、--aoj および lc_fixed.py の確認結果。
  headers.csv    library/ 以下の全 230 ヘッダ。直接参照と間接的な include を分けて記録。
  targets.csv    57 Unit ＋ 253 Library Checker ＋ 14 AOJ ＝ 324 設定の範囲と検証方法。
  lc-fixed.csv   187 問の固定入力、延べ 620 回の SHA-256 と判定法。元データへのリンクを収録。
  acl.csv        外部依存 35 ヘッダ。コンパイルのみでアルゴリズム別の監査対象ではない。
  benchmarks.csv 3 系列、22 測定行。掲載した比較の元データ。小さすぎて 0 ms になる行は比を省略。
CSV は UTF-8 BOM 付き、改行を含むフィールドあり。テキストとして開くと長い整数や SHA を保持できる。
到達とは検証コードの include 依存によるもので、実行時カバレッジの意味ではない。
「通過」は表で示した範囲に限る。全型、全入力、全オンラインジャッジの合格を意味しない。

2. 個々の指摘を再現する（ローカル実行）
監査時は Linux x86-64、GCC 14.2.0、Python 3.11 以上を使用。Git と g++、UBSan が必要。
信頼できるローカル作業コピーを用意し、上記コミットであることを git rev-parse HEAD で確認する。
この ZIP に対象リポジトリ本体やジャッジの入力データは含まない。ネット通信、コミット、push はしない。
以下は ZIP の展開先で実行し、/path/to/compro を実際のパスに置き換える。

  python3 run.py /path/to/compro beats_unsigned xor
  python3 run.py /path/to/compro
  python3 run.py /path/to/compro --extra

1 行目は 2 例のみ、2 行目は指摘用の全例、3 行目はさらに API 例、プール間 concat、
CompositionalPowerProjection 276 例・4,692 項と大きい畳み込み 1 例を追加する。
--extra は大きな配列を確保する。対象を絞るには src/ の .cpp を拡張子なしで複数指定できる。
コンパイラは環境変数 CXX で指定可能。既定は g++ -std=c++20。
wave と int128det は -std=gnu++20 でも動かす。通常の例は -O1、_GLIBCXX_ASSERTIONS、
-fsanitize=undefined、-fno-sanitize-recover=all を使う。個々のフラグは run.py 参照。
出力を findings.csv の再現欄と比較する。スクリプトは観測用であり、終了コード 0 は正解を保証しない。
対象版では lyndon・readg・wave_bool（--extra の names・minplus も）がコンパイルエラー、
xor・dmst・beats_int・sps_int・sps_comp が UBSan の報告となる見込み。バージョンで診断は変わり得る。
誤った数値が出る例は正常終了する。複数の指摘を兼ねる例や、逆に 1 項目を分けた例がある。

3. 性能と追加照合
  python3 run.py /path/to/compro --bench
  python3 run.py /path/to/compro --aoj

--bench は畳み込みの既存 2 API を比較する。BitMatrix LU と一般環 XOR は、作業コピーを変更せず
一時フォルダでのみ候補実装を作って比較する。修正を適用するコマンドではない。
seed=20261217。-O2、予熱 1 回、7 回の clock() の中央値。タイムは CPU・負荷等で変化する。
LU は n≤4 の全行列と n≤256 の乱数（計 66,957 件）で単純実装と照合し、XOR は 1,000 組で愚直解と照合。
--aoj は 14 個の登録ドライバを展開前のソースからコンパイルし、aoj.py の自作入力 704 例で照合。
監査では展開後のソースでも同じ結果を確認した。公式システムテストではない。

4. 登録設定の確認と Library Checker の固定入力
まず対象の compro のルートで実行する。make は通常のビルド出力を作成する。

  make check
  make expand-verify
  make verify TARGETS="unit/bitmatrix unit/set_power_series" VERIFY_ARGS="--force --expanded --timeout 180"

最終行は 2 設定だけの例。全件は targets.csv にある unit/ 始まりの登録名 57 個を指定する。
次に library-checker-problems も上記のコミットで用意し、ZIP の展開先から次のいずれかを実行する。

  python3 lc_fixed.py /path/to/compro /path/to/library-checker-problems --target library_checker/convolution_mod
  python3 lc_fixed.py /path/to/compro /path/to/library-checker-problems -j 2

1 行目は畳み込みの 1 設定、2 行目は 253 設定の全固定入力。全件では C++ のコンパイルに時間がかかる。
--bin-dir は監査で作成済みの実行ファイルを再利用するための上級者向けオプションで、通常は不要。
ローカルの 2 つのチェックアウトが固定 SHA であることを確認し、対象版から作った展開ソースのみ使う。
既にある build/expanded が古い場合は、必ず先に make expand-verify で再作成する。
HASH: 公式 hash.json に記録された出力 SHA-256 と一致（542 回）。
HASH_NL: 末尾空白を除いて LF 1 個を付加した後、一致（20 回）。
CHECKER: 正解実装の出力 SHA-256 を確認後、公式 checker で通過（58 回）。
入力は公式 gen/*.in のうち hash.json と照合できる固定ファイルのみ。自動生成ケースは含めない。
verify の公式オンライン実行とは別の独立照合であり、判定結果の送信や同期は行わない。
