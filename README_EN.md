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
| 14.9319 | High motion (max for ADPCM) |
| 19.9092 | Maximum smoothness — **PCM only** |

> **Note:** 19.9092 FPS is only supported with PCM audio.
> ADPCM audio sync is only guaranteed up to **14.9319 FPS**.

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

### `--i-frame-interval` — Keyframe interval

**Default:** `60`

Controls the GOP size. Each I-frame includes a full codebook (~1.5 KB) plus all pixel data.

- Smaller interval (e.g. 30): faster seek, larger file, better for high-motion content
- Larger interval (e.g. 120): smaller file, suitable for static content

---

### `--dither` / `--no-dither`

**Default:** dithering **on**

Floyd-Steinberg error diffusion reduces color banding on gradients.
Pass `--no-dither` for faster encoding at slightly lower quality.

---

### `--max-workers`

**Default:** all CPU cores

```cmd
encode input.mp4 --max-workers 2   :: lower RAM usage, slower
```

---

### `--no-audio`

Skip audio extraction entirely.

---

## Controls (on GBA)

| Button | Action | PCM | ADPCM |
|--------|--------|-----|-------|
| START or A | Pause / Resume | ✓ | ✗ |
| B | Mute / Unmute | ✓ | ✗ |
| SELECT | Toggle free-play mode | ✓ | ✗ |
| RIGHT | Fast forward 3 seconds | ✓ | ✗ |
| LEFT | Rewind 3 seconds | ✓ | ✗ |

**All controls are disabled for ADPCM.** The IMA ADPCM predictor accumulates
state continuously from the start of the stream. Any interruption — pause,
mute, seek — requires restarting or repositioning the timer and predictor,
which corrupts audio. The video plays through from start to end without interaction.

---

## File Size Reference

Approximate sizes at default settings (9.9546 fps, PCM 18157 Hz):

| Duration | Video only | With PCM audio | With ADPCM audio |
|----------|-----------|----------------|------------------|
| 1 min | ~1.2–2.8 MB | ~2.3–3.9 MB | ~1.7–3.3 MB |
| 10 min | ~12–28 MB | ~22–38 MB | ~17–33 MB |
| 30 min | ~36–85 MB | ~67–116 MB | ~52–101 MB |

A standard 32 MB flash cartridge holds approximately:
- ~14 min at 9.9546 fps + PCM 18157 Hz
- ~18 min at 9.9546 fps + ADPCM 18157 Hz
- ~25 min at 9.9546 fps, no audio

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

:: ADPCM audio — ~50% smaller, no seeking
encode input.mp4 --audio-format adpcm

:: Higher quality video
encode input.mp4 --fps 14.9319 --audio-sample-rate 21024

:: Smallest possible file
encode input.mp4 --fps 5.9727 --audio-format adpcm --audio-sample-rate 6689

:: PCM-only at maximum FPS
encode input.mp4 --fps 19.9092 --audio-format pcm --audio-sample-rate 21024

:: First 60 seconds for testing
encode input.mp4 --duration 60

:: No audio
encode input.mp4 --no-audio
```

---

## Troubleshooting

**Video plays too fast/slow:** Check `VIDEO_FPS` in `include/video/video_data.h`.

**Audio out of sync with ADPCM:** Ensure FPS ≤ 14.9319. Re-encode with a compatible rate.

**Audio out of sync with PCM:** Use a GBA-native audio rate. The actual rate used is shown during encoding.

**Out of memory:** `encode input.mp4 --max-workers 2`

**ROM too large:** Lower FPS, switch to ADPCM, reduce sample rate, or use `--duration`.

**Build fails:** Check `DEVKITPRO` and `DEVKITARM` environment variables.

---

## License

Derivative projects must be open source. Commercial use prohibited without permission from the original author.
