# TamaPoke Ultimate

[English](README.md) · **한국어** · [日本語](README.ja.md) · [简体中文](README.zh-CN.md) · [Español](README.es.md) · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md)

> **TamaPoke Ultimate는 포켓몬 팬들이 만든 비공식·비상업적 프로젝트입니다.**

## 매일 산책길에 함께하는 작은 파트너

아침에 첫 알을 깨우고, 점심 산책으로 발굴권을 모으세요. 저녁엔 직접 키운 팀으로 체육관에 도전해 보세요. 내일도 같은 파트너와 지낼지, 새 알을 받을지는 직접 고릅니다.

<img src="web/screens/ko/main.png" width="23%" alt="홈"> <img src="web/screens/ko/passport.png" width="23%" alt="여행 기록"> <img src="web/screens/ko/btlmoves.png" width="23%" alt="배틀"> <img src="web/screens/ko/gallery.png" width="23%" alt="도감">

**포켓몬 1,025종 · 9개 지역 · 미니게임 36종 · 9개 언어**

## 바로 시작하기

Waveshare ESP32-S3-Touch-AMOLED **1.75″ / 1.75-G** · 2.06″ (β)

[![설치하기](docs/buttons/install-ko.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/?lang=ko)  [![플레이 가이드](docs/buttons/guide-ko.svg)](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ko)

[진화 조건](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ko#evolution) · [DEX 1025](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ko#dex) · [기술 검색](https://ho0-kim.github.io/TamaPoke_Ultimate/guide/?lang=ko#moves)

컴퓨터의 Chrome 또는 Edge에서 보드를 고르고 FAT32 microSD에 지역 팩을 한 개 이상 설치하세요. 업데이트 전에는 먼저 백업하고 **Erase device**를 해제하세요.

## 컴퓨터에서 체험하기

Windows x64 · [릴리스](https://github.com/ho0-kim/TamaPoke_Ultimate/releases) 또는 [Actions](https://github.com/ho0-kim/TamaPoke_Ultimate/actions/workflows/windows.yml)에서 **TamaPoke-Ultimate-Windows.zip**을 받아 전체 압축을 풀고 `TamaPoke.exe`를 실행하세요. 기본 언어는 영어이며 설정에서 한국어를 선택할 수 있습니다.

macOS · `brew install sdl2` → [Play.command](Play.command)

Linux · `libsdl2-dev` · [SDL2 에뮬레이터](tools/emu/README.md) · [빌드와 검사](docs/BUILD.md)

```sh
python3 tools/unpack_sd.py
bash tools/emu/build.sh
tools/emu/tamapoke-emu --scale 2
```

## 출처

Fun Pack `0b189ad`의 소스와 설치 팩을 기반으로 합니다. Precious Edition `9424e31`의 채굴 규칙과 도감 데이터를 적용했습니다. socquique, DylanPDao, ShadowEnemyx, MuMuu의 기여와 참고한 설계는 [CREDITS.md](CREDITS.md)에 정리했습니다. 코드와 스프라이트의 사용 조건은 [LICENSE](LICENSE), 포함한 라이브러리와 데이터의 개별 라이선스는 [CREDITS.md](CREDITS.md)를 참고하세요.
