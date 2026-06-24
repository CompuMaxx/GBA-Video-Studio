# GBA Video Studio — 反編譯專案整合

反編譯專案（如 **pokefirered** 和 **pokeemerald**）的整合指南。

## 演示

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 翻譯

本指南提供以下語言版本：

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

## 目錄

1. [所需檔案](#1-所需檔案)
2. [程式碼整合](#2-程式碼整合)
3. [實作範例](#3-實作範例)
4. [進階設定](#4-進階設定)
5. [疑難排解](#5-疑難排解)

---

## 1. 所需檔案

使用 **GBA Video Studio** 對影片進行編碼後，您將找到一個 `output/` 資料夾。請將這些檔案複製到您的專案結構中：

| 源 (`output/`) | 專案中的目標位置 |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **注意：** 每次進行新的編碼時，`video.h` 和 `graphics/video/` 都會重新生成；請務必替換它們。`video.c` 僅需複製一次。

---

## 2. 程式碼整合

### 2.1 標頭檔
在您需要控制播放器的 `.c` 檔案中包含該標頭檔：

```c
#include "video.h"

```

### 2.2 控制 API

使用這些函式來管理播放：

```c
// 初始化並開始影片。請在 ResetTasks() 之後呼叫。
u8 VideoPlayer_Start(void);

// 影片播放完成且資源釋放後返回 TRUE。
bool8 VideoPlayer_IsDone(void);

// 立即停止播放並恢復硬體狀態。
void VideoPlayer_ForceStop(void);

```

---

## 3. 實作範例

推薦的做法是在回呼函式中透過 `gMain.state` 來管理狀態：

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
            SetMainCallback2(CB2_YourNextScreen); // 下一個畫面
        break;
    }
}

```

---

## 4. 進階設定

### 跳過鍵 (Skip Key)

跳過鍵由您在編碼時應用程式中的設定決定。但是，您可以透過在包含 `video.h` 之前在原始碼檔案中定義 `VIDEO_SKIP_KEY` 來手動覆寫此設定（您可以使用位元遮罩組合多個按鈕，例如：`A_BUTTON | B_BUTTON | START_BUTTON`）：

```c
// 在您的原始碼檔案中：
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

若要完全停用跳過功能，請使用 `#define VIDEO_SKIP_KEY 0`。

---

## 5. 疑難排解

* **錯誤：`undefined reference to VideoPlayer_Start`**
請確保 `src/video.c` 已複製到專案的 `src/` 目錄中，並且建置系統已包含它。
* **錯誤：`cannot open graphics/video/video_data.bin`**
請確認 `graphics/video/` 資料夾包含所有由應用程式生成的檔案。
* **音訊失真或音量波動 (ADPCM)**
請確保 `VideoPlayer_Start()` 在序列開始時僅被呼叫一次（上述的 `gMain.state` 模式可防止多次呼叫）。
