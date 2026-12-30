# TamaPoke Ultimate のクレジット

[English](CREDITS.md) · [日本語のトップページ](README.ja.md)

ホームでの散歩と遠近感、自然環境の演出、背景パックの構成は
[botero50 Fun Pack 1.71](https://github.com/botero50/TamaPoke/commit/6d8c81d)
を参考にしました。コードの MIT 表記は [LICENSE](LICENSE) にあります。
既存の生息地36枚と特別な背景12枚に、[独自の描画プログラム](tools/biome_art.py)
で制作した風景7枚を追加しました。Fun Pack の元の PNG は収録していません。

短期旅行と長期旅行、共通の旅の図鑑は、[MuMuu](https://github.com/Mu-Muu/TamaPoke) の毎日旅をする仕組みから着想を得ました。Ultimate 独自の地形、色、ランドマークと地名を組み合わせて 201 の旅先を生成します。追加の地図ファイルは不要です。

この文書は出典と変更内容を日本語で説明します。リンク先のライセンス本文と著作権表示もあわせてお読みください。

## プロジェクトの系譜

出発点は [botero50/TamaPoke](https://github.com/botero50/TamaPoke/tree/0b189ad) の Fun Pack 1.70 です。日々のお世話、手持ち、ボックス、バトルは socquique と DylanPDao の系譜を引き継いでいます。Ultimate の「旅の記録」は ShadowEnemyx の歩数目標と Mu-Muu の旅の手帳を参考に、旅、大会、ジムへの道をまとめたものです。画面とプレイガイドは Ultimate 用に設計しました。

- [Precious Edition 9424e31](https://github.com/foulusama37/TamaPoke/tree/9424e319a36f1b2130272e00dd653dc938b72804) の発掘処理を `mina.cpp` と `mina.h` に取り入れました。タイルと報酬は Ultimate の持ち物に対応します。QMI8658 のドライバー選択と I²C アドレス確認も同版を参考にしています。[MIT 表示](LICENSE-Precious)
- 全国図鑑810～1025番は同版の [図鑑の抜粋](third_party/precious/dex_810_1025.inc) と [習得表](third_party/precious/learnsets.csv) を使い、タイプ、能力、わざの番号を対応付けました。
- 進化条件の種類、なつき度、昼夜の時間帯は [ShadowEnemyx](https://github.com/ShadowEnemyx/TamaPoke/tree/b91a02e)、進化用の道具は Precious Edition を参考にしています。`tools/evolutions.csv` と `tools/evolution_items.csv` は [PokéAPI のデータ](https://github.com/PokeAPI/pokeapi/tree/master/data/v2/csv) を基にした表です。地方の姿を統合し、489番から490番への経路を残し、時刻、旅、動き、バトルに合わせて条件を調整しました。
- 傾きの方向は Waveshare の [1.75](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75) と [2.06](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-2.06) の Gravitysphere デモを参考にしました。基準姿勢の補正と移動判定は Ultimate 独自の実装です。

## 画像とトレーナー

- 741番と810～1025番に関する377ファイルは [Mu-Muu 7c84ddb](https://github.com/Mu-Muu/TamaPoke/tree/7c84ddb050e6c67209c5c85526b579693cd95cb5/tools/sdcard/mons) から取り入れました。SpriteCollab の作者情報は下記の一覧にあります。1.6.0 と 1.7.0 では不足していた42種を番号付きのマークで表示していました。1.7.0 の11種の色変更は [pack_shinies.py](tools/pack_shinies.py) に記載しています。
- 1.7.1 では Precious Edition のシートから [42種の先頭フレーム](third_party/precious/frames.json) を取り入れ、動きと色違いを追加しました。元のプロジェクトは Pokémon Añil を出典としています。
- [トレーナー画像](third_party/precious/leaders.json) は同版の `art.h` と名前で照合しました。生成元に記載された出典は Pokémon Añil、Unbreakable Ties、Bulbagarden Archives です。上半身を切り出し、フラッシュ容量に合わせて色数を減らしました。これらは SpriteCollab とは別の素材です。
- ガラルとパルデアの対戦相手は [Mu-Muu](https://github.com/Mu-Muu/TamaPoke/blob/7c84ddb050e6c67209c5c85526b579693cd95cb5/gyms.h) と Precious Edition のジム表を参考にしています。Ultimate で地方ごとの編成とレベルを調整し、バッジをデザインしました。

## ソフトウェアとフォント

| 用途 | 著作者・出典 |
|---|---|
| 2.06 インチのタッチ処理 | Xk_w の Arduino_DriveBus 1.0.1。Waveshare サンプル由来。[GPLv3](third_party/Arduino_DriveBus/LICENSE) |
| ブラウザからの書き込み | ESPHome の [ESP Web Tools 10.4.0](https://www.npmjs.com/package/esp-web-tools/v/10.4.0) の配布モジュール。[Apache 2.0](web/vendor/esp-web-tools@10.4.0/LICENSE) |
| 日本語・韓国語・簡体字中国語などの表示 | [Fusion Pixel Font 2026.09.25](https://github.com/TakWolf/fusion-pixel-font/releases/tag/2026.09.25) の12ピクセル等幅 BDF から使用文字を抽出。Unifont、WenQuanYi などを含む[原典と利用条件](third_party/fusion-pixel) |
| UI の欧文書体 | [Fredoka](https://fonts.google.com/specimen/Fredoka)、[Nunito](https://fonts.google.com/specimen/Nunito)、SIL OFL 1.1 |
| エミュレーターの 5×7 フォント | [Adafruit_GFX](https://github.com/adafruit/Adafruit-GFX-Library)、© 2012 Adafruit Industries、BSD |
| 描画と電源・センサー | [Arduino_GFX](https://github.com/moononournation/Arduino_GFX)、Lewis He の [SensorLib](https://github.com/lewisxhe/SensorLib) と [XPowersLib](https://github.com/lewisxhe/XPowersLib) |

## バトルとジム

野生の出会いとトレーナー戦には ShadowEnemyx と Precious Edition を参考にしました。ジムやリーグの相手の名前と地名は [MuMuu のデータ](https://github.com/Mu-Muu/TamaPoke/blob/7c84ddb/tools/gyms_data.json) と [PokéAPI の地名](https://github.com/PokeAPI/pokeapi/blob/master/data/v2/csv/location_names.csv) を Ultimate の対戦順に合わせて調整しました。ポルトガル語名がない場合は国際表記を使います。

欧州各言語の名前と地名の照合には、[WikiDex](https://www.wikidex.net/wiki/L%C3%ADder_de_gimnasio), [Poképédia](https://www.pokepedia.fr/Champion_d%27Ar%C3%A8ne), [Pokémon Central](https://wiki.pokemoncentral.it/Capopalestra), [Bisafans Galar](https://www.bisafans.de/spiele/editionen/schild-schwert/arenen.php) / [Paldea](https://www.bisafans.de/spiele/editionen/karmesin-purpur/arenaleiter.php) を参照しました。

## 名前、わざ、タイプ

全国図鑑1～1025番の名前、わざ名、タイプ名、基本 PP は [PokéAPI の同梱 CSV とライセンス](third_party/pokeapi/LICENSE.md) に基づきます。日本語は言語 ID 1 の表記を使います。ポルトガル語の種名は英語と共通です。ブラジル向けのわざ名は [GameInfo](https://pokemon.gameinfo.io/pt-br/moves) と [Sir の翻訳一覧](https://sircharizard.blogspot.com/2017/08/localizacao-pokemon-movimentos.html) を参照しました。進化用の道具には日本語とポルトガル語の表示名を追加しています。

セーブとバトルのわざ ID は従来どおりです。威力が固定されていないサイコウェーブは本作の固定値を使い、PP とためるわざの処理は Precious Edition と照合しました。[再生成の手順](docs/BUILD.ja.md)も参照してください。

## GPS、現地時刻、天気

- 1.75-G は Waveshare の配線情報と Quectel LC76G の I²C 仕様を参照しています。転送中断からの復旧と128バイト読み出しは [Dragon Detector](https://github.com/valleytechsolutions/Dragon-Detector/blob/346a07f188d4818edbbb83abadca7e377704ab48/firmware/src/wardrive.cpp) を参考にしました。[MIT 表示](LICENSE-Dragon-Detector)
- [tz-lookup 11.8.0](https://github.com/photostructure/tz-lookup) の地理索引を変換しています。[CC0](third_party/tz-lookup/LICENSE)。元データは timezone-boundary-builder と [OpenStreetMap の貢献者](https://www.openstreetmap.org/copyright) によるものです。時差表はビルド環境の [IANA データベース](https://www.iana.org/time-zones) に基づきます。
- [Open-Meteo](https://open-meteo.com/en/docs) が現在の天気と予報を提供します。位置共有が有効で最近の GPS 位置がないときは [ipwho.is](https://ipwhois.io/documentation) で公開 IP から位置を推定します。HTTPS 接続には ISRG と Google Trust Services の公開ルート証明書を使用します。
- 都市索引は [GeoNames cities15000](https://www.geonames.org/export/)（[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)）を抽出して座標を丸め、ラテン文字、韓国語、日本語の表示名を設定しています。元データは `third_party/geonames/cities15000.zip` です。

## Fun Pack から引き継いだ謝辞

[Quique Tortosa](https://github.com/socquique/TamaPoke) が制作した初期のファームウェア、画像変換、6言語の UI、ES8311 の音声処理、インストーラーが土台です。[Dylan Dao](https://github.com/DylanPDao/TamaPoke) のフォークも経由しています。Cheng Ren が管理する Fun Pack では、わざを使うバトル、ジム、手持ち、ボックス、通信、セーブのバックアップ、音源、386種への拡張が加わりました。当時の MIT 表示は [LICENSE](LICENSE) にあります。

| 開発段階 | 主な貢献と参考資料 |
|---|---|
| 39～40 | オリジナル版の時計と消灯処理、[eperdeme](https://github.com/eperdeme/TamaPoke) の停電対策、[tubiana](https://github.com/tubiana/TamaPoke) の音声処理、[AlteSocke](https://github.com/AlteSocke/TamaPoke) の警告音、[danielberndt](https://github.com/danielberndt/TamaPoke) の夜間設定、cren と ShadowEnemyx の歩数目標 |
| 41～42 | tubiana のジム背景生成とタイプ対応表。© 2026 Quique Tortosa, Dylan Dao and Thibault Tubiana、MIT。AlteSocke のお世話と終了表示、eperdeme のバックアップ確認、crenberries428 の通信維持と版表示、原作者と ajtudela のタイマー、画像検証、転送再開、タッチ処理 |
| 43～44 | crenberries428 の歩数目標、ShadowEnemyx の称号と捕獲ボーナス、[nzlov](https://github.com/nzlov/TamaPoke) と eperdeme の野生遭遇の計算式 |
| 45～46 | [Spocky2024](https://github.com/Spocky2024/TamaPoke_MrsSpock) の旅の発想。物語と実装は独自。alexandru-core、nzlov、ShadowEnemyx、Bittersweet1987 の数字合わせ、ブロック崩し、隠しゲーム、モーション操作 |
| その他 | Mu-Muu の待機時計、USB 給電中のお世話、省電力、電池曲線、大会、メガシンカ、訓練の実、鉱山、地方の風景。景色は ComfyUI と DreamShaper 8 を使用し、生成条件は [gen_scenery.py](tools/gen_scenery.py) に記載 |

## 素材の権利と利用条件

本作は個人で楽しむための非公式・非営利プロジェクトです。ポケモンに関する名称、デザイン、キャラクターの権利は Nintendo、Game Freak、The Pokémon Company など各権利者に帰属します。各社との提携や公認はありません。

- **スプライト**　[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab) の作者による作品には CC BY-NC 4.0 が適用されます。種別・作者別の情報は [tracker.json](https://github.com/PMDCollab/SpriteCollab/blob/master/tracker.json) をご確認ください。商用再配布はできません。原文では、公開時にコードとスクリプトを配布し、利用者が原典から準備する方法を推奨しています。
- **主人公と鳴き声**　`avatars.h` は [pret/pokered](https://github.com/pret/pokered) の8人分の先頭フレームを16×16で色変換したものです。`cries.h` は同資料と [pret/pokecrystal](https://github.com/pret/pokecrystal) の1～251番の音程や長さを音符列として扱います。原文では両者の再配布許諾がないことを明記しています。ジムの編成は同資料や [pret/pokeemerald](https://github.com/pret/pokeemerald) と照合しています。
- **背景**　`tools/backs/` の昼夜12枚は出典未確認です。ジム8枚は tubiana のコードで生成しています。
- **バッジ**　カントーからイッシュまでは Stephen Griffiths の [pokemon-badges](https://github.com/SteGriff/pokemon-badges)（2011年、CC BY 3.0）の SVG を基にしています。カロスは [MarillTachiquin の作品](https://www.deviantart.com/marilltachiquin/art/Simple-Kalos-Region-Badges-Pokemon-X-Y-410369360) から各バッジを切り出して32×32に変換しています。作者はクレジット表記を求め、ページには CC BY-NC-ND 3.0 の表記もあります。配布時にはバイナリにも必要な表示を添え、加工と再配布の条件を確認してください。

各版での詳細な経緯、引用、著作権表示は[原文](CREDITS.md)に残しています。
