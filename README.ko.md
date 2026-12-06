# openplayer

[English](README.md)

스피커의 AUX(3.5 mm 라인 입력)에 꽂아 쓰는 작은 무선 오디오 수신기입니다. ESP32 하나로 **AirPlay 2, Spotify Connect, Bluetooth A2DP**를 모두 받고, 마지막으로 재생을 누른 휴대폰이 출력을 가져갑니다.

이 repo에는 직접 만드는 데 필요한 것이 다 들어 있습니다. 펌웨어, PCB(KiCad), 3D 프린팅 케이스입니다.

> **상태: 시제품.** 펌웨어 빌드와 호스트 테스트는 통과합니다. 첫 조립 보드에서 Bluetooth 소리가 나왔고 AirPlay는 한 번 재생됐습니다. Spotify를 켜면 AirPlay가 내부 RAM 부족으로 실패합니다. 하드웨어 대부분은 아직 측정하지 않았습니다. 자세한 내용은 [상태](#상태)를 보세요.

| | |
|---|---|
| MCU | ESP32-WROVER-E-N8R8 (Flash 8 MB, PSRAM 8 MB, Wi-Fi + Bluetooth Classic) |
| DAC | PCM5102A, 3.5 mm 스테레오 라인 출력 (2.1 Vrms) |
| 전원 | USB-C 5 V → eFuse(OVP 5.8 V, 전류 제한) → 3.3 V 벅 + 저잡음 아날로그 LDO. 전원 스위치 없이 꽂으면 켜짐 |
| 보드 | LOVELACE AS-008 rev A, 37 × 41 mm, 4층. USB-C와 AUX가 같은 변, 버튼 1개 |
| 수신 | AirPlay 2 (AAC/ALAC), Spotify Connect (cspot, Ogg Vorbis 320 kbps), Bluetooth A2DP SBC + AVRCP |

## 폴더 구성

```
firmware/               ESP-IDF 5.5 프로젝트(PlatformIO), 웹 UI는 main/www (펌웨어에 포함)
hardware/as-008/        보드: KiCad 프로젝트, Gerber zip, BOM, CPL, 렌더 이미지
hardware/as-008/case/   3D 프린팅 케이스 (STEP + STL)
docs/                   설치와 설정, Spotify, PCM 캡처 API, 기반 코드와 라이선스 (영어)
tests/, tools/          호스트 테스트, 플래시·모니터 스크립트, WAV 캡처
```

## 빌드와 플래시

빌드에는 Python 3.11을 씁니다(ESP-IDF 일부 의존성이 아직 3.14와 맞지 않습니다).

```sh
python3.11 -m venv .venv
.venv/bin/pip install platformio==6.2.0
sh tools/flash.sh            # 펌웨어 + 웹 UI 빌드·플래시
sh tools/monitor.sh          # 시리얼 로그, 115200 bps
```

보드의 CH340N에는 DTR이 없어서 스스로 다운로드 모드에 들어가지 못합니다. 플래시 전에 **버튼을 누른 채 USB를 꽂으세요.** 처음 설치한 뒤에는 웹 UI의 OTA로 업데이트할 수 있습니다. GitHub 릴리스(`fw-v*`)에 이미지가 올라가 있어서, 아무것도 설치하지 않고 Chrome에서 바로 구울 수도 있습니다. 자세한 방법, 첫 부팅 로그, LED 읽는 법은 [docs/FLASHING.md](docs/FLASHING.md)에 있습니다.

| PlatformIO 환경 | 용도 |
|---|---|
| `openplayer` | 기본 펌웨어: AirPlay + Spotify + Bluetooth |
| `openplayer-capture` | 위 기능 + PCM 캡처 API (개발용, PSRAM 사용) |

**업데이트:** 집 Wi-Fi에 연결되면 몇 시간마다 새 펌웨어를 확인하고, 재생하지 않을 때 저절로 설치합니다(웹 UI의 업데이트 칸, [자세히](docs/FLASHING.md#automatic-updates)).

**오래 켜 둘 때:** 스피커는 남은 메모리를 한 시간마다 기록합니다. 재생하지 않은 지 15분이 지났는데 내부 RAM이 10분 넘게 너무 적거나 조각나 있으면, 스스로 다시 켜서(약 10초) 메모리를 모두 되돌립니다. 그런 일이 있었는지는 웹 UI의 '자세히'에 나옵니다.

버튼: 짧게 = 재생/일시정지, 두 번 = 다음 곡, 3초 = Bluetooth 페어링(연결된 폰을 끊고 새 폰을 기다림).

## 첫 설정

1. 처음 켜면 `openplayer-Setup` Wi-Fi에 접속해 `http://192.168.4.1/`을 엽니다. 집의 **2.4 GHz** Wi-Fi를 입력하면 화면에 결과가 나옵니다. 성공하면 설정용 Wi-Fi는 2분 뒤 꺼지고, 이후 웹 UI는 집 Wi-Fi에서 `http://openplayer.local/`(또는 화면에 나온 IP)로 엽니다.
2. **AirPlay**: iPhone/Mac 제어 센터에서 `openplayer`를 고릅니다. 계정이 필요 없습니다.
3. **Bluetooth**: 휴대폰 Bluetooth 목록에서 `openplayer`를 고릅니다(Just Works 페어링, 구형 기기는 PIN `0000`).
4. **Spotify Connect** (기본 꺼짐, Premium 필요): 웹 UI의 Spotify Connect 카드(`http://<보드 IP>/#spotify`)에서 켜고, 본인의 Spotify 개발자 앱 Client ID / Secret을 넣은 뒤 재부팅합니다. 계정에 따라 Spotify가 오디오 키를 거부할 수 있고, 켜 두면 내부 RAM이 줄어 AirPlay 연결이 실패할 수 있습니다. [docs/SPOTIFY.md](docs/SPOTIFY.md)

웹 UI는 같은 Wi-Fi에서 `http://openplayer.local/`로 엽니다. 일부 Android 폰이나 멀티캐스트를 막는 공유기에서는 `.local` 주소가 안 열리니, 그때는 숫자 주소(예: `192.168.0.42`)를 쓰세요. 설정 결과 화면과 공유기의 기기 목록에 나옵니다. Windows에서는 `http://openplayer/`(NetBIOS)로도 열립니다. 숫자 주소는 공유기가 나눠 주는 것이라 보통 그대로지만 공유기를 다시 켜면 바뀔 수 있습니다. 고정하려면 공유기의 DHCP 설정에서 스피커에 주소를 예약하세요.

**지금 재생 중**을 전체화면으로 열면 앨범 커버와 그 색으로 움직이는 화면이 나옵니다. AVRCP Cover Art를 지원하는 Bluetooth 폰은 커버를 직접 보내 줍니다. 그 밖에는 휴대폰이 공개 데이터베이스 MusicBrainz / Cover Art Archive에서 앨범을 찾고, 거기서 받은 장르로 움직임의 빠르기를 정합니다. 스피커가 소리를 보내지는 않으므로 박자가 아니라 곡의 분위기를 따라갑니다.

게스트 네트워크의 기기 격리나 mDNS 차단이 있으면 AirPlay·Spotify에서 기기가 보이지 않습니다.

## 소스 전환 규칙

- 한 번에 한 소스만 재생합니다. 재생 태스크 하나만 I2S에 쓰고, 소스는 `audio_source.c`의 출력 잠금 아래에서만 바뀝니다.
- **명시적인 재생 요청이 출력을 가져옵니다.** AirPlay 재생, Spotify 재생/재개, Bluetooth AVRCP "playing"이 해당합니다. 이전 소스에는 일시정지를 요청하고 대기 중인 PCM은 버립니다.
- Bluetooth 스트림이 열리기만 한 경우(알림음, 키보드 소리)에는 다른 소스의 출력을 뺏지 않습니다. 1.5초 이상 소리가 이어져야 합니다.
- Bluetooth가 연결돼 있어도 AirPlay와 Spotify는 계속 검색됩니다. 48 kHz A2DP는 I2S 클럭을 바꿔서 리샘플링 없이 출력합니다.

## 보드

[hardware/as-008](hardware/as-008/README.md)에 KiCad 10 프로젝트, Gerber·드릴 zip, JLCPCB 조립 주문용 BOM과 부품 좌표 파일이 있습니다. 주문과 첫 보드 확인 순서는 [BRINGUP.md](hardware/as-008/BRINGUP.md)에 있습니다.

펌웨어가 쓰는 핀(PCB로 고정): I2S BCK GPIO21, DIN GPIO19, LRCK GPIO18, DAC 소프트 뮤트(XSMT, LOW = 뮤트) GPIO22, 상태 LED GPIO23, 버튼 GPIO0(다운로드 스트랩 겸용).

## 케이스

[hardware/as-008/case](hardware/as-008/case/README.md)에 FDM 프린터로 뽑는 두 조각 케이스의 STEP·STL 파일이 있습니다. 버튼 캡은 상판과 한 번에 출력되고, M2 나사와 너트 4개로 닫습니다.

## 테스트

```sh
sh tools/test_host.sh
```

호스트 테스트는 AirPlay/Spotify/Bluetooth 사이의 출력 전환, PCM FIFO 경계, 캡처와 44.1/48 kHz 전환, Spotify 폼 파싱, WAV 저장, OTA 업로드 처리를 확인합니다. DAC 없이 음질을 보려면 `openplayer-capture` 빌드에서 출력 PCM을 WAV로 받을 수 있습니다: `python3 tools/capture.py http://<보드 IP> --seconds 3 -o capture.wav` ([캡처 API](docs/CAPTURE_API.md)는 인증이 없으니 믿을 수 있는 로컬 네트워크에서만 쓰세요).

## 상태

- 펌웨어 0.3.x 빌드 성공, 호스트 테스트 전체 통과.
- 첫 AS-008 조립 보드(펌웨어 0.3.8까지): 플래시, 부팅, Wi-Fi 설정, 웹 UI 동작. Bluetooth A2DP가 DAC로 재생됨. AirPlay는 한 번 재생됐지만, Spotify가 연결된 상태에서는 내부 RAM 부족으로 세션을 열지 못함. Spotify는 로그인은 되지만 테스트 계정에서 곡 재생이 "audio key refused"로 실패.
- 아직 측정 안 함: 전원 레일, 라인 출력 잡음과 좌우 순서, 팝 노이즈, Wi-Fi/Bluetooth 공존 시 끊김, 장시간 안정성, 출력한 케이스의 조립.

## 라이선스

- **하드웨어**(`hardware/`의 보드와 케이스): [CC BY-NC-SA 4.0](hardware/LICENSE). Lovelace Inc.를 표시하면 비상업 목적으로 만들고, 고치고, 공유할 수 있습니다. 고친 설계를 공유할 때는 같은 라이선스를 써야 하고, 상업적으로 쓰려면 허락이 필요합니다.
- **openplayer를 위해 새로 쓴 코드**(웹 UI, 자동 업데이트, 커버, 메모리 감시, 소스 전환, PCM FIFO/녹음, 도구와 테스트): [PolyForm Noncommercial 1.0.0](LICENSES/PolyForm-Noncommercial-1.0.0.md). 개인 공부, 취미, 학교나 비영리 기관에서는 무료로 쓸 수 있고 상업적 사용은 안 됩니다. 저작권 표시를 남겨야 합니다: `Required Notice: Copyright Lovelace Inc. (https://lovelace-research.com)`.
- **펌웨어 전체**: 라이선스가 서로 다른 코드가 섞여 있습니다. **AirPlay 기반 코드는 비상업적 사용만 허용**하고, cspot(Spotify)은 GPLv3입니다. 직접 만들어 쓰는 것은 괜찮지만, 권리자의 허가 없이 판매할 수는 없습니다.

[LICENSE.md](LICENSE.md)와 [docs/UPSTREAM.md](docs/UPSTREAM.md)를 보세요.
