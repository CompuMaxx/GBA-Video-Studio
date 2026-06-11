# GBA Video Player — Decompilation Project Integration Guide

Compatible with pret decompilation projects like **pokefirered** and
**pokeemerald** (and their derivatives).

---

## Table of Contents

1. [File Overview](#1-file-overview)
2. [Integration Steps](#2-integration-steps)
3. [How to Play a Video](#3-how-to-play-a-video)
4. [Task API Reference](#4-task-api-reference)
5. [Skip Key](#5-skip-key)
6. [Audio Formats](#6-audio-formats)
7. [Encoder Parameters](#7-encoder-parameters)
8. [Re-encoding a New Video](#8-re-encoding-a-new-video)
9. [Troubleshooting](#9-troubleshooting)

---

## 1. File Overview

After running the encoder, `output/` contains everything you need:

```
output/
  graphics/video/           → copy to your project's graphics/video/
    video_data.bin
    frame_offsets.bin
    clip_lookup_table.bin
    big_block_offsets.bin
    zone_block_offsets.bin
    zone_motion_offsets.bin
    audio_data.bin
    frame_audio_offsets.bin

  include/
    video.h                 → copy to your project's include/video.h

  src/
    video.c                 → copy to your project's src/video.c

  VIDEO_PLAYER_INTEGRATION.md   (this file)
```

`output/include/video.h` is **regenerated on every encode** — always copy it
after re-encoding. `output/src/video.c` is static — copy it once.

---

## 2. Integration Steps

### 2.1 Copy the files

```bash
cp -r output/graphics/video/  <project>/graphics/video/
cp    output/include/video.h  <project>/include/video.h
cp    output/src/video.c      <project>/src/video.c
```

The build system picks up `src/video.c` automatically via wildcard rules, and
the binary data in `graphics/video/` is embedded via `INCBIN_*` macros exactly
like any other graphics asset.

### 2.2 Include the header

In any `.c` file that calls the video player:

```c
#include "video.h"
```

`video.h` contains all generated constants and the three public API declarations.

---

## 3. How to Play a Video

The recommended pattern uses `gMain.state` inside the callback — no extra task
or secondary callback needed.

### 3.1 As an intro (before title screen)

```c
#include "global.h"
#include "main.h"
#include "palette.h"
#include "video.h"
#include "title_screen.h"

static void CB2_IntroVideo(void)
{
    switch (gMain.state)
    {
    case 0:
        if (!UpdatePaletteFade())
        {
            ResetTasks();
            if (VideoPlayer_Start() != TASK_NONE)
                gMain.state++;
        }
        break;
    case 1:
        RunTasks();
        UpdatePaletteFade();
        if (VideoPlayer_IsDone())
            SetMainCallback2(CB2_InitTitleScreen);
        break;
    }
}
```

Set this as the initial callback in your boot sequence:
```c
SetMainCallback2(CB2_IntroVideo);
```

### 3.2 As a cutscene (from overworld or script)

```c
#include "global.h"
#include "main.h"
#include "sound.h"
#include "video.h"

static void CB2_CutsceneVideo(void)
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
            SetMainCallback2(CB2_ReturnToFieldContinueScriptNoMonInfo);
        break;
    }
}

void StartCutsceneVideo(void)
{
    StopMapMusic();
    SetMainCallback2(CB2_CutsceneVideo);
}
```

---

## 4. Task API Reference

```c
// include/video.h

// Create the video player task. Returns the task ID, or TASK_NONE on failure.
// Call after ResetTasks().
u8    VideoPlayer_Start(void);

// Returns TRUE once the video has finished and the task has cleaned up.
bool8 VideoPlayer_IsDone(void);

// Immediately stop playback and restore hardware state.
void  VideoPlayer_ForceStop(void);
```

### Internal task data (do not access directly)

```
data[0]  tState          0=init, 1=playing, 2=cleanup
data[1]  tDone           TRUE when finished
data[2]  tSavedDispcnt   REG_DISPCNT value before video
data[3]  tShouldCopy     frame ready to blit
data[4]  tForceSync      audio re-sync flag
```

---

## 5. Skip Key

`video.h` defines a configurable skip key. Default is `A_BUTTON`. Override
before including `video.h`, or via a compiler flag:

```c
// Override in your source file:
#define VIDEO_SKIP_KEY  START_BUTTON
#include "video.h"
```

```makefile
# Or via Makefile:
CPPFLAGS += -DVIDEO_SKIP_KEY=START_BUTTON
```

Disable skipping entirely:
```c
#define VIDEO_SKIP_KEY  0
```

When pressed, the player transitions to cleanup on the next tick.
`VideoPlayer_IsDone()` returns `TRUE` on the following `RunTasks()` call.

---

## 6. Audio Formats

| | PCM | ADPCM |
|---|---|---|
| Encoder flag | `--audio-format pcm` | `--audio-format adpcm` |
| Size | ~18 KB/s at 18 kHz | ~9 KB/s at 18 kHz (~50% smaller) |
| Max FPS | 14.9 | 14.9 |
| Skip key | ✓ | ✓ |
| Timer used | Timer 0 | Timer 0 + Timer 1 (cascade ISR) |

**ADPCM** uses Timer 1 as an ISR. The player saves and restores `gIntrTable[6]`
(Timer 1 slot) automatically. Timer 1 is idle in retail pret projects — safe.

See `README_EN.md` for full audio format details, ADPCM nice rates, and all
encoder parameters.

---

## 7. Re-encoding a New Video

```bash
encode input.mp4 --fps 9.9546 --audio-format pcm --duration 60
```

Then copy the updated files:
```bash
cp -r output/graphics/video/  <project>/graphics/video/
cp    output/include/video.h  <project>/include/video.h
```

Do **not** re-copy `src/video.c` unless upgrading the encoder version.

Rebuild your project normally (`make firered`, `make emerald`, etc.).

---

## 8. Troubleshooting

**`undefined reference to VideoPlayer_Start`**
→ `src/video.c` was not copied to `<project>/src/`.

**`cannot open graphics/video/video_data.bin`**
→ Run the encoder first. The `.bin` files must exist before building.

**ROM too large**
→ Lower `--fps`, switch to `--audio-format adpcm`, reduce `--audio-sample-rate`,
  or use `--duration`. See `README_EN.md` for encoder parameter details.

**Audio distorted / volume fluctuating (ADPCM)**
→ Ensure `VideoPlayer_Start()` is called only once per playback (not in a loop).
  The `gMain.state` pattern in section 3 handles this correctly.

**Screen is black / video doesn't play on GBARunner2 / DSi**
→ This build uses `CpuFastCopy` for the framebuffer — compatible with all
  platforms. Verify `ResetTasks()` is called before `VideoPlayer_Start()`.

**Video plays but audio is silent**
→ Check `VIDEO_AUDIO_FORMAT` in `include/video.h`. For ADPCM, Timer 1 interrupts
  are enabled automatically by the player.

**SHA1 comparison fails**
→ Expected — the ROM contains new binary data. Normal for modified builds.
