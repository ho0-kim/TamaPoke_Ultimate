# Build and verification

Arduino CLI와 Python 3을 사용합니다. 최초 ESP32 코어 및 라이브러리 설치에는 인터넷이 필요합니다. 보드별 소스는 `build/` 아래에 Arduino가 요구하는 이름으로 준비됩니다.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@3.3.10 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli lib install "GFX Library for Arduino@1.6.9" "SensorLib@0.5.1" "XPowersLib@0.3.3" "U8g2@2.36.19"
bash tools/build_web.sh 175
```

실험용 2.06 모델은 같은 도구와 저장소에 포함된 `third_party/Arduino_DriveBus`를 사용합니다.

```sh
bash tools/build_web.sh 206
```

- `python3 tools/unpack_sd.py`로 팩을 푼 뒤 `HOST_ONLY=1 bash tools/emu/tests/run.sh`로 호스트 테스트를 실행합니다. 뒤에 `passport`를 붙이면 여행 기록·발굴·도감만 검사합니다.
- `python3 tools/check_installer.py`는 웹 모듈과 팩, 두 보드의 플래시 배치, 버전, 저장 파일 검사기를 확인합니다. 웹과 Python의 USB 전송 실패도 모의 검사합니다. Node.js 18 이상이 필요합니다.

### 독립 빌드 확인

`python3 tools/check_standalone.py`는 Git 인덱스에 등록된 파일만 임시 폴더로 복사합니다. 다른 체크아웃이나 기존 빌드 폴더 없이 데이터 생성, 웹 설치기, 팩 추출, 에뮬레이터 도감 렌더링을 검사합니다. `--firmware`를 붙이면 두 모델의 펌웨어도 새로 빌드합니다. 작업 폴더의 파일과 연결된 기기는 변경하지 않습니다.

### 데이터 재생성

전투 배경 20장은 펌웨어에 무손실 압축해 저장합니다. 1.7.2에서 1.7.3으로 업데이트할 때는 microSD 팩을 다시 전송할 필요가 없습니다. 배경 원본은 `tools/backs/`에 있습니다. `python3 tools/gen_backs.py`로 `backs.h`를 재생성하고 `HOST_ONLY=1 bash tools/emu/tests/run.sh arena`로 모든 배경의 RGB565 픽셀을 검사하세요.

빌드에 필요한 헤더는 이미 포함돼 있습니다. 신규 종의 원본 데이터와 학습표는 `third_party/precious/`에 있습니다. 도감과 여행 기록이 공유하는 표는 `python3 tools/gen_dex.py`로, 기술과 서식지는 `python3 tools/gen_moves.py`, `python3 tools/gen_habitats.py`로 갱신합니다. 진화 경로는 `tools/evolutions.csv`, 도구와 8개 언어의 이름은 `tools/evolution_items.csv`에 있습니다. 기존 도구 ID는 세이브의 보유 칸이므로 새 번호를 뒤에 추가하세요. 규칙을 바꾼 뒤 도감과 기술을 다시 생성하고 `python3 tools/gen_evolutions.py`와 `python3 tools/gen_cjk.py`를 실행하세요. 아래 명령으로 기존 헤더와 비교하세요.

```sh
python3 tools/gen_dex.py --check
python3 tools/gen_evolutions.py --check
python3 tools/gen_species_names.py --check
python3 tools/gen_move_names.py --check
python3 tools/gen_cjk.py --check
```

이름과 글꼴도 `--check`를 빼면 갱신됩니다. 도시와 시간대는 각각 `python3 tools/gen_weather_places.py`, `python3 tools/gen_timezones.py`로 재생성합니다. 시간대 계산에는 Python 3.9 이상과 시스템의 IANA 시간대 데이터가 필요합니다. 시스템 데이터 버전에 따라 결과가 달라질 수 있습니다.

원본 소재를 새로 수집하는 `pack_pmd.py`, `gen_avatars.py`, `gen_badges.py`, `gen_music.py`, `gen_cries.py` 등과 외부 대조 도구 `verify_rosters.py`는 선택 사항이며 외부 사이트에 접속합니다. 일반 빌드·설치·테스트는 포함된 결과물을 사용합니다. 인터넷 시각과 날씨 조회에는 네트워크가 필요합니다.

## Player guide

Run commands from the project root. The site serves static files from `web/`.
Open `web/guide/index.html` directly to read offline. Use the local server in the README for USB installation.

- `python3 tools/gen_guide.py` extracts the device labels, regions, minigames, and battle data. Run it after editing the guide or firmware tables.
- `bash tools/make_screens.sh` captures all supported languages from disposable emulator saves. It requires SDL2.
- `python3 tools/check_standalone.py --firmware` tests the staged files in isolation and builds both boards.
