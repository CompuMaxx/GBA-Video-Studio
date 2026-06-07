# GBA Video Player — Technical Notes & TODO

---

## Current State

### Audio Formats

#### PCM (8-bit signed, `--audio-format pcm`)
- Direct DMA playback from ROM via DMA1 + Timer 0
- Any sample rate 6500–44100 Hz (integer steps)
- Full playback controls: pause, mute, seek (LEFT/RIGHT)
- 1 byte per sample → ~18 KB/s at 18157 Hz

#### ADPCM (IMA 4-bit, `--audio-format adpcm`)
- Decoded in real-time by a Timer 1 ISR (cascade of Timer 0), independent of VBlank
- Sample rate snapped to a GBA nice rate — a rate where `Timer0_reload` divides 280896
  (CPU cycles per VBlank) exactly, guaranteeing zero accumulated A/V drift
- 0.5 bytes per sample → ~9 KB/s at 18157 Hz (~50% smaller than PCM)
- **All controls disabled** — the IMA predictor state accumulates from stream start
  and cannot be rewound without audio corruption
- Maximum supported FPS: **14.9319** (19.9092 FPS is PCM-only)

**ADPCM nice rates (Damian Yerrick's table):**

| Reload | Real rate (Hz) | Samples/frame |
|--------|----------------|---------------|
| 2508 | 6689.48 | 112 |
| 1596 | 10512.04 | 176 |
| 1463 | 11467.68 | 192 |
| 1254 | 13378.96 | 224 |
| 924 | 18157.16 | 304 |
| 836 | 20068.44 | 336 |
| 798 | 21024.08 | 352 |
| 627 | 26757.92 | 448 |
| 532 | 31536.12 | 528 |
| 462 | 36314.32 | 608 |
| 399 | 42048.16 | 704 |

### Video

- 240×160, RGB555, YUV444 internal with YUV420 output (4Y + 1Cb + 1Cr per 2×2 block)
- VQ codebook: 254 usable entries (0xFF reserved as COLOR_BLOCK_MARKER) per GOP
- 3-tier P-frame compression: 4-bit (small segment), 6-bit (medium), 8-bit (full)
- Motion compensation: diamond search ±7 pixels, 8×8 pixel blocks
- GBA-native FPS: 5.9727 – 19.9092 Hz

### Defaults

| Parameter | Default | Notes |
|-----------|---------|-------|
| `--fps` | 9.9546 | Good balance for most content |
| `--audio-sample-rate` | 18157 | Mid-quality, works with both formats |
| `--audio-format` | `pcm` | Compatible with all FPS values |
| `--i-frame-interval` | 60 | |
| `--duration` | full | |

---

## TODO

---

## Capacity Reference (32 MB cartridge)

At default settings (9.9546 fps, PCM 18157 Hz):

| Content | Video MB/min | Audio MB/min | Total MB/min | Max runtime |
|---------|-------------|-------------|-------------|-------------|
| Static/slow | ~0.8 | ~1.05 | ~1.85 | ~17 min |
| Average | ~1.6 | ~1.05 | ~2.65 | ~12 min |
| High motion | ~3.2 | ~1.05 | ~4.25 | ~7.5 min |

Switching to ADPCM at 18157 Hz saves ~0.53 MB/min on audio (+~2–3 min on average content).
