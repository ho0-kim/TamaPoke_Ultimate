# TamaPoke デスクトップエミュレーター

[English](README.md) · [日本語のトップページ](../../README.ja.md)

本体と同じファームウェアをパソコンのウィンドウで操作できます。

Windows x64 では [配布用 ZIP](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) を書き込み可能なフォルダーにすべて展開し、`TamaPoke.exe` を開きます。同じフォルダーの `mons` と `SDL2.dll` が必要です。終了時に作成される `tamapoke.nvs` は更新前にバックアップしてください。シリアルコマンドは macOS と Linux で使えます。

macOS と Linux では SDL2 を用意し、リポジトリのルートで実行してください。

```sh
brew install sdl2
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --fast 60 --lang 8
```

Debian 系 Linux では最初のコマンドの代わりに `sudo apt install libsdl2-dev` を使います。

## 確認できること

`TamaPoke.ino`、`pet.cpp`、`i18n.cpp`、`party.cpp` は実機と同じソースをコンパイルします。466×466 の RGB565 フレームバッファーや 5×7 の文字も共通です。画面の外側は暗く表示されるため、丸い縁で切れる文字や重なるバーを確認できます。

画面の検査やゲームロジックのテストはパソコンで繰り返せます。タッチの感触、タイミング、DMA 転送、PSRAM の余裕、音、電池の持ちは実機でも確認してください。

## 操作

| 操作 | 動作 |
|---|---|
| クリック | タップ |
| ドラッグ | スワイプ。指を離した時点で判定します |
| 相棒を3秒長押し | 逃がす前の確認画面 |
| ターミナルに入力 | 本体と同じシリアルコマンド。例は `STATS`、`PARTY`、`LVL 73`、`IV 31 31 31 31`、`EGG 150 1` です。`WIPE` はセーブを消去します |
| Esc またはウィンドウを閉じる | 保存して終了 |

### 起動オプション

| オプション | 内容 |
|---|---|
| `--scale N` | 表示倍率。初期値は2 |
| `--fast N` | 時計を N 倍速にします。60ならゲーム内の1分が実時間の1秒です。タッチ中はタップやスワイプの判定を保つため等速に戻ります |
| `--lang 8` | 日本語で起動します。言語番号は0から順にスペイン語、英語、フランス語、ドイツ語、イタリア語、ポルトガル語、簡体字中国語、韓国語、日本語です |
| `--save FILE` | セーブ先。初期値は Windows では実行ファイルと同じフォルダー、それ以外では作業フォルダーの `tamapoke.nvs` |
| `--wipe` | 起動前にセーブを削除 |
| `--sprites DIR` | 画像の場所。初期値は Windows では実行ファイルと同じ場所の `mons`、それ以外では `tools/sdcard/mons` |

### 画面を開かずに撮影する

1画面を PPM に保存して終了します。SSH や CI でも利用できます。最後の PNG 変換は macOS 用です。

```sh
d=$(mktemp -d)
tools/emu/tamapoke-emu --save "$d/shot.nvs" --lang 8 --shot btlmoves --lvl 73 --iv 31 --dex 149 --out "$d/shot.ppm"
sips -s format png "$d/shot.ppm" --out "$d/shot.png"
```

`--shot` に `battles`、`trainers`、`gyms`、`practice`、`encounter`、`tower`、`cup`、`main`、`battle`、`profile`、`medals`、`progress`、`gallery`、`clock`、`clock0`～`clock4`、`menu`、`party`、`partyfull`、`egg`、`starter` などを指定できます。`clock3` は言語設定です。`--lvl`、`--iv`、`--dex` で相棒の状態を設定できます。

`bash tools/make_screens.sh` で9言語の画像を `web/screens/` に出力します。ガイド用に `outings`、`wallet`、`gifts`、`experience`、`evolution`、`stadium` なども撮影します。

## 仕組み

| ファイル | 役割 |
|---|---|
| `Arduino.h` | 乱数、文字列、標準入力を使うシリアル通信、タッチ割り込み |
| `clock.cpp` | 加速に対応する `millis()`。テストと共通の時計 |
| `Preferences.h` | ファイルに保存する NVS |
| `Arduino_GFX_Library.h` | 描画命令を RGB565 バッファーに反映 |
| `TouchDrvCST.hpp` | マウス入力を CST9217 のタッチとして扱う処理 |
| `host_impl.cpp` | SD、時計、電池、音声の代替処理 |
| `font.cpp` | 文字幅を合わせるための 5×7 フォント |
| `genproto.py` | Arduino ビルドが自動作成する関数宣言の生成 |

`python3 tools/unpack_sd.py` を実行すると、アニメーション、色違い、図鑑のサムネイルを確認できます。画像がなければ SD 未挿入の実機と同じ `S_NO_SPRITES` の動作になります。

## クレジット

`font.cpp` は [Adafruit_GFX](https://github.com/adafruit/Adafruit-GFX-Library) の 5×7 フォントを使います。© 2012 Adafruit Industries。BSD ライセンスの全文はファイル冒頭にあります。
