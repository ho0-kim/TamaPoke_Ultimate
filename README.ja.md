# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · **日本語** · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate は、ポケモンファンによる非公式・非営利のプロジェクトです。**

## いつもの散歩に、小さな相棒を

朝ごはんの時間に最初のタマゴをかえしたら、昼の散歩で発掘券を集めましょう。夜は育てた仲間とジムに挑戦。明日も同じ相棒と過ごすか、新しいタマゴを迎えるかはあなた次第です。

<img src="web/screens/ja/main.png" width="23%" alt="ホーム"> <img src="web/screens/ja/passport.png" width="23%" alt="旅の記録"> <img src="web/screens/ja/btlmoves.png" width="23%" alt="バトル"> <img src="web/screens/ja/gallery.png" width="23%" alt="図鑑">

**ポケモン1,025種 · 9地方 · ミニゲーム36種類 · 9言語**

## 遊び始める

対応ボードは Waveshare ESP32-S3-Touch-AMOLED **1.75インチ / 1.75-G** と 2.06インチ（ベータ版）です。

[![インストール](docs/buttons/install-ja.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=ja)  [![プレイガイド](docs/buttons/guide-ja.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ja)

[進化条件](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ja#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ja#dex) · [わざ検索](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ja#moves)

パソコンの Chrome または Edge でボードを選び、FAT32 の microSD に地方パックを1つ以上転送してください。更新前にセーブをバックアップし、**Erase device** はオフのままにします。

本体の言語はホーム上部の名前をタップして「設定」を開き、左に3回スワイプして「日本語」を選びます。

## パソコンで試す

Windows x64 では、[リリース](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) または [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml) から **TamaPoke-Ultimate-Windows.zip** を入手し、すべて展開して `TamaPoke.exe` を開きます。

macOS では `brew install sdl2` を実行してから [Play.command](Play.command) を開きます。

Linux では `libsdl2-dev` をインストールします。[エミュレーターの使い方](tools/emu/README.ja.md) · [ビルドとテスト](docs/BUILD.ja.md) · [画像とパック](tools/assets/README.ja.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2 --lang 8
```

## 出典

Fun Pack `0b189ad` のソースとインストール用パックを基に、Precious Edition `9424e31` の発掘ルールと図鑑データを取り入れました。

socquique、DylanPDao、ShadowEnemyx、MuMuu などの貢献、参考にした設計、第三者のライセンスは[日本語のクレジット](CREDITS.ja.md)と[原文](CREDITS.md)をご覧ください。コードと画像の利用条件は [LICENSE](LICENSE) に記載しています。
