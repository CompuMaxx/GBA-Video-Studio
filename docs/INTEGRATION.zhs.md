# GBA Video Studio — 反编译项目集成

反编译项目（如 **pokefirered** 和 **pokeemerald**）的集成指南。

## 演示

<div align="center">
  <video src="https://github.com/user-attachments/assets/80fe56eb-693d-4b8a-8505-7d813a0e7ee9" width="100%" controls></video>
  <video src="https://github.com/user-attachments/assets/5453ba12-e180-49cb-b239-5e053558ed8b" width="100%" controls></video>
</div>

---

## 🌐 翻译

本指南提供以下语言版本：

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

## 目录

1. [所需文件](#1-所需文件)
2. [代码集成](#2-代码集成)
3. [实现示例](#3-实现示例)
4. [高级配置](#4-高级配置)
5. [故障排除](#5-故障排除)

---

## 1. 所需文件

使用 **GBA Video Studio** 对视频进行编码后，您将找到一个 `output/` 文件夹。请将这些文件复制到您的项目结构中：

| 源 (`output/`) | 项目中的目标位置 |
| :--- | :--- |
| `graphics/video/` | `graphics/video/` |
| `include/video.h` | `include/video.h` |
| `src/video.c` | `src/video.c` |

> **注意：** 每次进行新的编码时，`video.h` 和 `graphics/video/` 都会重新生成；请务必替换它们。`video.c` 仅需复制一次。

---

## 2. 代码集成

### 2.1 头文件
在您需要控制播放器的 `.c` 文件中包含该头文件：

```c
#include "video.h"

```

### 2.2 控制 API

使用这些函数来管理播放：

```c
// 初始化并开始视频。请在 ResetTasks() 之后调用。
u8 VideoPlayer_Start(void);

// 视频播放完成且资源释放后返回 TRUE。
bool8 VideoPlayer_IsDone(void);

// 立即停止播放并恢复硬件状态。
void VideoPlayer_ForceStop(void);

```

---

## 3. 实现示例

推荐的做法是在回调函数中通过 `gMain.state` 来管理状态：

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
            SetMainCallback2(CB2_YourNextScreen); // 下一个屏幕
        break;
    }
}

```

---

## 4. 高级配置

### 跳过键 (Skip Key)

跳过键由您在编码时应用程序中的设置决定。但是，您可以通过在包含 `video.h` 之前在源文件中定义 `VIDEO_SKIP_KEY` 来手动覆盖此配置（您可以使用位掩码组合多个按钮，例如：`A_BUTTON | B_BUTTON | START_BUTTON`）：

```c
// 在您的源文件中：
#define VIDEO_SKIP_KEY A_BUTTON | B_BUTTON | START_BUTTON
#include "video.h"

```

若要完全禁用跳过功能，请使用 `#define VIDEO_SKIP_KEY 0`。

---

## 5. 故障排除

* **错误：`undefined reference to VideoPlayer_Start`**
请确保 `src/video.c` 已复制到项目的 `src/` 目录中，并且构建系统已包含它。
* **错误：`cannot open graphics/video/video_data.bin`**
请确认 `graphics/video/` 文件夹包含所有由应用程序生成的文件。
* **音频失真或音量波动 (ADPCM)**
请确保 `VideoPlayer_Start()` 在序列开始时仅被调用一次（上述的 `gMain.state` 模式可防止多次调用）。
