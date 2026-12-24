# Session Rack

스튜디오 기타 앰프 시뮬레이터입니다 (VST3 / AU / Standalone, JUCE 8).
클래식 앰프 8종, 캐비넷 8종, 마이크 2개, 페달 16종, 랙 이펙트 12종, 그래픽 EQ를 한 플러그인에 담았습니다.

![앰프](docs/amp.jpg)
![캐비넷](docs/cab.jpg)
![페달](docs/pedals.jpg)
![EQ](docs/eq.jpg)
![랙](docs/rack.jpg)

## 다운로드

- **Windows (64비트):** [SessionRack-Windows-Setup.exe](https://github.com/seungbin9180/session-rack/releases/latest/download/SessionRack-Windows-Setup.exe)
- **Mac (Apple Silicon / Intel):** [SessionRack-macOS.pkg](https://github.com/seungbin9180/session-rack/releases/latest/download/SessionRack-macOS.pkg)

설치한 뒤 DAW에서 플러그인을 다시 검색하면 **Session Rack**이 나옵니다. DAW 없이 쓰는 단독 실행 앱도 함께 설치됩니다.

코드 서명이 없어서 처음 실행할 때 경고가 뜹니다.
- Windows: "추가 정보" → "실행"
- Mac: 한 번 열어서 막히면 시스템 설정 → 개인정보 보호 및 보안 → "그래도 열기"

## 화면 구성

위쪽 아이콘으로 페이지를 바꿉니다. 소리는 왼쪽에서 오른쪽 순서로 흐릅니다.

| 페이지 | 내용 |
|---|---|
| PEDALS | 페달 16종 중 최대 6개를 보드에 올립니다. 아래 선반의 그림을 누르면 올라가고, X를 누르면 빠집니다. 페달 몸통을 끌면 순서가 바뀝니다. 풋스위치로 켜고 끕니다 |
| AMP | 아래 사진을 눌러 앰프 선택. TIGHT(저역 단단함), HARMONICS(배음), DEPTH(저역 무게), SAG(눌림) |
| CAB | 아래 사진을 눌러 캐비넷 선택. 마이크 A/B를 끌어서 위치와 거리를 바꿉니다. 외부 IR(WAV) 로드 가능 |
| EQ | 캐비넷 뒤에 걸리는 8밴드 그래픽 EQ(±12 dB). 실시간 스펙트럼을 보면서 조절하고, 아래 버튼으로 자주 쓰는 모양을 바로 부릅니다 |
| RACK FX | 랙 12종 중 최대 6개를 끼웁니다. 빈 칸을 눌러 추가하고, 오른쪽 버튼으로 위아래 이동과 제거를 합니다. 신호는 위에서 아래로 흐릅니다 |

## 페달과 랙

| 페달 | 종류 |
|---|---|
| Sustainer | Compressor |
| Clean Boost | Booster |
| Session Drive | Overdrive |
| Gravel | Distortion |
| Velvet | Fuzz |
| IRON CORE | High Gain |
| Touch Wah | Envelope Filter |
| Sub Octave | Octaver |
| Swirl | Phaser |
| Jet Stream | Flanger |
| Soul Vibe | Rotary Vibe |
| Pulse | Tremolo |
| Blue Tide | Analog Chorus |
| Dusk | Analog Delay |
| Drip | Spring Reverb |
| TONE SHAPER | 3-Band Eq |

| 랙 | 종류 |
|---|---|
| SPACE CHORUS | Stereo Dimension Processor |
| DUAL DELAY 3000 | Stereo Digital Delay |
| STUDIO VERB | Plate Hall Room |
| BUS COMPRESSOR | Stereo Levelling |
| MICRO PITCH | Stereo Detuner |
| HARMONIZER H2 | Dual Voice Pitch Shifter |
| PHASE SWEEP 8 | Eight Stage Stereo Phaser |
| AUTO PAN | Stereo Tremolo |
| ROTARY 122 | Rotating Speaker |
| TAPE ECHO 201 | Magnetic Tape Delay |
| SHIMMER VERB | Octave Reverb |
| STEREO ENHANCER | Low Air Width |

## 앰프

| 이름 | 참고한 계열 | 성격 |
|---|---|---|
| Blackline 65 | Fender Twin / Super Reverb | 유리알 클린 |
| Class A 30 | Vox AC30 Top Boost | 찰랑이는 엣지 |
| Brit 59 | Marshall Plexi | 열린 크런치 |
| Brit 800 | Marshall JCM800 | 미드가 앞서는 록 |
| Santa Cruz OD | Dumble Overdrive Special | 부드럽게 노래하는 드라이브 |
| Mark Lead | Mesa/Boogie Mark IIC+ | 단단한 리드 |
| Rectify 100 | Mesa/Boogie Dual Rectifier | 두꺼운 하이게인 |
| Block 51 | Peavey 5150 | 빠르고 공격적인 하이게인 |

## 캐비넷과 마이크

US 4x10 Open(Super Reverb), UK 2x12 Blue(AC30), UK 4x12 Green(Greenback), US 4x12 V30(Rectifier), Boutique 1x12(EVM12L), US 2x12 Twin, UK 4x12 T75(1960A), Tweed 1x12.
마이크는 Dynamic 57 / 421, Ribbon 121, Condenser 87 / 184 계열입니다.

## 사용법

- 노브: 드래그, 더블클릭하면 기본값
- 가운데 이름을 누르면 프리셋 목록. SAVE로 저장한 톤은 `문서/Session Rack Presets`에 들어갑니다
- 위쪽 화살표로 실행 취소 / 다시 실행. 프리셋을 바꾼 것도 한 번에 되돌립니다 (튜너는 제외)
- A / B로 두 톤을 번갈아 비교합니다. `A > B`는 지금 톤을 다른 쪽에 복사합니다. 두 톤 모두 DAW 프로젝트에 저장됩니다
- 창 오른쪽 아래 모서리로 크기 조절
- 입력은 세게 쳤을 때 INPUT 미터가 주황색에 살짝 닿는 정도가 기준입니다

## 빌드

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DINSTALL_PLUGIN=ON
```
```bash
cmake --build build --config Release
```

`main`에 푸시하면 GitHub Actions가 Windows/macOS 설치 파일을 만들고 검사한 뒤 Releases에 올립니다.

UI 이미지는 전부 `Art/`의 스크립트로 Blender Cycles에서 렌더링한 것입니다.
순서: `layout.py` → `ink.js` → `render.py`, `scenes.py` → `pack.py`. 새 장비는 `layout.py`의 목록 끝에 추가하고 소리를 `Source/Fx.h`에 만듭니다.

## 라이선스와 고지

JUCE는 AGPLv3 또는 상용 라이선스입니다. 배포하려면 둘 중 하나의 조건을 따라야 합니다. 폰트: Barlow Condensed와 DSEG(OFL), Yellowtail(Apache 2.0).
표에 적힌 앰프, 스피커, 마이크 이름은 각 소유자의 상표이며 어떤 계열을 참고했는지 설명하기 위해서만 썼습니다. 특정 연주자나 제조사와 제휴하거나 보증받은 제품이 아니며, 실제 장비를 캡처한 것이 아니라 공개된 장비 정보를 참고해 새로 설계한 소리입니다.
