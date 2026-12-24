# Session Rack

랙 형식의 스튜디오 기타 앰프 시뮬레이터입니다 (VST3 / AU / Standalone, JUCE 8).
80~90년대 LA 세션 랙 톤과 서울 세션 톤, 두 갈래의 소리를 한 랙에서 만듭니다.

![Session Rack](docs/screenshot.png)

## 신호 흐름

`IN → Gate → Comp → Boost → Drive → 3채널 튜브 프리앰프 → 파워앰프(sag) → 캐비넷+마이크 → Chorus → Dual Delay → Reverb → OUT`

| 랙 | 내용 |
|---|---|
| FRONT END | 콤프, 클린 부스터, 오버드라이브, 노이즈 게이트 |
| SESSION TUBE | Clean / Crunch / Lead. 톤스택은 실제 회로식, 게인단은 바이어스가 움직이는 삼극관 모델, 4배 오버샘플링 |
| CABINET ROOM | 캐비넷 4종 × 마이크 3종. 창 안의 마이크를 끌면 위치와 거리가 바뀝니다. 외부 IR(WAV) 로드 가능 |
| SPACE CHORUS | 1~4 모드 디멘션 계열 스테레오 코러스 |
| DUAL DELAY 3000 | 좌우 독립 타임, 템포 싱크, 탭 템포 |
| STUDIO VERB | 플레이트 / 홀 / 룸 |

## 사용법

- 노브: 위아래로 드래그, Shift+드래그는 미세 조절, 더블클릭은 기본값
- 가운데 이름을 누르면 프리셋 목록. SAVE로 저장한 톤은 `문서/Session Rack Presets`에 들어갑니다
- 창 오른쪽 아래 모서리로 크기 조절
- 입력은 세게 쳤을 때 IN 미터가 주황색에 살짝 닿는 정도가 기준입니다

## 빌드

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DINSTALL_PLUGIN=ON
```
```bash
cmake --build build --config Release
```

`.github/workflows/build.yml`이 Windows와 macOS용 파일을 자동으로 만듭니다 (Actions 탭 → 실행 결과 → Artifacts).
macOS 빌드는 공증(notarize)되지 않아 처음 열 때 차단될 수 있습니다.

UI 이미지는 전부 `Art/`의 스크립트로 Blender Cycles에서 렌더링한 것입니다.
순서: `layout.py` → `ink.js` → `render.py` → `pack.py`.

## 라이선스와 고지

JUCE는 AGPLv3 또는 상용 라이선스입니다. 배포하려면 둘 중 하나의 조건을 따라야 합니다. 폰트: Barlow Condensed와 DSEG(OFL), Yellowtail(Apache 2.0).
특정 연주자나 제조사와 제휴하거나 보증받은 제품이 아니며, 실제 장비를 캡처한 것이 아니라 공개된 장비 정보를 참고해 새로 설계한 소리입니다.
