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

### 🔴 High Impact — ROM Size

**1. Global/shared codebook across GOPs**
- Status: **Pending**
- Currently each I-frame transmits a full 1536-byte codebook (256×6 bytes)
- A single global codebook trained on keyframes, transmitted once at stream start,
  would eliminate per-I-frame overhead (~18 KB/min at 10 fps savings)
- Risk: lower quality on scenes very different from training data
- Variant: global base + per-GOP delta (only changed entries)

**2. Entropy coding on P-frame indices**
- Status: **Pending**
- Indices are currently fixed-width (4/6/8 bits)
- Huffman on the index distribution could reduce P-frame size 10–20%
- The GBA ARM7TDMI can decode simple Huffman tables in real time

**3. Remove the "all sub-blocks in same segment" constraint**
- Status: **Pending**
- A 4×4 macroblock can only use 4-bit encoding if all 4 of its updated sub-blocks
  map to the same 16-entry codebook segment. If any falls outside, all 4 use 8-bit.
- Encoding each sub-block independently with its best available mode would reduce
  P-frame size by an estimated 15–25%

**4. Increase codebook to 512 or 1024 entries**
- Status: **Pending**
- 0xFF is reserved as COLOR_BLOCK_MARKER, capping effective entries at 254
- Move the marker to a per-frame flag bit to free the full 256 entries
- A larger codebook would improve quality and/or compression at the same FPS

---

### 🟡 Medium Impact — Video Quality / Compression

**5. Scene-change detection for I-frame placement**
- Status: **Pending**
- Currently I-frames are placed at fixed intervals (--i-frame-interval) or when
  >70% of blocks change (`force_i_threshold`)
- Detect scene cuts in the encoder and force I-frames exactly at those points
- Avoids oversized P-frames immediately after a cut

**6. Adaptive GOP length**
- Status: **Pending**
- Slow-changing scenes could use longer GOPs (120+ frames) to amortize codebook cost
- Fast scenes or scene cuts should use shorter GOPs

**7. Extended motion vector range**
- Status: **Pending**
- Current range: ±7 pixels (4 bits per component). Effective block range ±3 (odd pixel offsets are rounded down)
- Proposal: ±15 pixels using 5 bits, or half-pixel precision
- Requires bitstream format change

**8. ADPCM: stereo support**
- Status: **Pending**
- Currently mono (DMA channel A only)
- Using DMA channels A + B with double-buffering would enable stereo
- Worth doing if source content has meaningful stereo separation

---

### 🟡 Medium Impact — Decoder Performance

**9. I-frame next-codebook preloading**
- Status: **Partially done** (codebook is preloaded, but not the full frame data)
- The RGB555 codebook for the next I-frame is pre-converted during idle VBlank time
- Preloading the full I-frame decode into the inactive EWRAM buffer during the last
  P-frames of a GOP would eliminate the visible "hitch" on scene changes

---

### 🟢 Low Impact / Quality of Life

**10. I-frame index table for instant seek**
- Status: **Pending**
- Currently the decoder searches I-frames linearly (up to 30 frames per call)
  on each LEFT/RIGHT seek in PCM mode
- An `i_frame_offsets[]` table in the ROM header would make seek O(1)
- The encoder already tracks I-frame timestamps — just needs to emit the table

**11. Bounds checking in BitReader**
- Status: **Pending**
- `inner_src` advances without checking for end-of-stream
- Malformed or truncated data causes reads past ROM into unmapped GBA memory (crash)
- Low priority since data is generated by the encoder under controlled conditions

**12. Pause with frozen frame (PCM)**
- Status: **Pending**
- Currently pausing loops on VBlankIntrWait without stopping the decoder
- Proposal: copy the current frame to a static buffer and halt the decoder completely on pause

---

## Capacity Reference (32 MB cartridge)

At default settings (9.9546 fps, PCM 18157 Hz):

| Content | Video MB/min | Audio MB/min | Total MB/min | Max runtime |
|---------|-------------|-------------|-------------|-------------|
| Static/slow | ~0.8 | ~1.05 | ~1.85 | ~17 min |
| Average | ~1.6 | ~1.05 | ~2.65 | ~12 min |
| High motion | ~3.2 | ~1.05 | ~4.25 | ~7.5 min |

Switching to ADPCM at 18157 Hz saves ~0.53 MB/min on audio (+~2–3 min on average content).

Implementing items 1–3 from the TODO could reduce video size by an estimated 20–35%,
adding another 2–4 minutes of capacity at average quality settings.
