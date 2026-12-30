# TamaPoke Ultimate

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md) · **简体中文** · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate 是由宝可梦爱好者制作的非官方、非商业性项目。**

## 每天陪你散步的口袋伙伴

早餐时孵化第一颗蛋，午间散步收集挖掘券，晚上带着亲手培养的队伍挑战道馆。明天继续陪伴老朋友，还是领取新蛋，由你决定。

<img src="web/screens/zh/main.png" width="23%" alt="主页"> <img src="web/screens/zh/passport.png" width="23%" alt="旅行记录"> <img src="web/screens/zh/btlmoves.png" width="23%" alt="对战"> <img src="web/screens/zh/gallery.png" width="23%" alt="图鉴">

**1,025 种宝可梦 · 9 个地区 · 36 款小游戏 · 9 种语言**

## 开始游戏

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![安装固件](docs/buttons/install-zh.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=zh)  [![游戏指南](docs/buttons/guide-zh.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=zh)

[进化](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=zh#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=zh#dex) · [招式查询](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=zh#moves)

在电脑 Chrome 或 Edge 中选择设备，向 FAT32 卡安装至少一个地区包。更新前备份，不要勾选 **Erase device**。

## 电脑试玩

Windows x64 · 从[发布页](https://github.com/ho0-kim/TamaPoke_Ultimate/releases)或 [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml) 下载 **TamaPoke-Ultimate-Windows.zip**，全部解压后运行 `TamaPoke.exe`。

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 模拟器](tools/emu/README.md) · [编译与测试](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## 来源

基于 Fun Pack `0b189ad` 的源码和安装包，采用 Precious Edition `9424e31` 的挖矿规则和图鉴数据。

贡献、设计参考及第三方许可 · socquique, DylanPDao, ShadowEnemyx, MuMuu · [CREDITS.md](CREDITS.md)

代码和素材使用条款 · [LICENSE](LICENSE)
