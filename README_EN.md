# GBA Video Player

A video player for the Game Boy Advance. Converts any video file into a `.gba` ROM that plays directly on hardware or emulator.

## Quick Start

```cmd
encode input.mp4
```

Defaults: 9.9546 fps, PCM audio at 18157 Hz, full video duration.

---

## How It Works

```
input.mp4
    │
    ▼ ffmpeg pre-transcode
    │  • Resize to 240×160 with letterboxing
    │  • Convert to exact GBA-native FPS
    │
    ▼ Frame extraction
    │  • YUV444 color space
    │  • Optional Floyd-Steinberg dithering
    │  • Saved to disk memmap — no RAM accumulation
    │
    ▼ GOP processing (parallel)
    │  • Group frames into GOPs (I-frame + P-frames)
    │  • Train VQ codebook per GOP using K-means
    │  • Sort codebook by usage frequency
    │
    ▼ Frame encoding (parallel)
    │  • I-frames: full frame + codebook
    │  • P-frames: only changed blocks + motion vectors
    │
    ▼ Audio extraction
    │  • PCM: mono signed 8-bit at chosen sample rate
    │  • ADPCM: IMA ADPCM 4-bit, snapped to nearest GBA nice rate
    │
    ▼ make (devkitPro)
    │
    ▼ GBA_Video.gba
```

---

## Conversion Parameters

### `--fps` — Target frame rate

**Default:** `9.9546`

GBA-native FPS values are exact divisors of the 59.7275 Hz VBlank rate.
Any value passed is automatically snapped to the nearest native value.

| FPS | Use case |
|-----|----------|
| 5.9727 | Lowest size |
| 6.6364 | Very compact |
| 7.4659 | Compact |
| 8.5325 | Moderate |
| **9.9546** | Default — good balance |
| 11.9455 | Smooth motion |
| 14.9319 | High motion (max supported) |

> **Note:** 14.9319 FPS is the maximum supported rate.
> Higher FPS values cause lag because `CpuFastCopy` cannot transfer the framebuffer in time.

---

### `--audio-sample-rate` — Audio quality

**Default:** `18157`

Range: 6500–44100 Hz (integer, step 1 Hz).

For **PCM**, any value in the range is used as-is.

For **ADPCM**, the value is automatically snapped to the nearest GBA nice rate
(the only rates where the timer reload divides exactly into one video frame,
guaranteeing zero accumulated audio/video drift):

| Nice rate (Hz) | Approx. |
|----------------|---------|
| 6689 | ~7 kHz |
| 9078 | ~9 kHz |
| 10512 | ~10.5 kHz |
| 11468 | ~11.5 kHz |
| 13379 | ~13.4 kHz |
| **18157** | ~18 kHz — default |
| 20068 | ~20 kHz |
| 21024 | ~21 kHz |
| 27236 | ~27 kHz |
| 31536 | ~31.5 kHz |
| 36314 | ~36 kHz |
| 42048 | ~42 kHz |

---

### `--audio-format` — Audio codec

**Default:** `pcm`

| Format | Description | Size/s | Notes |
|--------|-------------|--------|-------|
| `pcm` | 8-bit signed PCM | ~18 KB/s at 18157 Hz | Direct DMA, any FPS |
| `adpcm` | IMA ADPCM 4-bit | ~9 KB/s at 18157 Hz | ~50% smaller, max 14.9319 FPS |

ADPCM limitations:
- **Seeking (LEFT/RIGHT) is disabled** — the IMA predictor state is cumulative
  and cannot be rewound without corrupting audio.
- The sample rate is snapped to the nearest nice rate at encode time.
- Encoded with the GBA Timer 1 ISR; playback is independent of VBlank.

---

### `--duration`

**Default:** full video

```cmd
encode input.mp4 --duration 60    :: first 60 seconds
encode input.mp4 --duration full  :: entire video (default)
```

---

## Encoder Parameters Reference

### Video parameters

| Parameter | Flag | Default | Range / Values | Effect on result |
|---|---|---|---|---|
| Target FPS | `--fps` | 9.9546 | 5.97 / 6.64 / 7.47 / 8.53 / 9.95 / 11.95 / **14.93 max** | Higher = smoother motion, larger file. Snapped to nearest native value |
| Duration | `--duration` | `full` | seconds or `full` | Encode only the first N seconds |
| I-frame interval | `--i-frame-interval` | 60 | 1–∞ | Frames between keyframes. Shorter = better seek, larger file |
| Diff threshold | `--diff-threshold` | 2.5 | 0.0–50.0 | Min Y-channel MSE to flag a 2×2 block as changed. Lower = sharper, larger file |
| Variance threshold | `--variance-threshold` | 10.0 | 0.0–100.0 | MSE threshold separating flat-color blocks from texture blocks |
| Color fallback | `--color-fallback-threshold` | 10.0 | 0.0–∞ | Distance at which a flat-color block falls back to texture encoding |
| Force I threshold | `--force-i-threshold` | 0.7 | 0.0–1.0 | If this fraction of blocks changed, force an I-frame |
| Codebook size | `--codebook-size` | 256 | 2–256 | VQ codebook entries (0xFF reserved → 254 usable). Larger = better quality |
| K-means iterations | `--kmeans-max-iter` | 200 | 1–∞ | Codebook training iterations. More = better quality, slower encode |
| I-frame weight | `--i-frame-weight` | 3 | 1–∞ | Weight multiplier for I-frame blocks in codebook clustering |
| Dithering | `--dither` / `--no-dither` | on | on / off | Floyd-Steinberg dithering. Reduces banding, negligible size difference |
| Motion compensation | `--no-motion-compensation` | on | on / off | Disable 8×8 block motion vectors. Faster encode, larger P-frames |
| Motion threshold | `--motion-update-threshold` | 6 | 0–∞ | Max 2×2 sub-blocks to update inside an 8×8 MC candidate block |
| Segments bitmap | `--enabled-segments-bitmap` | 0xFFFF | bitmask | Which 4-bit codebook segments are enabled (16 segments) |
| Medium segments | `--enabled-medium-segments-bitmap` | 0x0F | bitmask | Which 6-bit codebook segments are enabled (4 segments) |
| Max workers | `--max-workers` | CPU count | 1–∞ | Parallel encoding workers. Reduce to lower RAM usage |

### Audio parameters

| Parameter | Flag | Default | Range / Values | Effect on result |
|---|---|---|---|---|
| Audio format | `--audio-format` | `pcm` | `pcm` / `adpcm` | PCM: 8-bit direct DMA, ~18 KB/s. ADPCM: 4-bit IMA, ~9 KB/s (~50% smaller) |
| Sample rate | `--audio-sample-rate` | 18157 | 6500–44100 Hz | PCM: any integer. ADPCM: snapped to nearest nice rate (see table below) |
| Volume | `--volume` | 100.0 | 0–∞ % | Audio volume scale. 200 = double, 50 = half |
| No audio | `--no-audio` | off | flag | Skip audio entirely |

### ADPCM nice rates

Only these sample rates guarantee zero accumulated A/V sync error for ADPCM
(Timer 0 reload divides exactly into one VBlank period):

| Reload | Real rate (Hz) | Samples/frame |
|--------|----------------|---------------|
| 2508 | 6689 | 112 |
| 1596 | 10512 | 176 |
| 1463 | 11468 | 192 |
| 1254 | 13379 | 224 |
| 924 | 18157 | 304 |
| 836 | 20068 | 336 |
| 798 | 21024 | 352 |
| 627 | 26758 | 448 |
| 532 | 31536 | 528 |
| 462 | 36314 | 608 |
| 399 | 42048 | 704 |

The encoder snaps any requested rate to the nearest nice rate and reports
the actual rate used during encoding.

---

## Controls (GBA_Video.gba standalone)

| Button | Action | PCM | ADPCM |
|--------|--------|-----|-------|
| START or A | Pause / Resume | ✓ | ✓ |
| B | Mute / Unmute | ✓ | ✓ |
| SELECT | Toggle free-play mode | ✓ | ✗ |
| RIGHT | Fast forward 3 seconds | ✓ | ✗ |
| LEFT | Rewind 3 seconds | ✓ | ✗ |

**Pause (START / A):** freezes the current video frame and stops audio.
Resume restarts audio from where it was.

**Mute (B):** stops audio output while the video and ADPCM decoder continue
running. Unmute re-arms audio from the current decoder state — no seek needed.

**Seek (PCM only):** ADPCM cannot seek because the IMA predictor accumulates
state from stream start; repositioning without a warmup decode corrupts audio.

**SELECT (PCM only):** toggles free-play mode which disables all other controls.

> **Decompilation projects (pokefirered, pokeemerald, etc.):** navigation
> controls are not available in `video.c`. Playback can be interrupted via
> a configurable skip key (`VIDEO_SKIP_KEY`, default `A_BUTTON`).
> See `VIDEO_PLAYER_INTEGRATION.md` for details.

---

## File Size Reference

Measured with real content at default encoder settings. Video size varies with content complexity.

| FPS | Video/min | PCM 44100 Hz | PCM 18157 Hz | PCM 11025 Hz | ADPCM 18157 Hz |
|-----|-----------|--------------|--------------|--------------|----------------|
| 14.9319 | ~6.0 MB | ~8.6 MB | ~6.9 MB | ~6.7 MB | ~6.5 MB |
| 11.9455 | ~4.9 MB | ~7.5 MB | ~5.8 MB | ~5.6 MB | ~5.4 MB |
| **9.9546** | **~4.2 MB** | **~6.7 MB** | **~5.0 MB** | **~4.8 MB** | **~4.6 MB** |
| 8.5325 | ~3.6 MB | ~6.1 MB | ~4.4 MB | ~4.2 MB | ~4.0 MB |
| 7.4659 | ~3.2 MB | ~5.7 MB | ~4.0 MB | ~3.8 MB | ~3.6 MB |
| 6.6364 | ~2.8 MB | ~5.4 MB | ~3.6 MB | ~3.5 MB | ~3.3 MB |
| 5.9727 | ~2.5 MB | ~5.1 MB | ~3.3 MB | ~3.2 MB | ~3.0 MB |

> ADPCM audio size is ~50% smaller than PCM at equivalent sample rate. ADPCM rates are snapped to GBA nice rates; 18157 Hz is the default.

### 32 MB cartridge capacity (approx.)

| FPS | PCM 44100 Hz | PCM 18157 Hz | ADPCM 18157 Hz | No audio |
|-----|--------------|--------------|----------------|----------|
| 14.9319 | ~3:45 | ~4:45 | ~5:00 | ~5:30 |
| 9.9546 | ~4:45 | ~6:30 | ~7:00 | ~7:45 |
| 5.9727 | ~6:10 | ~9:45 | ~10:45 | ~12:45 |

---

## GBA Hardware Constraints

| Property | Value |
|----------|-------|
| Screen resolution | 240×160 pixels |
| Color depth | RGB555 (32,768 colors) |
| VBlank rate | 59.7275 Hz |
| CPU | ARM7TDMI @ 16.78 MHz |
| EWRAM | 256 KB |
| ROM max | 32 MB (standard cartridge) |

---

## Installation

### Python dependencies
```cmd
pip install -r requirements.txt
```

### ffmpeg
- Windows: `winget install ffmpeg` or download from [ffmpeg.org](https://ffmpeg.org/download.html)

### devkitPro
Follow [devkitpro.org/wiki/Getting_Started](https://devkitpro.org/wiki/Getting_Started).
Install the `gba-dev` group.

---

## Regenerating headers without re-encoding

If `video_data.h` or the lookup `.bin` files are accidentally deleted:

```cmd
python encoder/video_encoder_utils.py
```

This reads the existing `video_data.h` constants and regenerates the header
and the four lookup table `.bin` files. No heavy dependencies required.

---

## Common Commands

```cmd
:: Default encode (9.9546 fps, PCM 18157 Hz)
encode input.mp4

:: ADPCM audio — ~50% smaller
encode input.mp4 --audio-format adpcm

:: Higher quality video
encode input.mp4 --fps 14.9319 --audio-sample-rate 21024

:: Smallest possible file
encode input.mp4 --fps 5.9727 --audio-format adpcm --audio-sample-rate 6689

:: Maximum FPS with PCM audio
encode input.mp4 --fps 14.9319 --audio-format pcm --audio-sample-rate 21024

:: First 60 seconds for testing
encode input.mp4 --duration 60

:: No audio
encode input.mp4 --no-audio
```

---

## Troubleshooting

**Out of memory:** `encode input.mp4 --max-workers 2`

**ROM too large:** Lower FPS, switch to ADPCM, reduce sample rate, or use `--duration`.

**Build fails:** Check `DEVKITPRO` and `DEVKITARM` environment variables.

---

## License

Derivative projects must be open source. Commercial use prohibited without permission from the original author.
