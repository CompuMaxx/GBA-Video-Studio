<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="플랫폼">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="라이선스">
</div>

## GBA Video Studio

**GBA Video Studio**는 **Game Boy Advance**에서 비디오를 변환하고 재생하기 위한 데스크톱 애플리케이션입니다. 모든 비디오 파일을 `.gba` ROM으로 변환하여 하드웨어 또는 에뮬레이터에서 직접 재생할 수 있으며, 트리밍, 미리보기 및 모든 인코딩 매개변수 구성을 위한 완전한 시각적 편집기를 제공합니다.

> ⚠️ GBA 하드웨어용 비디오 인코딩을 정밀하게 제어해야 하는 GBA 개발자 및 ROM 해커를 위해 설계되었습니다.

---

## 🌐 번역

이 README는 다음 언어로 제공됩니다:

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ 기능

- **비디오를 GBA로 변환**
  - 모든 비디오 파일을 재생 가능한 GBA ROM으로 변환합니다.
  - GOP별 VQ 코드북 압축을 사용한 YUV444 색 공간.
  - 밴딩을 줄이기 위한 선택적 Floyd-Steinberg 디더링.
  - 인코딩 전 레터박스, 늘이기 또는 사용자 정의 크롭.

- **시각적 편집기**
  - 완전한 재생 제어 기능으로 모든 비디오 파일을 로드하고 미리봅니다.
  - 선택한 범위만 인코딩하기 위해 시작/종료 마커를 설정합니다.
  - 레터박스와 크롭이 적용된 실시간 GBA 출력 미리보기(240×160).

- **인코딩 프로필(프리셋)**
  - 6개의 내장 프리셋: 기본, 균형, 고품질, 저 FPS, 빠른 인코딩, 오디오 없음.
  - 사용자 정의 프리셋 저장, 다시 로드 및 관리.
  - 전체 매개변수 제어: FPS, 코드북 크기, K-means 반복 횟수, I-프레임 간격, 움직임 보상 등.

- **오디오 지원**
  - **PCM**: 8비트 부호 모노, 샘플 레이트 6500–44100 Hz. 전체 탐색 지원.
  - **ADPCM**: IMA ADPCM 4비트(~50% 작음), GBA 친화적 레이트에 스냅. 탐색 비활성화.
  - 볼륨 조정 및 무음 모드.

- **디컴파일 프로젝트 통합**
  - pret 프로젝트(pokefirered, pokeemerald 등)에 사용할 준비가 된 `video.c`, `video.h` 및 바이너리 에셋을 출력합니다.
  - 구성 가능한 스킵 키(`VIDEO_SKIP_KEY`).
  - 통합 단계는 [`INTEGRATION.kor.md`](INTEGRATION.kor.md)를 참조하세요.

- **다국어 UI**
  - 18개 언어를 지원합니다. 재시작 없이 런타임에 언어를 변경할 수 있습니다.

- **내보내기 후 작업**
  - 인코딩 완료 후 종료, 절전, 최대 절전, 잠금, 로그오프 또는 종료를 선택적으로 실행합니다.

---

## 🖼️ 스크린샷

<p align="center"><img width="1104" height="806" src="../assets/readme/kor_interface.png" alt="이미지" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="이미지" /></p>

---

## 🔄 작동 방식

변환 파이프라인은 고성능 비디오 인코딩에 최적화되어 있으며, 병렬 처리와 메모리 매핑(`memmap`)을 활용하여 RAM 누적 없이 대용량 비디오 파일을 처리합니다.

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. FFmpeg 사전 트랜스코드]
    B --> C[2. 프레임 추출]
    C --> D[3. GOP 병렬 처리]
    D --> E[4. 프레임 병렬 인코딩]
    E --> F[5. 오디오 추출 및 적응]
    F --> G[6. devkitPro 빌드]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ 파이프라인 상세

#### 1. FFmpeg 사전 트랜스코드

* **지오메트리:** 선택적 크롭 $\rightarrow$ **240×160**으로 강제 리사이즈(레터박스 또는 늘이기 지원).
* **타이밍:** 정확한 GBA 네이티브 FPS 목표로 프레임 레이트 변환.
* **트리밍:** 선택적 시작 시간 매개변수를 통한 정밀 타임라인 탐색.

#### 2. 프레임 추출 및 색상 관리

* **색 공간:** **YUV444** 색 공간으로 직접 추출.
* **디더링:** 최적의 15비트 색상 표현을 위한 선택적 **Floyd-Steinberg** 공간 오차 확산.
* **메모리 사용량:** 프레임은 디스크 기반 `memmap` 매트릭스로 직접 스트리밍되어, 몇 시간 분량의 비디오에서도 **0% RAM 누적**을 보장합니다.

#### 3. GOP(그림 그룹) 처리 `병렬`

* **세분화:** 비디오는 하나의 **I-프레임**과 여러 **P-프레임**으로 구성된 독립적인 GOP로 분할됩니다.
* **양자화:** **K-means** 클러스터링 알고리즘을 사용하여 GOP별로 지역화된 VQ(벡터 양자화) 코드북을 훈련합니다.
* **최적화:** 코드북은 구조적 사용 빈도에 따라 자동으로 정렬되어 인덱싱 오버헤드를 최소화합니다.

#### 4. 프레임 인코딩 `병렬`

* **I-프레임:** 로컬 VQ 코드북과 결합된 전체 프레임 공간 데이터를 사용하여 인코딩됩니다.
* **P-프레임:** 이전 프레임에 대한 델타 블록(변경된 영역)과 움직임 벡터만 저장하는 시간적 압축.

#### 5. 오디오 추출 및 적응성

* **PCM 모드:** 선택한 샘플 레이트에서 선명하고 압축되지 않은 모노 부호 8비트 오디오.
* **ADPCM 모드:** 압축된 4비트 IMA ADPCM. 리샘플링 끊김을 방지하기 위해 수학적으로 가장 가까운 GBA 친화적 재생 레이트로 스냅됩니다.

#### 6. 컴파일

* 에셋 컴파일러는 인코딩된 비디오, 오디오 바이너리 및 재생 엔진 구성 요소를 번들로 묶습니다.
* 모든 것을 독립형 하드웨어 호환 `GBA_Video.gba` ROM으로 링크하기 위해 자동으로 **devkitPro / make**를 호출합니다.

---

## 📊 인코딩 매개변수

### 비디오

| 매개변수 | 기본값 | 범위 | 효과 |
|---|---|---|---|
| 대상 FPS | 9.9546 | 5.97 – 14.93 | 높을수록 부드러움, 파일 크기 큼 |
| I-프레임 간격 | 60 | 1–999 | 짧을수록 탐색 우수, 파일 크기 큼 |
| 차이 임계값 | 2.5 | 0.0–50.0 | 낮을수록 선명함, 파일 크기 큼 |
| 분산 임계값 | 10.0 | 0.0–100.0 | 평탄 블록과 텍스처 블록 분리 |
| 색상 폴백 | 10.0 | 0.0–100.0 | 평탄 블록 폴백 거리 |
| 강제 I 임계값 | 0.7 | 0.0–1.0 | 장면 전환 I-프레임 민감도 |
| 코드북 크기 | 256 | 2–256 | 클수록 품질 우수 |
| K-means 반복 횟수 | 200 | 1–2000 | 많을수록 품질 우수, 속도 느림 |
| I-프레임 가중치 | 3 | 1–10 | 클러스터링에서 I-프레임 블록 가중치 |
| 움직임 임계값 | 6 | 0–16 | 8×8 MC 블록당 최대 업데이트 2×2 서브블록 수 |
| 디더링 | 켜짐 | 켜짐/꺼짐 | Floyd-Steinberg, 크기 차이 무시 가능 |
| 움직임 보상 | 켜짐 | 켜짐/꺼짐 | 끄면 인코딩 빠름, P-프레임 큼 |

### 오디오

| 매개변수 | 기본값 | 범위 |
|---|---|---|
| 형식 | PCM | PCM / ADPCM |
| 샘플 레이트 | 18157 Hz | 6500–44100 Hz |
| 볼륨 | 100% | 0–200% |

### GBA 네이티브 FPS 값

| FPS | 사용 사례 |
|-----|----------|
| 5.9727 | 최소 크기 |
| 6.6364 | 매우 컴팩트 |
| 7.4659 | 컴팩트 |
| 8.5325 | 중간 |
| **9.9546** | **기본 — 최상의 균형** |
| 11.9455 | 부드러운 움직임 |
| 14.9319 | 최대(고움직임 콘텐츠) |

---

## 📦 파일 크기 참조

| FPS | 비디오/분 | PCM 18157 Hz | ADPCM 18157 Hz | 오디오 없음 |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

32 MB 카트리지 용량(대략):

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | 오디오 없음 |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 GBA 컨트롤(독립형 ROM)

| 버튼 | PCM | ADPCM |
|--------|-----|-------|
| START / A — 일시 중지 / 재개 | ✓ | ✓ |
| B — 음소거 / 음소거 해제 | ✓ | ✓ |
| 오른쪽 — 3초 빨리 감기 | ✓ | ✗ |
| 왼쪽 — 3초 되감기 | ✓ | ✗ |
| SELECT — 컨트롤 잠금 / 잠금 해제 | ✓ | ✓ |

> ADPCM에서는 탐색(왼쪽/오른쪽)을 사용할 수 없습니다. IMA ADPCM 예측자는 누적되므로 워밍업 없이 임의 바이트 오프셋으로 점프하면 오디오가 손상되기 때문입니다.

---

## 🏗️ 아키텍처 개요

**Python** 및 **PySide6 / PySide2**(Python 버전에 따라 자동 감지)로 구축:

- **`VideoEditor`** — 메인 창, 비디오 로딩, 미리보기 및 내보내기 관리.
- **`VideoController`** — 프레임 정확한 탐색을 갖춘 OpenCV 기반 재생.
- **`PresetManager`** — 내장 및 사용자 정의 인코딩 프리셋.
- **`VideoEncoderCore`** — GOP 병렬 VQ 인코더(K-means + 움직임 보상).
- **`AudioEncoder`** — 번들된 ffmpeg(imageio-ffmpeg)를 통한 PCM / IMA ADPCM 추출기.
- **`Translator` / `ConfigManager`** — 런타임 언어 전환 및 영구 구성.

---

## 📦 설치

### 옵션 1 — 설치 프로그램(권장)

[GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases)에서 다운로드:

| 설치 프로그램 | Python | OS |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | 번들 | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | 번들 | Windows 7 / 8 / 8.1 |

### 옵션 2 — 포터블

[GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases)에서 `GBAVideoStudio_Portable.7z`를 다운로드하고, 원하는 곳에 압축을 풀고 `GBAVideoStudio.exe`를 실행하세요. 설치가 필요하지 않습니다.

| 아카이브 | Python | OS |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | 번들됨 (PySide2) | Windows 7+ |

> 포터블 빌드는 첫 실행 시 Windows 레지스트리에 자신의 위치를 등록하므로, 내장 업데이터가 압축이 풀린 위치와 관계없이 이를 찾을 수 있습니다.

---

### 옵션 3 — 소스에서 실행

#### 요구사항

| 환경 | Python | Qt 백엔드 |
|---|---|---|
| 최신 | 3.10+ | PySide6(자동) |
| 레거시 | 3.8 / 3.9 | PySide2 5.15.2(자동) |

#### 외부 도구

- **devkitPro** — [devkitpro.org](https://devkitpro.org/wiki/Getting_Started)에서 `gba-dev` 그룹을 설치하세요(ROM 컴파일에만 필요 — 비디오 변환은 없이도 작동합니다)

> ffmpeg는 `imageio-ffmpeg`를 통해 자동으로 번들됩니다 — 별도 설치는 필요하지 않습니다.

#### 단계

```bash
git clone https://github.com/CompuMaxx/GBA-Video-Studio.git
cd GBA-Video-Studio
python -m venv .venv
# Windows:
.venv\Scripts\activate
pip install -r requirements.txt
python main.py
```

---

## 🚀 빠른 시작

1. **비디오 열기** — 파일 → 비디오 열기 또는 `Ctrl+O`.
2. **범위 설정**(선택 사항) — 시작 프레임으로 이동하여 `Ctrl+PageUp` 누름; 종료 프레임으로 이동하여 `Ctrl+PageDown` 누름.
3. **출력 필터 구성** — 레터박스 활성화/비활성화, 크롭 설정(`x,y,w,h`), 필터 적용 클릭하여 미리보기.
4. **프리셋 선택** — 프리셋 드롭다운에서 선택(기본, 균형, 고품질, 저 FPS, 빠른 인코딩, 오디오 없음) 또는 개별 매개변수 조정.
5. **출력 폴더 선택** — 찾아보기 클릭.
6. **ROM 빌드** — ROM 빌드 클릭. 진행 상황과 경과 시간이 상태 표시줄에 표시됩니다.
7. **완료** — 팝업에 메모리 사용량(ROM / EWRAM / IWRAM)이 표시됩니다. `.gba` 파일이 출력 폴더에 있습니다.

---

## 🧩 디컴파일 프로젝트 통합

인코딩 후 `output/` 폴더에는 pret 디컴파일 프로젝트에 비디오를 임베드하는 데 필요한 모든 것이 포함됩니다:

```
output/
  graphics/video/     → <프로젝트>/graphics/video/로 복사(인코딩마다 재생성)
  include/video.h     → <프로젝트>/include/video.h로 복사(인코딩마다 재생성)
  src/video.c         → <프로젝트>/src/video.c로 복사(한 번만 복사)
  INTEGRATION.kor.md
```

전체 통합 가이드, Task API 참조 및 스킵 키 구성은 [`INTEGRATION.kor.md`](INTEGRATION.kor.md)를 참조하세요.

---

## ⚙️ 구성 및 지역화

- 설정은 `config.ini`에 저장되며 세션 간에 유지됩니다(언어, 출력 폴더, 미리보기 모드, 최대 작업자 수, 기본 프리셋 등).
- **설정 → 언어**를 통해 런타임에 언어를 변경할 수 있습니다 — 비디오 정보, 프리셋 이름, 메모리 테이블 헤더를 포함한 모든 UI 문자열이 즉시 업데이트됩니다.

---

## 🤝 기여

1. 이 저장소를 포크합니다.
2. 기능 브랜치를 생성합니다: `git checkout -b feature/내-기능`
3. 변경 사항을 커밋합니다: `git commit -am "내 기능 추가"`
4. 푸시합니다: `git push origin feature/내-기능`
5. 풀 리퀘스트를 엽니다.

---

## 🙏 감사의 말

- **[Ausar의 GBA 비디오 플레이어](https://github.com/ArcheyChen/gba_video)** by ArcheyChen — 비디오 재생을 위한 아키텍처 영감. 여기서 사용된 엔진은 사용자 정의 버그 수정과 중요한 IWRAM/EWRAM 최적화를 포함합니다.
- **[8ad ADPCM 코덱](https://pineight.com/gba/#8ad)** by Damian Yerrick("PinoBatch") — IMA ADPCM 오디오 지원을 위한 개념적 기반, 더 나은 메모리 성능을 위해 최적화됨.

---

## 📄 라이선스

**GNU General Public License v3.0 (GPL-3.0)**에 따라 라이선스가 부여됩니다.
파생 프로젝트는 오픈 소스여야 합니다. 자세한 내용은 [LICENSE](LICENSE)를 참조하세요.

---

## 📩 연락처 및 지원

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord 서버" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="Discord에 참여하세요" />
  </a>
</p>

이 도구가 유용하다고 생각되시면 개발 지원을 고려해 주세요:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
