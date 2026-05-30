#!/usr/bin/env python3
"""
Audio encoder for GBA video player.

Supported --audio-format values:
  pcm   — 8-bit signed PCM, 1 byte/sample. Direct DMA playback, no decode.
  adpcm — IMA ADPCM 4-bit, 0.5 bytes/sample (~50% smaller than PCM).
          Decoded in the VBlank ISR on the GBA; played back via DMA.
          Uses IMA9 ADPCM (compatible with Damian Yerrick's decoder).
"""

import subprocess
import tempfile
import os
import struct
import re
from pathlib import Path
from pydub import AudioSegment
import numpy as np


# ---------------------------------------------------------------------------
# IMA ADPCM encoder (IMA9 - compatible with Damian Yerrick's decoder)
# ---------------------------------------------------------------------------

_STEP_ADJ = [-1, -1, -1, -1, 2, 4, 7, 12]  # IMA9

_STEP_TAB = [
        7,    8,    9,   10,   11,   12,   13,   14,   16,   17,
       19,   21,   23,   25,   28,   31,   34,   37,   41,   45,
       50,   55,   60,   66,   73,   80,   88,   97,  107,  118,
      130,  143,  157,  173,  190,  209,  230,  253,  279,  307,
      337,  371,  408,  449,  494,  544,  598,  658,  724,  796,
      876,  963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
     2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
     5894, 6484, 7132, 7845, 8630, 9493,10442,11487,12635,13899,
    15289,16818,18500,20350,22385,24623,27086,29794,32767,
]

def ima9_rescale(step, code):
    """IMA9 rescale function (matches GBA decoder)."""
    diff = step >> 3
    if code & 1: diff += step >> 2
    if code & 2: diff += step >> 1
    if code & 4: diff += step
    if (code & 7) == 7: diff += step >> 1
    if code & 8: diff = -diff
    return diff

def encode_adpcm(pcm16: np.ndarray) -> bytes:
    predictor = 0
    step_idx  = 0
    out       = bytearray()
    cur_byte  = 0

    for i, raw_sample in enumerate(pcm16):
        sample = int(raw_sample)

        step_idx = max(0, min(88, step_idx))
        step = _STEP_TAB[step_idx]

        diff = sample - predictor
        sign = 0
        if diff < 0:
            sign = 8
            diff = -diff

        # Cuantización IMA9: 4 * diff // step
        code = (4 * diff) // step
        if code > 7: code = 7
        # IMA9: code 7 → 6 (mapeo especial)
        if code == 7: code = 6

        recon = ima9_rescale(step, code | sign)
        predictor += recon
        if predictor < -32768: predictor = -32768
        if predictor >  32767: predictor =  32767
        step_idx += _STEP_ADJ[code]

        nibble = code | sign
        if i & 1:
            out.append((nibble << 4) | cur_byte)
        else:
            cur_byte = nibble

    if len(pcm16) & 1:
        out.append(cur_byte)

    while len(out) % 4 != 0:
        out.append(0x00)

    return bytes(out)


def parse_sample_rate(value):
    """
    Parse sample rate from string like '11k', '22k', '18k', '44k', or raw number.
    Returns integer sample rate.
    """
    if isinstance(value, int):
        return value

    value = str(value).lower().strip()

    match = re.match(r'^(\d+)\s*k$', value)
    if match:
        rate = int(match.group(1))
        if rate == 11: return 11025
        if rate == 18: return 18157
        if rate == 22: return 22050
        if rate == 44: return 44100
        return rate * 1000

    try:
        return int(value)
    except ValueError:
        raise ValueError(
            f"Invalid sample rate: {value}. "
            "Use numbers like 11025, 18157, or shortcuts like 11k, 18k, 22k, 44k"
        )


class AudioEncoder:
    """
    Audio encoder: extracts audio from video → GBA-compatible bytes.

    Supported audio_format values:
      'pcm'   — signed 8-bit PCM (default). 1 byte/sample. DMA direct.
      'adpcm' — IMA ADPCM 4-bit. 0.5 bytes/sample (~50% smaller).
                Decoded in the VBlank ISR on the GBA; played via DMA.
    """

    FORMAT_PCM   = "pcm"
    FORMAT_ADPCM = "adpcm"

    def __init__(self, sample_rate: int = 11025, audio_format: str = "pcm"):
        self.sample_rate = parse_sample_rate(sample_rate)
        print(f"  Sample rate : {self.sample_rate} Hz")

        if audio_format not in (self.FORMAT_PCM, self.FORMAT_ADPCM):
            raise ValueError(
                f"audio_format must be 'pcm' or 'adpcm', got {audio_format!r}"
            )
        self.audio_format = audio_format

        if self.audio_format == self.FORMAT_PCM:
            self.bytes_per_second = self.sample_rate           # 1 byte/sample
        else:  # ADPCM
            self.bytes_per_second = (self.sample_rate + 1) // 2  # 0.5 bytes/sample

    def extract_audio_from_video(
        self,
        video_path: str,
        duration: float,
        start_time: float = 0.0,
        i_frame_timestamps=None,
        frame_count=None,
        volume_percent: float = 100.0,
        temp_dir: str = None,
    ):
        """
        Extract audio from video and convert to GBA-ready bytes.
        Returns (audio_bytes, i_frame_audio_offsets, frame_audio_offsets).

        temp_dir: if provided, save intermediate WAV there instead of system temp.
        """
        print(f"Extracting audio from video...")
        print(f"  Sample rate : {self.sample_rate} Hz")
        print(f"  Format      : {self.audio_format.upper()}")
        print(f"  Duration    : {duration:.2f}s")
        print(f"  Volume      : {volume_percent}%")

        if temp_dir:
            Path(temp_dir).mkdir(parents=True, exist_ok=True)
            wav_path   = str(Path(temp_dir) / "audio.wav")
            keep_files = True
        else:
            _wav_tmp = tempfile.NamedTemporaryFile(suffix=".wav", delete=False)
            wav_path   = _wav_tmp.name
            _wav_tmp.close()
            keep_files = False

        try:
            # Extract 16-bit mono PCM via ffmpeg
            cmd = ["ffmpeg", "-i", video_path]
            if start_time > 0:
                cmd.extend(["-ss", str(start_time)])
            if duration > 0:
                cmd.extend(["-t", str(duration)])
            cmd.extend([
                "-vn", "-acodec", "pcm_s16le",
                "-ac", "1", "-ar", str(self.sample_rate),
                "-y", wav_path,
            ])
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                print(f"❌ ffmpeg failed: {result.stderr}")
                return None

            # Load + optional volume adjust
            sound = (
                AudioSegment.from_file(wav_path)
                .set_channels(1)
                .set_frame_rate(self.sample_rate)
                .set_sample_width(2)
            )
            if volume_percent != 100.0:
                sound = sound + (20.0 * np.log10(volume_percent / 100.0))

            actual_dur = sound.duration_seconds
            if actual_dur < duration:
                print(f"⚠  Audio shorter than requested ({actual_dur:.2f}s). Trimming.")
                duration = actual_dur

            pcm16 = np.frombuffer(sound.raw_data, dtype=np.int16)

            if self.audio_format == self.FORMAT_PCM:
                pcm8 = (pcm16.astype(np.int32) >> 8).clip(-128, 127).astype(np.int8)
                audio_bytes = bytearray(pcm8.tobytes())
                while len(audio_bytes) % 4 != 0:
                    audio_bytes.append(0x00)
                audio_bytes = bytes(audio_bytes)
            else:  # ADPCM
                audio_bytes = bytes(bytearray(encode_adpcm(pcm16)))

            total = len(audio_bytes)

            # Per-frame byte offsets (simple linear mapping for PCM and ADPCM)
            frame_audio_offsets = None
            if frame_count is not None:
                frame_audio_offsets = []
                for i in range(frame_count):
                    ts  = i / frame_count * duration
                    off = int(ts * self.bytes_per_second)
                    # ADPCM: cada byte contiene 2 samples (nibble bajo + nibble alto).
                    # El offset debe ser par para que el decoder lea los nibbles
                    # en el orden correcto. Un offset impar invierte los nibbles
                    # y hace que el predictor diverja → audio distorsionado/atenuado.
                    if self.audio_format == self.FORMAT_ADPCM:
                        off &= ~1  # redondear hacia abajo al byte par más cercano
                    frame_audio_offsets.append(min(off, total - 1))

            i_frame_audio_offsets = []
            if i_frame_timestamps:
                for ts in i_frame_timestamps:
                    off = int(ts * self.bytes_per_second)
                    if self.audio_format == self.FORMAT_ADPCM:
                        off &= ~1
                    i_frame_audio_offsets.append(min(off, total - 1))

            pcm_size = len(pcm16)
            print(f"✓ Audio ({self.audio_format.upper()}): {total} bytes  "
                  f"(vs {pcm_size} samples = {pcm_size} bytes PCM8 = "
                  f"{total / max(1, pcm_size) * 100:.0f}%)")
            return audio_bytes, i_frame_audio_offsets, frame_audio_offsets

        finally:
            if not keep_files and os.path.exists(wav_path):
                os.unlink(wav_path)

    # ------------------------------------------------------------------
    def _write_binary(self, path: Path, data: bytes):
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("wb") as f:
            f.write(data)

    def _write_int32_bin(self, path: Path, values: list):
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("wb") as f:
            for v in values:
                f.write(struct.pack("<I", v))

    def write_audio_header(
        self,
        path_h: Path,
        audio_data: bytes,
        duration: float,
        i_frame_audio_offsets=None,
        frame_audio_offsets=None,
    ):
        """Write include/video/audio_data.h."""
        guard   = "AUDIO_DATA_H"
        fmt_val = 0 if self.audio_format == self.FORMAT_PCM else 1

        with path_h.open("w", encoding="utf-8") as f:
            f.write(f"#ifndef {guard}\n#define {guard}\n\n")
            f.write("#include <gba_types.h>\n\n")
            f.write("// Audio parameters\n")
            f.write(f"#define SAMPLE_RATE            {self.sample_rate}\n")
            f.write(f"#define AUDIO_BYTES_PER_SECOND {self.bytes_per_second}\n")
            f.write(f"#define AUDIO_DURATION_MS      {int(duration * 1000)}\n")
            f.write(f"#define audio_data_len         {len(audio_data)}\n\n")
            f.write("// 0 = PCM 8-bit signed (DMA direct)\n")
            f.write("// 1 = IMA ADPCM 4-bit (decoded in VBlank ISR)\n")
            f.write(f"#define AUDIO_FORMAT {fmt_val}\n\n")
            f.write(f"#define I_FRAME_AUDIO_OFFSET_COUNT "
                    f"{len(i_frame_audio_offsets) if i_frame_audio_offsets else 0}\n\n")
            f.write(f"extern const unsigned char audio_data_bin[audio_data_len];\n")
            f.write(f"#define audio_data audio_data_bin\n")

            if i_frame_audio_offsets:
                n = len(i_frame_audio_offsets)
                f.write(f"extern const unsigned char i_frame_audio_offsets_bin[{n * 4}];\n")
                f.write("#define i_frame_audio_offsets "
                        "((const unsigned int *)i_frame_audio_offsets_bin)\n")

            if frame_audio_offsets:
                n = len(frame_audio_offsets)
                f.write(f"#define FRAME_AUDIO_OFFSET_COUNT {n}\n")
                f.write(f"extern const unsigned char frame_audio_offsets_bin[{n * 4}];\n")
                f.write("#define frame_audio_offsets "
                        "((const unsigned int *)frame_audio_offsets_bin)\n")

            f.write(f"\n#endif // {guard}\n")

    def write_audio_bin_files(
        self,
        output_dir: Path,
        audio_data: bytes,
        i_frame_audio_offsets=None,
        frame_audio_offsets=None,
    ):
        """Write binary data files consumed by the Makefile bin2o rule."""
        self._write_binary(output_dir / "audio_data.bin", audio_data)
        if i_frame_audio_offsets:
            self._write_int32_bin(
                output_dir / "i_frame_audio_offsets.bin", i_frame_audio_offsets
            )
        if frame_audio_offsets:
            self._write_int32_bin(
                output_dir / "frame_audio_offsets.bin", frame_audio_offsets
            )
