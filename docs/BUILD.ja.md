# ビルドと動作確認

[English](BUILD.md) · [日本語のトップページ](../README.ja.md)

リポジトリのルートで実行します。Arduino CLI と Python 3 を用意してください。ESP32 コアとライブラリの初回インストールにはネット接続が必要です。ボードごとのスケッチは `build/` の下に作成されます。

## ファームウェア

丸型の 1.75 インチ版と 1.75-G には次の設定を使います。

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.10 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "GFX Library for Arduino@1.6.9" "SensorLib@0.5.1" "XPowersLib@0.3.3" "U8g2@2.36.19"
bash tools/build_web.sh 175
```

試験対応の 2.06 インチ版では、同じ環境に加えて同梱の `third_party/Arduino_DriveBus/` を使います。

```sh
bash tools/build_web.sh 206
```

どちらも `web/` 以下の配布ファイルを更新します。接続した実機への書き込みは行いません。

## テスト

- `python3 tools/unpack_sd.py` でパックを展開し、`HOST_ONLY=1 bash tools/emu/tests/run.sh` でホスト側のテストを実行します。末尾に `passport` を付けると旅の記録、発掘、図鑑に絞れます。エミュレーターには SDL2 が必要です。
- Node.js 18 以降を用意し、`python3 tools/check_installer.py` を実行します。スクリプト、ガイド、パック、書き込み位置、バージョン、セーブの検証、USB 通信失敗時の動作を確認します。
- `python3 tools/check_standalone.py` で Git のステージ済みファイルを検査します。一時ディレクトリで生成処理、インストーラー、パックの展開、エミュレーター描画を確認します。`--firmware` を付けると両ボードもビルドします。別のフォークや既存のビルド成果物は不要です。

## データの再生成

ビルドに必要なヘッダーは同梱しています。入力を変更したときは次の順で更新します。

- **バトル背景**　`python3 tools/gen_backs.py` で `tools/backs/` の20枚を可逆圧縮して `backs.h` を生成します。`HOST_ONLY=1 bash tools/emu/tests/run.sh arena` で RGB565 の画素を比較します。1.7.2 から 1.7.3 への移行時は SD への再転送は不要です。
- **図鑑とわざ**　追加データは `third_party/precious/` にあります。`python3 tools/gen_dex.py` で図鑑と旅の表を更新し、`python3 tools/gen_moves.py` と `python3 tools/gen_habitats.py` を実行します。
- **進化**　`tools/evolutions.csv` と `tools/evolution_items.csv` を編集します。道具 ID はセーブの所持品欄に対応するので新規分は末尾に追加します。図鑑とわざの再生成後、`python3 tools/gen_evolutions.py` と `python3 tools/gen_cjk.py` を実行します。
- **時刻と天気**　都市は `python3 tools/gen_weather_places.py`、タイムゾーンは `python3 tools/gen_timezones.py` で更新します。後者には Python 3.9 以降と IANA の時刻データが必要です。データの版によって結果が変わります。

次のコマンドは生成結果を照合します。ファイルを更新する場合は `--check` を外します。

```sh
python3 tools/gen_dex.py --check
python3 tools/gen_evolutions.py --check
python3 tools/gen_species_names.py --check
python3 tools/gen_move_names.py --check
python3 tools/gen_cjk.py --check
python3 tools/gen_guide.py --check
```

素材収集用の `pack_pmd.py`、`gen_avatars.py`、`gen_badges.py`、`gen_music.py`、`gen_cries.py` と照合用の `verify_rosters.py` は外部に接続します。通常のビルド、インストール、テストでは同梱ファイルを使います。ネット時刻と最新の天気には通信が必要です。

## インストーラーとプレイガイド

オフラインでは `web/guide/index.html` を開いてください。USB インストールを手元で試す場合は次のコマンドを実行し、パソコンの Chrome または Edge で[日本語のインストーラー](http://127.0.0.1:8000/?lang=ja)を開きます。

```sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory web
```

- 本体の表やラベルを変更したら `python3 tools/gen_guide.py` で地方、ゲーム、わざ、習得表、進化条件などを再生成します。
- `bash tools/make_screens.sh` で一時セーブを使い、9言語の画像を更新します。SDL2 が必要です。
- `main` へのプッシュ時に [Pages ワークフロー](../.github/workflows/pages.yml) がインストーラーとガイドを検証し、パックを展開してから `web/` のみを公開します。サブディレクトリで動くようにサイト内のリンクは相対パスを使います。
