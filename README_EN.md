# GBA Video Player

A video player for the Game Boy Advance. Converts any video file into a `.gba` ROM that plays directly on hardware or emulator.

## Quick Start

```cmd
encode input.mp4
```

That's it. Defaults are tuned for best quality/size balance on real hardware.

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
    │  • Saved to disk (memmap) — no RAM accumulation
    │
    ▼ GOP processing (parallel)
    │  • Group frames into GOPs (I-frame + P-frames)
    │  • Train VQ codebook per GOP using K-means
    │  • Sort codebook by usage frequency
    │
    ▼ Frame encoding (parallel)
    │  • I-frames: full frame + codebook
    │  • P-frames: only changed blocks + motion vectors
    │  • Frequency-coded indices (4/6/8-bit)
    │
    ▼ Audio extraction
    │  • PCM mono at GBA-native sample rate
    │
    ▼ C code generation
    │  • source/video_data.c / .h
    │  • source/audio_data.c / .h
    │
    ▼ make (devkitPro)
    │
    ▼ gba_video.gba
```

---

## Conversion Parameters

### `--fps` — Target frame rate

**Default:** snapped to nearest GBA-native FPS from source video

GBA-native FPS values are exact divisors of the 59.7275 Hz VBlank rate. Using non-native values causes frame timing drift and audio desync.

| Divisor | FPS | Use case |
|---------|-----|----------|
| 5 | **11.9455** | Lowest size, smooth on slow content |
| 4 | 14.9319 | Good balance for most videos |
| 3 | 19.9092 | Smooth motion, moderate size |
| 2 | 29.8638 | High motion content |
| 1 | 59.7275 | Maximum smoothness (very large files) |

**Effect on output:**
- Higher FPS → smoother motion, larger file, more CPU load on GBA decoder
- Lower FPS → smaller file, possible motion blur on fast scenes
- Any value you pass is automatically snapped to the nearest GBA-native value

**Examples:**
```cmd
encode input.mp4 --fps 11.9455   :: ~12 fps, smallest file
encode input.mp4 --fps 19.9092   :: ~20 fps, good balance
encode input.mp4 --fps 29.86     :: ~30 fps, smooth
```

---

### `--audio-sample-rate` — Audio quality

**Default:** `11025` Hz

GBA supports three native audio rates. Any value is snapped to the nearest one.

| Rate | Quality | Size per second |
|------|---------|-----------------|
| **11025 Hz** | AM radio quality | 11 KB/s |
| 22050 Hz | FM radio quality | 22 KB/s |
| 44100 Hz | CD quality | 44 KB/s |

**Effect on output:**
- Higher rate → clearer audio, especially for music and speech
- Lower rate → smaller file, acceptable for voice-only content
- At 11025 Hz, a 7-minute video adds ~4.6 MB of audio
- At 44100 Hz, the same video adds ~18.5 MB of audio

**Examples:**
```cmd
encode input.mp4 --audio-sample-rate 11025   :: default, smallest
encode input.mp4 --audio-sample-rate 22050   :: better quality
encode input.mp4 --audio-sample-rate 44100   :: CD quality (large files)
```

---

### `--i-frame-interval` — Keyframe interval

**Default:** `60` frames

An I-frame (keyframe) stores the complete frame. P-frames only store what changed since the last frame. A group of one I-frame plus its following P-frames is called a GOP (Group of Pictures).

**Effect on output:**
- **Smaller interval (e.g. 30):** More I-frames → larger file, but faster seek and better recovery from decoder errors. Better for high-motion content where many blocks change each frame.
- **Larger interval (e.g. 120):** Fewer I-frames → smaller file, but slower seek. Better for static or slow-moving content.
- Each I-frame includes a full codebook (~1.5 KB) plus all pixel data, so frequent I-frames add significant overhead.

**Examples:**
```cmd
encode input.mp4 --i-frame-interval 30    :: more keyframes, larger file
encode input.mp4 --i-frame-interval 60    :: default
encode input.mp4 --i-frame-interval 120   :: fewer keyframes, smaller file
```

---

### `--dither` / `--no-dither` — Dithering

**Default:** dithering **on**

The GBA displays RGB555 (32,768 colors). Dithering uses Floyd-Steinberg error diffusion to simulate more colors by spreading quantization error to neighboring pixels. This reduces visible color banding on gradients (sky, skin tones, shadows).

**Effect on output:**
- With dithering: smoother gradients, slight film-grain texture, slightly slower encoding
- Without dithering: faster encoding, visible color banding on smooth gradients

**Examples:**
```cmd
encode input.mp4              :: dithering on (default)
encode input.mp4 --no-dither  :: faster encoding, lower quality
```

---

### `--duration`

**Default:** full video

Controls how much of the source video to encode.

- `--duration full` or omit `--duration`: encode the entire video
- `--duration N`: encode only the first N seconds

**Examples:**
```cmd
encode input.mp4               :: full video
encode input.mp4 --duration 60  :: first 60 seconds only
```

---

### `--max-workers` — Parallel workers

**Default:** all CPU cores

Controls how many parallel processes are used for GOP codebook generation and frame encoding.

**Effect on output:**
- More workers → faster encoding, higher peak RAM usage
- Fewer workers → slower encoding, lower RAM usage
- Each worker holds ~1 GOP worth of frames in RAM (~60 frames × 1.1 MB = ~66 MB)

**Examples:**
```cmd
encode input.mp4 --max-workers 2   :: slower but less RAM
encode input.mp4 --max-workers 4   :: default on 4-core CPU
```

---

### `--no-audio` — Skip audio

Encode video only, no audio track.

```cmd
encode input.mp4 --no-audio
```

---

### `--skip-build` — Skip ROM compilation

Run the encoder but don't compile the `.gba` file. Useful for testing encoder output before building.

```cmd
encode input.mp4 --skip-build
```

---

## File Size Reference

Approximate output sizes at default settings (11.9455 fps, 11025 Hz audio):

| Duration | Video only | With audio |
|----------|-----------|------------|
| 1 minute | ~1.4–3.3 MB | ~2.1–4.0 MB |
| 7 minutes | ~10–23 MB | ~14–27 MB |
| 30 minutes | ~42–99 MB | ~58–115 MB |

A standard 32 MB flash cartridge holds approximately:
- ~7 min at 19.9 fps + 22050 Hz audio
- ~15 min at 11.9 fps + 11025 Hz audio
- ~25 min at 11.9 fps, no audio

---

## GBA Hardware Constraints

| Property | Value |
|----------|-------|
| Screen resolution | 240×160 pixels |
| Color depth | RGB555 (32,768 colors) |
| VBlank rate | 59.7275 Hz |
| CPU | ARM7TDMI @ 16.78 MHz |
| EWRAM | 256 KB (frame buffer) |
| ROM max | 32 MB (standard cartridge) |

The encoder automatically handles all of these constraints. The letterboxing ensures your video fits the 240×160 screen without distortion.

---

## Controls (on GBA)

| Button | Action |
|--------|--------|
| START or A | Pause / Resume |
| RIGHT | Fast forward 3 seconds |
| LEFT | Rewind 3 seconds |
| SELECT | Toggle free-play mode |
| B | Mute / Unmute audio |

---

## Installation

### Python dependencies
```cmd
pip install -r requirements.txt
```

### ffmpeg (required for audio and pre-transcoding)
- Windows: download from [ffmpeg.org](https://ffmpeg.org/download.html) and add to PATH
- Or: `winget install ffmpeg`

### devkitPro (required to compile the ROM)
Follow the guide at [devkitpro.org](https://devkitpro.org/wiki/Getting_Started).
Install the `gba-dev` group which includes `libgba`.

---

## Compiling the ULC Audio Tools

The ULC codec (`ulc-codec/`) provides `ulcencodetool` and `ulcdecodetool` for compressing and decompressing audio. These are PC tools used by the encoder pipeline — they are **not** needed to run the GBA ROM.

### Prerequisites

- GCC (via MSYS2 — the same MSYS2 that ships with devkitPro)
- `make`

> **Important:** Use the **MSYS2** shell, not MINGW64. The MINGW64 shell lacks the system headers (`math.h`, etc.) needed to compile libfourier.

### Steps

**1. Open the correct shell**

```cmd
C:\devkitPro\msys2\msys2_shell.cmd -msys2
```

Or from PowerShell:
```powershell
C:\devkitPro\msys2\msys2_shell.cmd -defterm -no-start -msys2
```

**2. Install gcc and make (first time only)**

```bash
pacman -S --noconfirm gcc make
```

**3. Initialize the libfourier submodule (first time only)**

```bash
cd /d/GitHub/GBA_Video_Encoder/ulc-codec
git submodule update --init --recursive
```

If the submodule is empty (no internet or git issues), clone it manually:

```bash
git clone https://github.com/Aikku93/libfourier libfourier
```

**4. Compile**

```bash
cd /d/GitHub/GBA_Video_Encoder/ulc-codec
make all
```

This builds both tools into `ulc-codec/release/`:
- `ulcencodetool.exe` — compress WAV → `.ulc`
- `ulcdecodetool.exe` — decompress `.ulc` → WAV

To build only the encoder:
```bash
make encodetool
```

### Usage

```bash
# Compress a WAV file to ULC at 32 kbps, block size 512
ulcencodetool input.wav output.ulc 32 -blocksize:512

# Decompress a ULC file back to WAV
ulcdecodetool output.ulc decoded.wav

# VBR mode (quality 64 ≈ ~70 kbps)
ulcencodetool input.wav output.ulc -64

# ABR mode (average 48 kbps)
ulcencodetool input.wav output.ulc 48,0.5
```

The encoder pipeline calls `ulcencodetool` automatically when `--audio-format ulc` is used. The compiled binary is searched in `ulc-codec/release/` first, then in PATH.

---

## Commands

```cmd
:: Full pipeline (encode + compile)
encode input.mp4

:: Encode only, skip compilation
encode input.mp4 --skip-build

:: Compile only (uses existing source/ files)
build

:: Test with 60 seconds at higher quality
encode input.mp4 --duration 60 --fps 19.9092 --audio-sample-rate 22050

:: Smallest possible file
encode input.mp4 --fps 11.9455 --audio-sample-rate 11025

:: Best quality (large file)
encode input.mp4 --fps 19.9092 --audio-sample-rate 22050

:: Experimental lower-FPS tests for smoothness
encode input.mp4 --fps 9.9546
encode input.mp4 --fps 8.5325
```

---

## Troubleshooting

### Video plays too fast or too slow
The FPS is automatically snapped to a GBA-native value. If playback speed is wrong, check that `VIDEO_FPS` in `source/video_data.h` matches the expected value (e.g. `119455` for 11.9455 fps).

### Audio out of sync
Use a GBA-native audio rate. If you passed `--audio-sample-rate 16000`, it was snapped to 11025 Hz. The `SAMPLE_RATE` define in `source/audio_data.h` shows the actual rate used.

### Out of memory during encoding
Reduce workers: `encode input.mp4 --max-workers 2`

### ROM too large for cartridge
- Reduce FPS: `--fps 11.9455`
- Reduce audio rate: `--audio-sample-rate 11025`
- Remove audio: `--no-audio`
- Encode shorter clip: `--duration 300`

### Build fails
Run `build.bat` manually and check the error output. Ensure `DEVKITPRO` and `DEVKITARM` environment variables point to your devkitPro installation.

---

## License

Derivative projects must be open source. Commercial use prohibited without permission from the original author.
