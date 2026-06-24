# GBA Video Studio — 디컴파일 프로젝트 통합

디컴파일 프로젝트( **pokefirered** 및 **pokeemerald** 등)를 위한 통합 가이드입니다.

## 데모

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 번역

이 가이드는 다음 언어로 제공됩니다:

<p align="center">
  <a href="../INTEGRATION.md">English</a> |
  <a href="INTEGRATION.spa.md">Español</a> |
  <a href="INTEGRATION.brp.md">Português (BR)</a> |
  <a href="INTEGRATION.fra.md">Français</a> |
  <a href="INTEGRATION.deu.md">Deutsch</a> |
  <a href="INTEGRATION.ita.md">Italiano</a> |
  <a href="INTEGRATION.por.md">Português</a> |
  <a href="INTEGRATION.nld.md">Nederlands</a> |
  <a href="INTEGRATION.pol.md">Polski</a><br>
  <a href="INTEGRATION.tur.md">Türkçe</a> |
  <a href="INTEGRATION.vie.md">Tiếng Việt</a> |
  <a href="INTEGRATION.ind.md">Bahasa Indonesia</a> |
  <a href="INTEGRATION.hin.md">हिन्दी</a> |
  <a href="INTEGRATION.rus.md">Русский</a> |
  <a href="INTEGRATION.jpn.md">日本語</a> |
  <a href="INTEGRATION.zhs.md">简体中文</a> |
  <a href="INTEGRATION.zht.md">繁體中文</a> |
  <a href="INTEGRATION.kor.md">한국어</a>
</p>

---

## 목차

1. [필수 파일](#1-필수-파일)
2. [코드 통합](#2-코드-통합)
3. [구현 예시](#3-구현-예시)
4. [고급 설정](#4-고급-설정)
5. [문제 해결](#5-문제-해결)

---

## 1. 필수 파일

**GBA Video Studio**로 비디오를 인코딩하면 `output/` 폴더가 생성됩니다. 다음 파일들을 프로젝트 구조에 복사하세요:

| 원본 (`output/`) | 프로젝트 내 대상 |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **참고:** `video.h` 및 `graphics/video/`는 새로운 인코딩을 수행할 때마다 재생성되므로 항상 교체해야 합니다. `video.c`는 한 번만 복사하면 됩니다.

---

## 2. 코드 통합

### 2.1 헤더
플레이어를 제어해야 하는 `.c` 파일에 헤더 파일을 포함합니다:

```c
#include "video.h"

```

### 2.2 컨트롤 API

다음 함수들을 사용하여 재생을 관리합니다:

```c
// 비디오를 초기화하고 시작합니다. ResetTasks() 호출 후 사용하세요.
u8 VideoPlayer_Start(void);

// 비디오 재생이 끝나고 리소스가 해제되면 TRUE를 반환합니다.
bool8 VideoPlayer_IsDone(void);

// 즉시 재생을 중지하고 하드웨어 상태를 복구합니다.
void VideoPlayer_ForceStop(void);

```

---

## 3. 구현 예시

권장되는 패턴은 콜백 내에서 `gMain.state`를 사용하여 상태를 관리하는 것입니다:

```c
static void CB2_PlayVideo(void)
{
    switch (gMain.state)
    {
    case 0:
        ResetTasks();
        if (VideoPlayer_Start() != TASK_NONE)
            gMain.state++;
        break;
    case 1:
        RunTasks();
        if (VideoPlayer_IsDone())
            SetMainCallback2(CB2_YourNextScreen); // 다음 화면으로 전환
        break;
    }
}

```

---

## 4. 고급 설정

### 스킵 키(Skip Key)

스킵 키는 인코딩 시 애플리케이션 설정에 따라 결정됩니다. 하지만 `video.h`를 포함하기 전 소스 파일에서 `VIDEO_SKIP_KEY`를 정의하여 이 설정을 수동으로 재정의할 수 있습니다(비트마스크를 사용하여 여러 버튼을 조합할 수 있습니다. 예: `A_BUTTON | B_BUTTON | START_BUTTON`):

```c
// 소스 파일 내:
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

스킵 기능을 완전히 비활성화하려면 `#define VIDEO_SKIP_KEY 0`을 사용하세요.

---

## 5. 문제 해결

* **에러: `undefined reference to VideoPlayer_Start`**
`src/video.c`가 프로젝트의 `src/` 디렉토리에 복사되었고, 빌드 시스템에 포함되어 있는지 확인하세요.
* **에러: `cannot open graphics/video/video_data.bin`**
`graphics/video/` 폴더에 애플리케이션이 생성한 모든 파일이 들어 있는지 확인하세요.
* **오디오 왜곡 또는 볼륨 변동 (ADPCM)**
시퀀스 시작 시 `VideoPlayer_Start()`가 한 번만 호출되는지 확인하세요(위의 `gMain.state` 패턴은 다중 호출을 방지합니다).
