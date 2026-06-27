<p align="center"><img width="1584" height="594" src="../assets/readme/banner.png" alt="GBA Video Studio" /></p>
<div align="center">
  <a href="https://discord.gg/wsFFExCWFu"><img src="https://img.shields.io/discord/1073012182264066099" alt="Discord"></a>
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS%20%7C%20Linux-blue" alt="平台">
  <img src="https://img.shields.io/badge/python-3.8%2B-blue" alt="Python">
  <img src="https://img.shields.io/badge/license-GPL--3.0-green" alt="许可证">
</div>

## GBA Video Studio

**GBA Video Studio** 是一款用于在 **Game Boy Advance** 上转换和播放视频的桌面应用程序。它可将任何视频文件转换为 `.gba` ROM，可直接在硬件或模拟器上播放，并配有完整的可视化编辑器，用于修剪、预览和配置每个编码参数。

> ⚠️ 专为需要对 GBA 硬件视频编码进行精确控制的 GBA 开发者和 ROM 黑客而设计。

---

## 🌐 翻译版本

本 README 提供以下语言版本：

<p align="center">
  <a href="../README.md">English</a> | <a href="README.spa.md">Español</a> | <a href="README.brp.md">Português (BR)</a> | <a href="README.fra.md">Français</a> | <a href="README.deu.md">Deutsch</a> | <a href="README.ita.md">Italiano</a> | <a href="README.por.md">Português</a> | <a href="README.nld.md">Nederlands</a> | <a href="README.pol.md">Polski</a><br>
  <a href="README.tur.md">Türkçe</a> | <a href="README.vie.md">Tiếng Việt</a> | <a href="README.ind.md">Bahasa Indonesia</a> | <a href="README.hin.md">हिन्दी</a> | <a href="README.rus.md">Русский</a> | <a href="README.jpn.md">日本語</a> | <a href="README.zhs.md">简体中文</a> | <a href="README.zht.md">繁體中文</a> | <a href="README.kor.md">한국어</a>
</p>

---

## ✨ 功能特点

- **视频转换为 GBA**
  - 将任何视频文件转换为可播放的 GBA ROM。
  - 使用 YUV444 色彩空间，每个 GOP 采用 VQ 码书压缩。
  - 可选的 Floyd-Steinberg 抖动以减少色带效应。
  - 编码前可选择信箱模式、拉伸或自定义裁剪。

- **可视化编辑器**
  - 加载并预览任何视频文件，具备完整的播放控制。
  - 设置起始/结束标记，仅编码选定的范围。
  - 实时 GBA 输出预览（240×160），并应用信箱和裁剪效果。

- **编码配置文件（预设）**
  - 六个内置预设：默认、平衡、高质量、低 FPS、快速编码、无音频。
  - 保存、重新加载和管理自定义用户预设。
  - 完整参数控制：FPS、码书大小、K-means 迭代次数、I-frame 间隔、运动补偿等。

- **音频支持**
  - **PCM**：8 位有符号单声道，采样率 6500–44100 Hz。完整搜索支持。
  - **ADPCM**：IMA ADPCM 4 位（约缩小 50%），对齐到 GBA 合适速率。搜索功能禁用。
  - 音量调整和无音频模式。

- **反编译项目集成**
  - 输出可直接用于 pret 项目（pokefirered、pokeemerald 等）的 `video.c`、`video.h` 和二进制资源。
  - 可配置的跳过键（`VIDEO_SKIP_KEY`）。
  - 集成步骤请参阅 [`INTEGRATION.zhs.md`](INTEGRATION.zhs.md)。

- **多语言界面**
  - 支持 18 种语言。可在运行时更改语言，无需重新启动。

- **导出后操作**
  - 可选择在编码完成后关机、睡眠、休眠、锁定、注销或退出。

---

## 🖼️ 截图

<p align="center"><img width="1104" height="806" src="../assets/readme/zhs_interface.png" alt="图片" /></p>

<p align="center"><img width="1071" height="798" src="../assets/readme/result.png" alt="图片" /></p>

---

## 🔄 工作原理

转换流程针对高性能视频编码进行了优化，利用并行处理和内存映射（`memmap`）来处理大型视频文件，而不会累积 RAM。

```mermaid
flowchart TD
    A([input.mp4]) --> B[1. FFmpeg 预先转码]
    B --> C[2. 帧提取]
    C --> D[3. GOP 并行处理]
    D --> E[4. 帧并行编码]
    E --> F[5. 音频提取与适配]
    F --> G[6. devkitPro 编译]
    G --> H([GBA_Video.gba])

    style A fill:#2d3748,stroke:#4a5568,stroke-width:2px,color:#fff
    style H fill:#2b6cb0,stroke:#3182ce,stroke-width:2px,color:#fff
    classDef steps fill:#1a202c,stroke:#2d3748,stroke-width:1px,color:#e2e8f0;
    class B,C,D,E,F,G steps;
```

### 🛠️ 流程解析

#### 1. FFmpeg 预先转码

* **几何处理：** 可选裁剪 $\rightarrow$ 强制调整大小为 **240×160**（支持信箱模式或拉伸）。
* **时间处理：** 帧率转换为精确的 GBA 原生 FPS 目标。
* **修剪：** 通过可选的起始时间参数进行精确时间轴定位。

#### 2. 帧提取与色彩管理

* **色彩空间：** 直接提取为 **YUV444** 色彩空间。
* **抖动：** 可选的 **Floyd-Steinberg** 空间误差扩散，以获得最佳的 15 位色彩表现。
* **内存占用：** 帧直接流式传输到磁盘备份的 `memmap` 矩阵中，即使在长达一小时的视频上也能确保 **0% RAM 累积**。

#### 3. GOP（图片组）处理 `并行`

* **分割：** 视频被分割为独立的 GOP，每个 GOP 由一个 **I-frame** 和多个 **P-frame** 组成。
* **量化：** 使用 **K-means** 聚类算法为每个 GOP 训练局部向量量化（VQ）码书。
* **优化：** 码书会按结构使用频率自动排序，以最小化索引开销。

#### 4. 帧编码 `并行`

* **I-frame：** 使用全帧空间数据结合局部 VQ 码书进行编码。
* **P-frame：** 时间压缩，仅存储相对于前一帧的差异块（变化的区域）和运动向量。

#### 5. 音频提取与适应性

* **PCM 模式：** 以您选择的采样率提供清晰、未压缩的单声道 8 位有符号音频。
* **ADPCM 模式：** 压缩的 4 位 IMA ADPCM，数学上对齐到最近的 GBA 友好播放速率，以避免重采样造成的卡顿。

#### 6. 编译

* 资源编译器将编码后的视频、音频二进制文件和播放引擎组件捆绑在一起。
* 自动调用 **devkitPro / make** 将所有内容链接成一个独立且符合硬件规范的 `GBA_Video.gba` ROM。

---

## 📊 编码参数

### 视频

| 参数 | 默认值 | 范围 | 影响 |
|---|---|---|---|
| 目标 FPS | 9.9546 | 5.97 – 14.93 | 越高 = 越流畅，文件越大 |
| I-frame 间隔 | 60 | 1–999 | 越短 = 搜索越好，文件越大 |
| 差异阈值 | 2.5 | 0.0–50.0 | 越低 = 越锐利，文件越大 |
| 方差阈值 | 10.0 | 0.0–100.0 | 分离平坦块与纹理块 |
| 色彩回退 | 10.0 | 0.0–100.0 | 平坦块回退距离 |
| 强制 I 阈值 | 0.7 | 0.0–1.0 | 场景变换 I-frame 敏感度 |
| 码书大小 | 256 | 2–256 | 越大 = 质量越好 |
| K-means 迭代次数 | 200 | 1–2000 | 越多 = 质量越好，速度越慢 |
| I-frame 权重 | 3 | 1–10 | 聚类中 I-frame 块权重 |
| 运动阈值 | 6 | 0–16 | 每个 8×8 MC 块最多更新的 2×2 子块数 |
| 抖动 | 开启 | 开启/关闭 | Floyd-Steinberg，大小差异可忽略 |
| 运动补偿 | 开启 | 开启/关闭 | 关闭可加快编码，P-frame 较大 |

### 音频

| 参数 | 默认值 | 范围 |
|---|---|---|
| 格式 | PCM | PCM / ADPCM |
| 采样率 | 18157 Hz | 6500–44100 Hz |
| 音量 | 100% | 0–200% |

### GBA 原生 FPS 值

| FPS | 使用场景 |
|-----|----------|
| 5.9727 | 最小体积 |
| 6.6364 | 非常紧凑 |
| 7.4659 | 紧凑 |
| 8.5325 | 中等 |
| **9.9546** | **默认 — 最佳平衡** |
| 11.9455 | 流畅运动 |
| 14.9319 | 最大（高动态内容） |

---

## 📦 文件大小参考

| FPS | 视频/分钟 | PCM 18157 Hz | ADPCM 18157 Hz | 无音频 |
|-----|-----------|--------------|----------------|----------|
| 14.9319 | ~6.0 MB | ~6.9 MB | ~6.5 MB | ~6.0 MB |
| **9.9546** | **~4.2 MB** | **~5.0 MB** | **~4.6 MB** | **~4.2 MB** |
| 5.9727 | ~2.5 MB | ~3.3 MB | ~3.0 MB | ~2.5 MB |

32 MB 卡带容量（约）：

| FPS | PCM 18157 Hz | ADPCM 18157 Hz | 无音频 |
|-----|--------------|----------------|----------|
| 14.9319 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~9:45 | ~10:45 | ~12:45 |

---

## 🎮 GBA 控制（独立 ROM）

| 按钮 | PCM | ADPCM |
|--------|-----|-------|
| START / A — 暂停 / 继续 | ✓ | ✓ |
| B — 静音 / 取消静音 | ✓ | ✓ |
| 右 — 快进 3 秒 | ✓ | ✗ |
| 左 — 倒带 3 秒 | ✓ | ✗ |
| SELECT — 锁定 / 解锁控制 | ✓ | ✓ |

> 搜索（左/右）在 ADPCM 中不可用，因为 IMA ADPCM 预测器是累积的 — 跳转到任意字节偏移而无需预热会产生损坏的音频。

---

## 🏗️ 架构概述

使用 **Python** 和 **PySide6 / PySide2**（根据 Python 版本自动检测）构建：

- **`VideoEditor`** — 主窗口，管理视频加载、预览和导出。
- **`VideoController`** — 基于 OpenCV 的播放，具有帧精确搜索功能。
- **`PresetManager`** — 内置和用户定义的编码预设。
- **`VideoEncoderCore`** — GOP 并行 VQ 编码器（K-means + 运动补偿）。
- **`AudioEncoder`** — 通过捆绑的 ffmpeg (imageio-ffmpeg) 提取 PCM / IMA ADPCM。
- **`Translator` / `ConfigManager`** — 运行时语言切换和持久化配置。

---

## 📦 安装

### 选项 1 — 安装程序（推荐）

从 [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) 下载：

| 安装程序 | Python | 操作系统 |
|---|---|---|
| `GBAVideoStudio_Setup.exe` | 内置 | Windows 10 / 11 |
| `GBAVideoStudio_Legacy_Setup.exe` | 内置 | Windows 7 / 8 / 8.1 |

### 选项 2 — 便携版

从 [GitHub Releases](https://github.com/CompuMaxx/GBA-Video-Studio/releases) 下载 `GBAVideoStudio_Portable.7z`，解压到任意位置并运行 `GBAVideoStudio.exe`。无需安装。

| 压缩包 | Python | 操作系统 |
|---|---|---|
| `GBAVideoStudio_Portable.7z` | 内置 (PySide2) | Windows 7+ |

> 便携版在首次启动时会将其位置注册到 Windows 注册表中，以便内置更新程序无论解压到何处都能找到它。

---

### 选项 3 — 从源代码运行

#### 要求

| 环境 | Python | Qt 后端 |
|---|---|---|
| 现代 | 3.10+ | PySide6（自动） |
| 旧版 | 3.8 / 3.9 | PySide2 5.15.2（自动） |

#### 外部工具

- **devkitPro** — 从 [devkitpro.org](https://devkitpro.org/wiki/Getting_Started) 安装 `gba-dev` 组（仅 ROM 编译需要 — 视频转换无需此工具也可工作）

> ffmpeg 通过 `imageio-ffmpeg` 自动捆绑 — 无需单独安装。

#### 步骤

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

## 🚀 快速开始

1. **打开视频** — 文件 → 打开视频 或 `Ctrl+O`。
2. **设置范围**（可选）— 导航到起始帧，按下 `Ctrl+PageUp`；导航到结束帧，按下 `Ctrl+PageDown`。
3. **配置输出滤镜** — 启用/禁用信箱模式，设置裁剪（`x,y,w,h`），点击应用滤镜进行预览。
4. **选择预设** — 从预设下拉菜单中选择（默认、平衡、高质量、低 FPS、快速编码、无音频）或调整单个参数。
5. **选择输出文件夹** — 点击浏览。
6. **构建 ROM** — 点击构建 ROM。进度和经过时间显示在状态栏中。
7. **完成** — 弹出窗口显示内存使用情况（ROM / EWRAM / IWRAM）。`.gba` 文件位于您的输出文件夹中。

---

## 🧩 反编译项目集成

编码完成后，`output/` 文件夹包含将视频嵌入 pret 反编译项目所需的一切：

```
output/
  graphics/video/     → 复制到 <项目>/graphics/video/  （每次编码重新生成）
  include/video.h     → 复制到 <项目>/include/video.h  （每次编码重新生成）
  src/video.c         → 复制到 <项目>/src/video.c      （复制一次）
  INTEGRATION.zhs.md
```

完整的集成指南、任务 API 参考和跳过键配置，请参阅 [`INTEGRATION.zhs.md`](INTEGRATION.zhs.md)。

---

## ⚙️ 配置与本地化

- 设置存储在 `config.ini` 中，并在会话间持久化（语言、输出文件夹、预览模式、最大工作线程数、默认预设等）。
- 可通过 **设置 → 语言** 在运行时更改语言 — 所有界面字符串立即更新，包括视频信息、预设名称和内存表格标题。

---

## 🤝 贡献

1. Fork 此仓库。
2. 创建功能分支：`git checkout -b feature/我的功能`
3. 提交更改：`git commit -am "添加我的功能"`
4. 推送：`git push origin feature/我的功能`
5. 开启 Pull Request。

---

## 🙏 致谢

- **[Ausar 的 GBA 视频播放器](https://github.com/ArcheyChen/gba_video)** 作者 ArcheyChen — 视频播放的架构灵感。此处使用的引擎具有自定义错误修复和关键的 IWRAM/EWRAM 优化。
- **[8ad ADPCM 编解码器](https://pineight.com/gba/#8ad)** 作者 Damian Yerrick（"PinoBatch"）— IMA ADPCM 音频支持的概念基础，针对更好的内存性能进行了优化。

---

## 📄 许可证

基于 **GNU General Public License v3.0 (GPL-3.0)** 许可。
衍生项目必须开源。详情请参阅 [LICENSE](LICENSE)。

---

## 📩 联系与支持

<p align="left">
  <a href="https://discord.gg/wsFFExCWFu">
    <img src="https://img.shields.io/badge/Discord-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord 服务器" /><img src="https://img.shields.io/badge/CompuMax_Dev's-gray?style=for-the-badge" alt="加入我们的 Discord" />
  </a>
</p>

如果您觉得此工具有用，请考虑支持其开发：

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/compumax)
