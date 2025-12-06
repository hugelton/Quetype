# Quetype Test Commands

テスト用のコマンドサンプル集です。Phase 1-5の全機能を順番にテストできます。

---

## Phase 1: Basic Commands

### RESET - 変数リセット
```
RESET
```
**期待結果**: `RESET OK`

### BPM - テンポ設定
```
BPM 120
BPM 140
BPM 90
```
**期待結果**: `BPM 120`, `BPM 140`, `BPM 90`

### PRINT - 変数表示
```
PRINT A
```
**期待結果**: `A: 0` (初期値)

### エラーテスト
```
BPM 500
INVALID
XYZ 123
```
**期待結果**: `BPM OUT RANGE`, `UNKNOWN CMD`, `UNKNOWN CMD`

---

## Phase 2: Variables & Arithmetic

### 変数代入
```
A = 10
B = 5
C = 100
PRINT A
PRINT B
```
**期待結果**: `A = 10`, `B = 5`, `C = 100`, `A: 10`, `B: 5`

### 算術演算
```
A = 3 + 5
B = 10 - 3
C = 4 * 2
D = 20 / 4
E = 10 % 3
PRINT A
PRINT B
PRINT C
PRINT D
PRINT E
```
**期待結果**: `A: 8`, `B: 7`, `C: 8`, `D: 5`, `E: 1`

### 変数参照演算
```
A = 10
B = 5
C = A + B
D = A - B
E = A * B
PRINT C
PRINT D
PRINT E
```
**期待結果**: `C: 15`, `D: 5`, `E: 50`

### インクリメント/デクリメント
```
A = 0
A++
PRINT A
A++
A++
PRINT A
A--
PRINT A
```
**期待結果**: `A: 1`, `A: 3`, `A: 2`

### TR ゲート出力
```
TR.PULSE 1
TR.ON 2
TR.OFF 3
TR.TOG 4
TR.PULSE A
TR.ON B
```
**期待結果**: `TR.PULSE 1`, `TR.ON 2`, `TR.OFF 3`, `TR.TOG 4`, など
**ハードウェア確認**: ゲート出力ピンの電圧変化

---

## Phase 3: Pattern System

### パターン選択と書き込み
```
P.L 0
P.I 1
P.NEXT
P.I 0
P.NEXT
P.I 1
P.NEXT
P.I 1
```
**期待結果**: `P.L 0`, `P[0][0] = 1`, `P.NEXT -> 1`, など

### パターン読み取り
```
P.RESET
P.GET
P.NEXT
P.GET
```
**期待結果**: `P.RESET`, `P.GET: 1`, `P.NEXT -> 1`, `P.GET: 0`

### パターン操作
```
P.ALL 0
P.LEN 16
P.RESET
```
**期待結果**: `P.ALL 0`, `P.LEN 16`, `P.RESET`

### 複数パターン
```
P.L 1
P.ALL 1
P.L 2
P.ALL 0
P.L 0
P.GET
```
**期待結果**: パターン0, 1, 2に異なる値が設定される

---

## Phase 4: Conditionals

### IF 条件文
```
A = 5
IF A == 5 : TR.PULSE 1
IF A != 3 : TR.PULSE 2
IF A > 3 : TR.PULSE 3
IF A < 10 : TR.PULSE 4
```
**期待結果**: すべて `IF TRUE` (条件が真)

```
A = 5
IF A == 10 : TR.PULSE 1
IF A < 3 : TR.PULSE 2
```
**期待結果**: 何も表示されない (条件が偽)

### PROB 確率実行
```
PROB 100 : TR.PULSE 1
PROB 50 : TR.PULSE 2
PROB 10 : TR.PULSE 3
PROB 0 : TR.PULSE 4
```
**期待結果**:
- 100% → 必ず `PROB TRUE`
- 0% → 必ず何も表示されない
- 50%, 10% → ランダムに実行

### EVERY 周期実行
```
EVERY 1 : TR.PULSE 1
EVERY 2 : TR.PULSE 2
EVERY 4 : TR.PULSE 3
```
**期待結果**: `EVERY TRUE` (tickCounter % n == 0 の時)
**注意**: tickCounterの更新が必要

---

## Phase 5: Advanced Functions

### EUCLID ユークリッドリズム
```
P.L 0
EUCLID 5 16
P.RESET
P.GET
P.NEXT
P.GET
```
**期待結果**: `EUCLID 5/16`, パターンに5ヒット/16ステップが生成される

```
P.L 1
EUCLID 3 8
P.L 2
EUCLID 7 16
```

### RND ランダム
```
A = RND 8
PRINT A
A = RND 16
PRINT A
```
**期待結果**: 0-7, 0-15の範囲のランダム値

### LFSR 疑似乱数
```
A = LFSR
PRINT A
B = LFSR
PRINT B
C = LFSR
PRINT C
```
**期待結果**: 異なる疑似乱数値（0-65535）

### DRUNK ランダムウォーク
```
A = 5
A = DRUNK A 0 10
PRINT A
A = DRUNK A 0 10
PRINT A
```
**期待結果**: 5から±1ずつ変化（0-10の範囲内）

### WRAP 範囲ラップ
```
A = WRAP 20 0 7
PRINT A
B = WRAP -5 0 15
PRINT B
```
**期待結果**: `A: 6` (20 % 8), `B: 11` (-5 → 11)

### MIN / MAX
```
A = MIN 5 10
PRINT A
B = MAX 5 10
PRINT B
C = MIN 100 50
PRINT C
```
**期待結果**: `A: 5`, `B: 10`, `C: 50`

---

## 統合テスト例

### テスト1: カウンターとゲート
```
RESET
A = 0
A++
PRINT A
IF A == 1 : TR.PULSE 1
A++
IF A == 2 : TR.PULSE 2
```

### テスト2: パターンとランダム
```
P.L 0
P.ALL 0
P.RESET
A = RND 2
P.I A
P.NEXT
A = RND 2
P.I A
```

### テスト3: ユークリッドリズム + 条件
```
P.L 0
EUCLID 5 16
P.RESET
P.GET
IF P.GET : TR.PULSE 1
P.NEXT
```

### テスト4: Drunk Walk シーケンス
```
A = 5
A = DRUNK A 0 15
PRINT A
IF A > 10 : TR.PULSE 1
IF A < 5 : TR.PULSE 2
```

### テスト5: 複雑な演算
```
A = 10
B = 5
C = A + B * 2
PRINT C
D = WRAP C 0 15
PRINT D
E = MIN A B
F = MAX A B
PRINT E
PRINT F
```

---

## エラーケーステスト

### 範囲外エラー
```
BPM 500
P.I 20
P.L 10
PROB 150 : TR.PULSE 1
```
**期待結果**: `BPM OUT RANGE`, `VAL OUT RANGE`, `P OUT RANGE`, `PROB 0-100`

### シンタックスエラー
```
A =
A + + B
TR.PULSE
P.GET ABC
```
**期待結果**: 各種シンタックスエラー

### 未実装コマンド
```
LOOP 10 : TR.PULSE 1
FUNCTION TEST
```
**期待結果**: `UNKNOWN CMD`

---

## パフォーマンステスト

### 長い式
```
A = 1 + 2 + 3 + 4 + 5
PRINT A
B = 100 - 10 - 5 - 3
PRINT B
```

### 連続実行
```
A = 0
A++
A++
A++
A++
A++
PRINT A
```

### 複数変数操作
```
A = 1
B = 2
C = 3
D = 4
E = 5
F = A + B + C + D + E
PRINT F
```

---

## 推奨テストシーケンス

1. **Phase 1 基本コマンド** → 正常動作確認
2. **Phase 2 変数と演算** → 計算結果の確認
3. **Phase 2 ゲート出力** → ハードウェア出力確認
4. **Phase 3 パターン** → パターンバッファ動作確認
5. **Phase 4 条件文** → 条件判定の確認
6. **Phase 5 関数** → 各関数の出力確認
7. **統合テスト** → 複合的な動作確認
8. **エラーケース** → エラー処理の確認

---

## デバッグのヒント

- エラーメッセージは入力の1行上に表示
- システムメッセージは新しい入力で消える
- 履歴には成功したコマンドのみ表示
- シリアル出力で詳細ログを確認

---

*最終更新: 2025-11-18*
*Quetype v1.0 Phase 1-5 対応*
