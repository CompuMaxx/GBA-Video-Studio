
## GBA Video Player — Deep Technical Analysis

---

### 1. Video Encoding Pipeline

#### Overall Architecture (3-Phase)

```
Video → ffmpeg transcode (exact GBA FPS, 240×160, letterbox)
      → Frame extraction → YUV444 2×2 blocks → memmap on disk
      → Phase 1: GOP codebook generation (parallel, MiniBatchKMeans)
      → Phase 2: Codebook sorting by usage frequency
      → Phase 3: Parallel frame encoding (I/P frames, bitstream output)
      → C header/source files (video_data.c/h, audio_data.c/h)
```

#### Color Space: YUV444 internally, YUV420 on output

Internally every 2×2 pixel block is stored as **12 bytes** (4Y + 4Cb + 4Cr — full chroma per pixel). At output time `convert_yuv444_codebook_to_yuv420()` averages the 4 Cb values and 4 Cr values down to 1 each, producing **6 bytes per codebook entry** (4Y + 1Cb + 1Cr). This is the format the GBA decoder reads.

The YUV coefficients used are non-standard:
```python
Y  = 0.2857R + 0.5714G + 0.1429B   # ≈ BT.601 but rounded to 2/7, 4/7, 1/7
Cb = -0.1429R - 0.2857G + 0.4286B
Cr =  0.3571R - 0.2857G - 0.0714B
```
These are chosen so the inverse (YUV→RGB) can be approximated with cheap integer shifts on the GBA (`d_r = cr<<1`, `d_g = (cb>>1)+cr`, `d_b = cb<<1`).

#### VQ Codebook (core_encoder.py)

- **Size**: 256 entries, but index 0xFF is reserved as `COLOR_BLOCK_MARKER`, so only **254 effective entries**.
- **Training**: `MiniBatchKMeans` with `batch_size=1000`, `n_init=3`, `max_iter=200`. One codebook per GOP (default 60 frames).
- **Block classification**: Each 4×4 macroblock is classified as either:
  - **Color block** — all four 2×2 sub-blocks have Y-channel variance ≤ threshold (default 10.0). Encoded as `0xFF` + 1 byte index. Saves 2 bytes vs texture mode.
  - **Texture block** — 4 separate 2×2 sub-block indices.
- **Codebook sorting**: After training, entries are sorted by usage frequency (descending) so the most-used entries get the lowest indices, enabling the small/medium codebook modes.

#### I-Frame Format

```
[0x00] [256×6 bytes codebook] [per-macroblock data...]
```
Each macroblock: either `[0xFF][idx]` (color, 2 bytes) or `[idx0][idx1][idx2][idx3]` (texture, 4 bytes).

For a 240×160 frame: 60×40 = 2400 macroblocks. Worst case (all texture): 1 + 1536 + 9600 = **11,137 bytes per I-frame**. Best case (all color): 1 + 1536 + 4800 = **6,337 bytes**.

#### P-Frame Format (3-tier frequency coding)

```
[0x01]
[motion compensation data: zone_bitmap + strips]
[detail_zone_bitmap u16] [color_zone_bitmap u16]
Per active detail zone:
  [small_seg_bitmap u16]
  Per active small segment (16 entries, 4-bit indices):
    [num_blocks u8] [bitmap+position pairs] [4-bit bitstream]
  [medium_seg_bitmap u8]
  Per active medium segment (64 entries, 6-bit indices):
    [num_blocks u8] [bitmap+position pairs] [6-bit bitstream]
  [full_seg: num_blocks u8] [bitmap+position pairs] [8-bit bitstream]
Per active color zone:
  [count u8] [zone_relative_idx u8][codebook_idx u8] × count
```

The 3-tier system is the key compression mechanism:
- **Small (4-bit)**: block fits within one 16-entry segment → 4 bits/index
- **Medium (6-bit)**: block fits within one 64-entry segment → 6 bits/index  
- **Full (8-bit)**: fallback → 8 bits/index

A block only qualifies for small/medium if **all 4 of its updated sub-blocks** map to the same segment. This is a significant constraint — if even one sub-block falls outside the segment, the whole macroblock falls back to full 8-bit encoding.

#### Motion Compensation (motion_compensation.py)

- **Granularity**: 8×8 pixel blocks (= 4×4 in 2×2-block coordinates)
- **Search**: Hierarchical diamond search — large (step 4) → medium (step 2) → small (step 1)
- **Range**: ±7 pixels in both axes
- **Motion vector encoding**: 1 byte — high nibble = dy+7, low nibble = dx+7
- **Acceptance criteria**: motion must reduce the number of 2×2 blocks needing update by ≥ 2 (`DEFAULT_MIN_IMPROVEMENT_THRESHOLD`), AND the remaining updates must be ≤ 6 (`DEFAULT_UPDATE_THRESHOLD`)
- **Strip merging**: consecutive 8×8 blocks with the same motion vector on the same row are merged into strips (3 bytes: position + encoded_mv + count)
- **Application**: motion compensation modifies the reference frame before P-frame diff calculation — it doesn't write to VRAM directly during encoding

On the decoder side, motion compensation uses DMA3 to copy 8×8 pixel strips from VRAM (previous frame) to the EWRAM buffer.

---

### 2. GBA Decoder (video_decoder.c)

#### Memory Layout

| Buffer | Location | Size | Purpose |
|--------|----------|------|---------|
| `VideoRenderer_ewramBuffer` | EWRAM | 240×160×2 = 75,600 bytes | Decoded frame (u16 RGB555) |
| `s_unified_codebook_raw` | IWRAM | 256×6+4 = 1,540 bytes | YUV codebook (aligned) |
| `s_rgb555_buf[2]` | IWRAM | 2×256×4 = 2,048 bytes | Double-buffered RGB555 codebook |
| Offset tables | IWRAM | ~1,440 bytes | Pre-computed pixel offsets |

#### Codebook Pre-decoding Pipeline

The key performance optimization: YUV→RGB555 conversion happens **once per I-frame**, not per pixel. The `convert_yuv_to_rgb555()` function converts all 256 codebook entries to pre-computed `RGB555_Struct` values. Each entry stores 4 u16 pixels (a 2×2 block) directly.

The YUV→RGB formula used in the decoder:
```c
d_r =  (cr << 1)
d_g =  (cb >> 1) + cr
d_b =  (cb << 1)
// Per pixel: R = clip(Y + d_r), G = clip(Y - d_g), B = clip(Y + d_b)
```
This is a fast integer approximation — no multiply, just shifts and adds.

#### Codebook Double-Buffering

`s_rgb555_buf[2]` with `s_rgb555_idx` toggling between 0 and 1. The **preloading system** (`VideoDecoder_preload_codebook`) converts the next I-frame's codebook into the inactive buffer during idle VBlank time, so when the I-frame arrives, the RGB555 codebook is already ready. This is done in two separate VBlank calls (first: copy YUV codebook; second: convert to RGB555) to spread the work.

#### I-Frame Decoding

Simple linear scan: 2400 macroblocks, each either `decode_color_block()` (4×4 upsampled from one 2×2 entry) or `decode_big_block()` (4 separate 2×2 entries). Both use 32-bit writes (`*(u32*)`) to write two pixels at once.

#### P-Frame Decoding

1. **Motion compensation** (`decode_motion_compensation`): reads zone_bitmap, iterates strips, uses DMA3 to copy 8×8 pixel rows from VRAM (previous frame) to EWRAM buffer. The source is `(u16*)VRAM` — the previous frame still in VRAM.
2. **Texture updates** (`decode_segment`): called once per active segment per zone. Uses `BitReader` to read 4/6/8-bit indices from the packed bitstream.
3. **Color updates**: simple loop — read zone_relative_idx + codebook_idx, call `decode_color_block`.

#### Performance Bottlenecks

**1. `decode_segment` pointer arithmetic**: The function takes `const u8** src` and does manual pointer arithmetic to skip the bitmap+position section before initializing `BitReader`. The skip logic (`*src += (num_blocks >> 1) * 3; if (num_blocks & 1) *src += 2`) is correct but requires the decoder to scan through position data it doesn't use in the skip phase.

**2. `decode_normal_4x4_block` bitmap loop**: Called for every updated macroblock. The inner loop iterates 4 times with a branch per sub-block. With 4-bit indices, this is called very frequently. The `static const u16 sub_offsets[4]` array lookup adds a memory access per iteration.

**3. Motion compensation DMA overhead**: Each strip issues one DMA3 call per row of the 8×8 block (8 DMA calls per strip). DMA setup overhead is non-trivial on GBA. For a frame with many small strips, this could be significant.

**4. I-frame codebook copy**: `copy_unified_codebook` handles alignment manually with a complex byte-by-byte preamble before the DMA bulk copy. The alignment check logic (`if ((u32)src & 1)`, `if ((u32)src & 2)`) modifies `*out_ptr` in ways that are hard to follow and could be a source of subtle bugs.

**5. `VideoDecoder_find_next_i_frame`**: Searches up to 30 frames per call, called repeatedly from the main loop during idle time. With `frame_offsets[]` in ROM, each access is a ROM read. No I-frame index table exists — the TODO in the README confirms this is a known issue.

**6. Single-buffer rendering**: The EWRAM buffer is decoded into, then DMA-copied to VRAM. There's no double-buffering of the frame buffer itself, so tearing is possible if the DMA copy and decode overlap. The `should_copy` flag in `main.c` mitigates this but doesn't eliminate it.

---

### 3. Audio System

#### Format

- **Encoding**: Raw 8-bit unsigned PCM, mono
- **Sample rates**: 11025, 22050, or 44100 Hz (snapped to nearest)
- **Playback**: GBA DirectSound channel A, DMA1 in repeat mode, Timer 0 as sample clock
- **Silence value**: 0x80 (center of unsigned 8-bit range)

#### Size Impact

This is the dominant ROM size problem. At 11025 Hz (the default):
- **1 second = 11,025 bytes ≈ 10.8 KB**
- **1 minute = 661,500 bytes ≈ 646 KB**
- **7 minutes = ~4.4 MB** just for audio

At 22050 Hz, audio doubles to ~1.3 MB/minute. The README confirms: "adding audio increases size directly equal to your sample rate."

For a 32 MB ROM with ~4 MB overhead (GBA header, code, codebook data), you have roughly **28 MB** for video+audio. At 11025 Hz and ~3.5 MB/min video, audio consumes ~646 KB/min, leaving ~2.85 MB/min for video — about **9.8 minutes** theoretical maximum at 11025 Hz.

#### Audio Sync

The `frame_audio_offsets[]` array stores a byte offset into `audio_data[]` for every frame. On audio desync (detected by `delayed_frame` counter), `sound_play()` is called with the correct offset to resync. This is a simple but effective approach.

#### Limitations

1. **No compression**: Raw PCM is the most space-inefficient audio format. ADPCM (IMA or Yamaha) would give ~4:1 compression with minimal quality loss, reducing audio to ~2.7 KB/s at 11025 Hz.
2. **8-bit unsigned**: Low dynamic range (48 dB). The README mentions "low noise" — this is likely quantization noise from the 8-bit format combined with the GBA's DAC characteristics.
3. **Mono only**: No stereo support.
4. **No per-frame I-frame offset sync**: The `i_frame_audio_offsets` array is generated but the main loop uses `frame_audio_offsets` for sync, which is correct. However, the `i_frame_audio_offsets` array is written to the C source but never referenced in the decoder — dead data.

---

### 4. bit_reader.h

#### Design

A fixed-width bitstream reader supporting 4, 6, or 8 bits per read. Key design choices:

```c
typedef struct {
    const u8** src_ptr;   // pointer to caller's src pointer (for finish)
    const u8*  inner_src; // local copy (avoids double-pointer dereference per read)
    u32        bit_buffer;
    u8         bits_in_buf;
    u8         bit_len;
    u8         bit_mask;
} BitReader;
```

**Fill strategy**: `BitReader_fill` loads bytes into `bit_buffer` until `bits_in_buf > 24`. This means the buffer always has 25–32 bits available after a fill, so for 4-bit reads you can do 6 reads before needing to refill; for 8-bit reads, 3 reads.

**8-bit fast path**: `if (r->bit_len == 8) return *r->inner_src++;` — bypasses the bit buffer entirely for full-byte reads. Smart optimization.

**`BitReader_finish`**: Rewinds `inner_src` by `bits_in_buf >> 3` bytes to account for bytes loaded into the buffer but not consumed. This is critical for correct sequential parsing — the caller's `src` pointer must be left pointing at the next unread byte.

#### Issues

1. **`BitReader_fill` condition**: `while (r->bits_in_buf <= 24)` — this fills until `bits_in_buf` is 25–32. But the check in `BitReader_read` is `if (r->bits_in_buf < r->bit_len)`. For 4-bit reads, this means fill is only triggered when `bits_in_buf < 4`, but fill loads until `> 24`. This is correct but means fill is called very infrequently (every ~7 reads for 4-bit). The `<= 24` threshold is conservative — could be `<= 8` for 4-bit reads, but the current approach is safe.

2. **No bounds checking**: `inner_src` advances without checking for end-of-stream. If the bitstream is malformed or the frame data is corrupted, this will read past the end of the data array — a potential crash on GBA (reading past ROM into unmapped space).

3. **`IWRAM_CODE` on an inline function**: `BitReader_read` is marked `IWRAM_CODE static inline`. The `inline` hint and `IWRAM_CODE` (which forces the function into IWRAM via a linker section attribute) may conflict — the compiler may or may not inline it. If not inlined, the function body is in IWRAM which is fast; if inlined, the attribute is irrelevant. This is fine in practice but the annotation is misleading.

4. **`bit_mask` stored as `u8`**: For 8-bit reads, `(1 << 8) - 1 = 255` which fits in u8. For 4-bit: `(1 << 4) - 1 = 15`. Both fit. But the mask is only used in the non-8-bit path, so this is fine.

---

### 5. core_encoder.py — VQ Codebook, I/P Frame Encoding, Motion Compensation

#### Codebook Generation Inefficiencies

**1. Per-GOP codebook, no cross-GOP sharing**: Each GOP of 60 frames trains its own 254-entry codebook from scratch. This means every I-frame carries a full 1,536-byte codebook payload. For a 10-minute video at ~12 fps with 60-frame GOPs, that's ~120 I-frames × 1,536 bytes = **184 KB** just in codebook data. A shared global codebook (trained once on a representative sample) would eliminate this overhead but reduce per-scene quality.

**2. MiniBatchKMeans with `n_init=3`**: Three random initializations are run and the best is kept. For 254 clusters on potentially thousands of blocks, this is the dominant encoding time cost. `n_init=1` with a good initialization (e.g., k-means++) would be faster with minimal quality loss.

**3. `quantize_blocks_distance_numba` is O(n×254)**: For every block in every P-frame, a full linear scan of 254 codebook entries is done. With 2400 macroblocks × 4 sub-blocks = 9600 blocks per frame, and 3 quantization calls per block (small, medium, full), that's ~28,800 × 254 = **7.3M distance computations per frame**. A KD-tree or product quantization would be dramatically faster, but Numba's JIT makes the current approach tolerable.

**4. Triple quantization per block**: In `encode_p_frame_unified`, every updated sub-block calls `quantize_blocks_unified_segmented` (small), `quantize_blocks_unified_medium` (medium), AND `quantize_blocks_unified` (full) — three separate full codebook scans. Since small and medium are just subsets of the full codebook, a single full quantization pass could determine all three results simultaneously.

**5. Color block fallback threshold**: The `color_fallback_threshold` (default 10.0) determines when a classified "color block" falls back to texture mode. The distance metric is MSE/4 over 12 bytes. A threshold of 10.0 means an average per-pixel error of ~3.2 in YUV space — fairly tight. Blocks near the threshold boundary will oscillate between modes across frames, causing visual artifacts.

#### I-Frame Compression Inefficiencies

**1. No entropy coding on indices**: Codebook indices are stored as raw bytes (or packed bits). Even after frequency sorting, the distribution is likely Zipfian — Huffman or arithmetic coding on the indices could reduce I-frame size by 20–40%.

**2. Color block detection threshold**: The variance threshold (default 10.0) for classifying a 4×4 block as a "color block" is applied to each 2×2 sub-block independently. A 4×4 block with slight gradient (variance just above 10.0) is encoded as 4 separate indices instead of 1, even though visually it might look uniform. Raising the threshold increases color block ratio and reduces I-frame size.

**3. Codebook written in full on every I-frame**: Even if the codebook is identical to the previous GOP's codebook (e.g., static scene), the full 1,536 bytes are retransmitted. A codebook delta encoding or a "reuse previous codebook" flag would help for slow-changing content.

#### P-Frame Compression Inefficiencies

**1. The "all sub-blocks in same segment" constraint**: A 4×4 macroblock can only use 4-bit small encoding if all 4 of its updated sub-blocks map to the same 16-entry segment. In practice, if 3 sub-blocks map to segment 0 and 1 maps to segment 1, the entire macroblock falls back to 8-bit full encoding — wasting 4 bits per sub-block. A per-sub-block segment selection (with a small overhead to signal which segment each sub-block uses) would improve compression.

**2. Zone bitmap overhead**: Two u16 bitmaps (detail + color) per P-frame = 4 bytes. With 10 zones (160/16 = 10), only 10 bits are used out of 16. The upper 6 bits are always zero — minor waste.

**3. `accumulate_unchanged_blocks`**: Before P-frame encoding, unchanged blocks are copied from `prev_blocks` into `current_blocks`. This is correct (prevents ghosting from quantization drift) but means the encoder's "previous frame" state diverges from the decoder's state if the decoder applies motion compensation differently. The encoder applies motion compensation to the reference frame before diff calculation, but `accumulate_unchanged_blocks` uses the original `prev_blocks` — this could cause subtle encoder/decoder state divergence.

**4. Motion vector granularity**: Motion vectors are in pixel units (±7 pixels) but applied to 2×2 block coordinates as `dy // 2` and `dx // 2`. This means odd pixel offsets are rounded down — a 1-pixel motion is treated as 0-pixel motion at the block level. Effective motion range is ±3 blocks (±6 pixels), not ±7.

**5. No bidirectional prediction**: Only the immediately previous frame is used as reference. B-frames (using both previous and next frames) are not implemented, which is expected given GBA memory constraints.

---

### 6. Architectural Limitations for 32 MB ROM

#### Current Data Budget (from video_data.h)

The current 30-second `.gba` file has:
- `VIDEO_TOTAL_BYTES = 4,144,510` (~4.0 MB for ~30s video)
- `VIDEO_FRAME_COUNT = 597` at `VIDEO_FPS = 199092` (~19.9 fps)
- Audio at 11025 Hz: 30s × 11025 = ~330 KB

So ~4.3 MB total for 30 seconds = **~8.6 MB/minute**.

At this rate, a 32 MB ROM (minus ~256 KB for GBA ROM header + code) holds about **3.7 minutes**. The README claims 7 minutes — that's achievable at lower FPS (11.9 fps) with more static content.

#### The Hard Limits

| Resource | Limit | Impact |
|----------|-------|--------|
| ROM size | 32 MB | Hard ceiling on total data |
| GBA CPU | ~16.78 MHz ARM7TDMI | Decoder must finish in ~1/12 s per frame |
| IWRAM | 32 KB | Codebook + decoder code must fit |
| EWRAM | 256 KB | Frame buffer (75.6 KB) + stack |
| VRAM | 96 KB | Mode 3: 75.6 KB for 240×160×16bpp |

#### What's Eating the ROM

1. **Audio (PCM)**: At 11025 Hz, 1 minute = 646 KB. This is linear and unavoidable with raw PCM.
2. **I-frame codebooks**: 1,536 bytes × (frames/60) I-frames. At 12 fps, 1 minute = 12 I-frames × 1,536 = 18 KB/minute — minor.
3. **I-frame pixel data**: ~6,000–11,000 bytes per I-frame. At 12 fps, 1 minute = ~144 KB/minute.
4. **P-frame data**: The dominant video cost. Depends heavily on content motion.

#### Key Bottlenecks Preventing Longer Videos

1. **Uncompressed PCM audio** is the single biggest inefficiency. Switching to 4-bit IMA ADPCM would reduce audio from 646 KB/min to ~161 KB/min at 11025 Hz — saving ~485 KB/minute, adding ~3 extra minutes to a 32 MB ROM.

2. **No global/shared codebook**: Per-GOP codebooks mean every I-frame carries 1,536 bytes of codebook. A single global codebook (trained on keyframes) would eliminate this, saving ~18 KB/minute but more importantly enabling smaller I-frames.

3. **No run-length encoding on P-frame bitmaps**: The zone/segment bitmaps and position indices have no compression. For static scenes, many zones will have zero updates — the bitmap handles this, but within active zones, position indices are raw bytes.

4. **The 254-entry codebook ceiling**: With only 254 usable entries (one reserved for `COLOR_BLOCK_MARKER`), quality is limited. The marker could be moved to a separate flag bit in the frame header, freeing the full 256 entries and slightly improving quality/compression.

5. **`frame_offsets[]` array**: `VIDEO_FRAME_COUNT × 4 bytes` = 597 × 4 = 2,388 bytes for 30 seconds. For a 7-minute video at 12 fps, that's 5040 × 4 = ~20 KB — minor but worth noting.

6. **No adaptive GOP length**: GOP length is fixed at 60 frames regardless of scene content. A scene cut forces a new I-frame anyway (via `force_i_threshold`), but slow-changing scenes could use longer GOPs (120+ frames) to amortize the codebook cost.

---

### Summary of Key Findings

| Area | Issue | Severity |
|------|-------|----------|
| Audio | Raw 8-bit PCM — no compression | 🔴 Critical (dominant ROM cost) |
| Encoder | Triple quantization per block (3× redundant codebook scans) | 🟡 Performance |
| Encoder | Per-GOP codebook retransmitted on every I-frame | 🟡 Size |
| Encoder | "All sub-blocks same segment" constraint causes excessive 8-bit fallback | 🟡 Compression ratio |
| Decoder | No I-frame index table — linear search up to 30 frames per call | 🟡 Performance |
| Decoder | Motion compensation: 8 DMA calls per strip (one per row) | 🟠 Performance |
| bit_reader | No bounds checking — crash risk on malformed data | 🟠 Robustness |
| Encoder | Motion vector pixel→block rounding loses odd-pixel offsets | 🟢 Minor |
| Encoder | `COLOR_BLOCK_MARKER` wastes 1 codebook entry | 🟢 Minor |
| Decoder | `copy_unified_codebook` alignment logic is fragile | 🟢 Robustness |

Análisis completo. Aquí está la lista de TODOs organizada por impacto:

---

## TODO — Optimizaciones del proyecto

### 🔴 ALTO IMPACTO — Compresión de audio

**1. IMA ADPCM para audio (4:1 reducción)**
- Actualmente: PCM 8-bit sin comprimir → 11025 bytes/segundo
- Con IMA ADPCM: 4 bits por muestra → ~2756 bytes/segundo
- Impacto: +3 minutos de capacidad en un cartucho de 32 MB
- Requiere: encoder Python que genere ADPCM, decoder en C en el GBA
- El GBA puede decodificar ADPCM en tiempo real sin problema de CPU

**2. Soporte de audio estéreo opcional**
- Actualmente solo mono (DMA channel A)
- Usar DMA channel A + B para estéreo con doble buffer
- Útil para música con separación L/R

---

### 🔴 ALTO IMPACTO — Compresión de video

**3. Codebook compartido entre GOPs adyacentes**
- Actualmente: cada GOP tiene su propio codebook de 256 entradas × 6 bytes = 1536 bytes por I-frame
- Propuesta: codebook global entrenado sobre todo el video, transmitido una sola vez al inicio
- Riesgo: menor calidad en escenas muy distintas
- Variante: codebook base global + delta por GOP (solo las entradas que cambian)

**4. Aumentar el tamaño del codebook a 512 o 1024 entradas**
- Actualmente limitado a 255 entradas (0xFF reservado como marcador)
- Cambiar el marcador de color block a un mecanismo diferente (e.g. byte de tipo antes del bloque)
- Más entradas → mejor calidad visual con el mismo número de bloques

**5. Eliminar la restricción "todos los sub-bloques en el mismo segmento"**
- En P-frames, un bloque 4×4 solo puede usar el codebook pequeño (4-bit) si sus 4 sub-bloques caen en el mismo segmento de 16 entradas
- Si uno cae fuera, se usa el fallback de 8-bit para todos
- Propuesta: codificar cada sub-bloque independientemente con su mejor modo
- Impacto estimado: 15-25% reducción en P-frames

**6. Bloques de color 4×4 reales (no solo 2×2 upsampled)**
- Actualmente el "color block" es un solo codebook entry upsampled a 4×4
- Propuesta: detectar bloques donde los 4 sub-bloques son similares entre sí y usar un solo índice con interpolación bilineal
- Mejor calidad en gradientes suaves

---

### 🟡 MEDIO IMPACTO — Compresión de video

**7. Compensación de movimiento con rango extendido**
- Actualmente: ±7 píxeles (codificado en 4 bits por componente)
- Propuesta: ±15 píxeles usando 5 bits, o vectores de media-pixel para mayor precisión
- Requiere cambio en el formato del bitstream y el decoder

**8. Codebook adaptativo por zona**
- Actualmente: un codebook por GOP para toda la pantalla
- Propuesta: codebooks separados para zonas con contenido muy diferente (e.g. subtítulos vs imagen)
- Complejidad alta, ganancia moderada

**9. Entropía coding para índices de codebook**
- Actualmente: índices de tamaño fijo (4/6/8 bits)
- Propuesta: Huffman o Exponential-Golomb sobre los índices más frecuentes
- El GBA puede decodificar Huffman simple en tiempo real
- Estimado: 10-20% reducción adicional en P-frames

**10. Detección de escenas para forzar I-frames**
- Actualmente: I-frame cada N frames fijo, o cuando >70% de bloques cambian
- Propuesta: detectar cortes de escena en el encoder y forzar I-frame exactamente ahí
- Evita P-frames con >50% de bloques cambiados que son más grandes que un I-frame

---

### 🟡 MEDIO IMPACTO — Rendimiento del decoder

**11. Mover más código crítico a IWRAM**
- `decode_i_frame` y `decode_p_frame` están en ROM (flash)
- Mover las funciones de decodificación de bloques a IWRAM con `IWRAM_CODE`
- El acceso a IWRAM es 2-3× más rápido que ROM en el ARM7TDMI
- Impacto: puede permitir FPS más altos sin perder frames

**12. Doble buffer de EWRAM**
- Actualmente: decode → EWRAM → DMA → VRAM (single buffer)
- Propuesta: dos buffers EWRAM alternados, decodificar en el buffer inactivo mientras el activo se muestra
- Elimina el tearing y permite decodificar durante el período de display
- Requiere 2× 76800 bytes = 150 KB de EWRAM (disponible: 256 KB)

**13. Predecodificación de I-frame durante P-frames**
- Actualmente: el codebook del siguiente I-frame se precarga, pero los datos del frame no
- Propuesta: durante los últimos P-frames de un GOP, predecodificar el I-frame siguiente en el buffer inactivo
- Elimina el "hitch" visible en cada I-frame

**14. Optimizar el BitReader para ARM7TDMI**
- El BitReader actual usa un buffer de 32 bits con fill-on-demand
- Propuesta: reescribir en ARM assembly con instrucciones de barrel shift
- El ARM7TDMI tiene instrucciones de shift muy eficientes

---

### 🟢 BAJO IMPACTO / CALIDAD DE VIDA

**15. Índice de I-frames en el header**
- Actualmente: el decoder busca I-frames linealmente al hacer seek
- Propuesta: incluir tabla de offsets de I-frames en `video_data.h`
- Hace el seek instantáneo en lugar de O(n)

**16. Metadatos de video en el header**
- Añadir duración total, título, thumbnail (32×20 pixels) al inicio del ROM
- Útil para launchers y emuladores

**17. Modo de pausa con imagen congelada**
- Actualmente: al pausar, el decoder sigue consumiendo CPU
- Propuesta: al pausar, copiar el frame actual a un buffer estático y detener el decoder completamente

**18. Soporte para resoluciones menores**
- Actualmente: siempre 240×160
- Propuesta: soporte para 120×80 (quarter resolution) con upscaling 2× en el decoder
- Permite videos más largos a costa de calidad visual

**19. Encoder: checkpoint/resume**
- Si el encoder se interrumpe, los codebooks en `temp/` se pierden
- Propuesta: guardar el estado del encoder y permitir reanudar desde el último GOP completado

**20. Encoder: estimación de tamaño antes de encodear**
- Analizar el video y estimar el tamaño final antes de procesar
- Advertir si el resultado no cabrá en el cartucho objetivo

---

### Resumen de impacto en capacidad del cartucho (32 MB)

| Optimización | Ganancia estimada |
|---|---|
| IMA ADPCM audio | +3 min |
| Codebook compartido entre GOPs | +1-2 min |
| Eliminar restricción de segmento | +0.5-1 min |
| Entropía coding de índices | +0.5-1 min |
| **Total potencial** | **+5-7 min** |
