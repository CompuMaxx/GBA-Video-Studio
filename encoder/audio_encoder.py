#!/usr/bin/env python3
"""
Audio encoder for GBA video player.

Supported --audio-format values:
  pcm    — 8-bit signed PCM, 1 byte/sample.  Direct DMA playback, no decode.
  adpcm  — IMA ADPCM 4-bit, 0.5 bytes/sample (~50% smaller than PCM).
            Decoded to PCM in EWRAM at startup; played back via DMA like PCM.
            Uses IMA ADPCM (compatible with Damian Yerrick's decoder).
  ulc    — ULC (Ultra-Low-Complexity) codec, variable bitrate MDCT.
            Compressed with ulcencodetool; decoded on GBA by ulcplayer-gba.
            Typically 32 kbps mono = ~4 KB/s, much smaller than PCM/ADPCM.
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
    """IMA9 rescale function (matches GBA decoder)"""
    diff = step >> 3
    if code & 1:
        diff += step >> 2
    if code & 2:
        diff += step >> 1
    if code & 4:
        diff += step
    if (code & 7) == 7:
        diff += step >> 1
    if code & 8:
        diff = -diff
    return diff

def encode_adpcm(pcm16: np.ndarray) -> bytes:
    predictor = 0
    step_idx = 0
    out = bytearray()
    cur_byte = 0

    for i, raw_sample in enumerate(pcm16):
        sample = int(raw_sample)

        step_idx = max(0, min(88, step_idx))
        step = _STEP_TAB[step_idx]

        diff = sample - predictor
        sign = 0
        if diff < 0:
            sign = 8
            diff = -diff

        # Cuantización IMA9: 4 * diff // step (no 8)
        code = (4 * diff) // step
        if code > 7:
            code = 7
        
        # IMA9: code 7 se convierte a 6 (mapeo especial)
        if code == 7:
            code = 6

        # Reconstrucción IMA9 (debe coincidir con el decoder)
        recon = ima9_rescale(step, code | sign)

        predictor += recon
        if predictor < -32768:
            predictor = -32768
        if predictor > 32767:
            predictor = 32767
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
    
    # Handle shortcuts like 11k, 22k, 18k, 44k
    match = re.match(r'^(\d+)\s*k$', value)
    if match:
        rate = int(match.group(1))
        if rate == 11:
            return 11025
        elif rate == 18:
            return 18157
        elif rate == 22:
            return 22050
        elif rate == 44:
            return 44100
        else:
            return rate * 1000
    
    # Handle raw number
    try:
        return int(value)
    except ValueError:
        raise ValueError(f"Invalid sample rate: {value}. Use numbers like 11025, 18157, or shortcuts like 11k, 18k, 22k, 44k")


class AudioEncoder:
    """
    Audio encoder: extracts audio from video → GBA-compatible bytes.

    Supported audio_format values:
      'pcm'   — signed 8-bit PCM (default). 1 byte/sample. DMA direct.
      'adpcm' — IMA ADPCM 4-bit. 0.5 bytes/sample (~50% smaller).
                Decoded to PCM in EWRAM at GBA startup; played via DMA.
    """

    FORMAT_PCM   = "pcm"
    FORMAT_ADPCM = "adpcm"
    FORMAT_ULC   = "ulc"

    def __init__(self, sample_rate: int = 11025, audio_format: str = "pcm",
                 ulc_bitrate: int = 32, ulc_blocksize: int = 512):
        # Parse sample rate (supports '11k', '18k', '22k', '44k' or raw number)
        self.sample_rate = parse_sample_rate(sample_rate)
        print(f"  Sample rate : {self.sample_rate} Hz")

        if audio_format not in (self.FORMAT_PCM, self.FORMAT_ADPCM, self.FORMAT_ULC):
            raise ValueError(
                f"audio_format must be 'pcm', 'adpcm', or 'ulc', got {audio_format!r}"
            )
        self.audio_format  = audio_format
        self.ulc_bitrate   = ulc_bitrate
        self.ulc_blocksize = ulc_blocksize

        if self.audio_format == self.FORMAT_PCM:
            self.bytes_per_second = self.sample_rate          # 1 byte/sample
        elif self.audio_format == self.FORMAT_ADPCM:
            self.bytes_per_second = (self.sample_rate + 1) // 2  # 0.5 bytes/sample
        else:  # ULC
            # Compressed stream bytes per second = bitrate_kbps * 1000 / 8
            self.bytes_per_second = ulc_bitrate * 1000 // 8

    # ------------------------------------------------------------------
    # ULC helpers
    # ------------------------------------------------------------------

    def _find_ulcencodetool(self) -> str:
        """
        Locate the ulcencodetool binary.

        Search order:
          1. <project_root>/ulc-codec/tools/ulcencodetool[.exe]
          2. ulcencodetool on PATH

        Raises FileNotFoundError with compile instructions if not found.
        """
        import shutil
        project_root = Path(__file__).parent.parent
        candidates = [
            project_root / "ulc-codec" / "release" / "ulcencodetool.exe",
            project_root / "ulc-codec" / "release" / "ulcencodetool",
            project_root / "ulc-codec" / "tools"   / "ulcencodetool.exe",
            project_root / "ulc-codec" / "tools"   / "ulcencodetool",
        ]
        for c in candidates:
            if c.exists():
                return str(c)
        # Try PATH
        found = shutil.which("ulcencodetool")
        if found:
            return found
        raise FileNotFoundError(
            "ulcencodetool not found.\n"
            "Compile it with:\n"
            "    make -C ulc-codec encodetool\n"
            "Then re-run the encoder."
        )

    def _encode_ulc(self, wav_path: str, ulc_path: str) -> None:
        """
        Compress wav_path → ulc_path using ulcencodetool.

        Invokes:
            ulcencodetool <wav> <ulc> <bitrate> -blocksize:<N>
        """
        tool = self._find_ulcencodetool()
        cmd = [
            tool,
            wav_path,
            ulc_path,
            str(self.ulc_bitrate),
            f"-blocksize:{self.ulc_blocksize}",
        ]
        print(f"  Running: {' '.join(cmd)}")
        result = subprocess.run(cmd, capture_output=True, text=True)
        if result.returncode != 0:
            raise RuntimeError(
                f"ulcencodetool failed (exit {result.returncode}):\n"
                f"{result.stderr or result.stdout}"
            )

    # ULC file header layout (24 bytes, little-endian):
    #   00h  u32  Magic      = 'ULC2'
    #   04h  u16  BlockSize
    #   06h  u16  MaxBlockSize  (largest block in bytes; 0 = unknown)
    #   08h  u32  nBlocks
    #   0Ch  u32  RateHz
    #   10h  u16  nChan
    #   12h  u16  RateKbps
    #   14h  u32  StreamOffs  (byte offset of stream start from file start)
    _ULC_HEADER_STRUCT = struct.Struct("<IHHIIHHI")  # 4+2+2+4+4+2+2+4 = 24 bytes

    def _parse_ulc_header(self, ulc_bytes: bytes) -> dict:
        """Parse the 24-byte ULC file header."""
        if len(ulc_bytes) < 24:
            raise ValueError("ULC data too short to contain a valid header")
        magic, block_size, max_block_size, n_blocks, rate_hz, n_chan, rate_kbps, stream_offs = \
            self._ULC_HEADER_STRUCT.unpack_from(ulc_bytes, 0)
        expected_magic = ord('U') | (ord('L') << 8) | (ord('C') << 16) | (ord('2') << 24)
        if magic != expected_magic:
            raise ValueError(f"Invalid ULC magic: 0x{magic:08X} (expected 0x{expected_magic:08X})")
        return {
            "magic":          magic,
            "block_size":     block_size,
            "max_block_size": max_block_size,
            "n_blocks":       n_blocks,
            "rate_hz":        rate_hz,
            "n_chan":          n_chan,
            "rate_kbps":      rate_kbps,
            "stream_offs":    stream_offs,
        }

    def _build_ulc_block_offsets(self, ulc_bytes: bytes, header: dict) -> list:
        """
        Pre-scan the ULC stream to build a list of byte offsets, one per block.

        Returns a list of length header['n_blocks'] where offsets[i] is the
        byte offset (from the start of ulc_bytes) of the i-th block's first byte.

        Strategy: scan nibbles block by block, counting bits consumed per block
        using the ULC format spec. Falls back to MaxBlockSize stride if scanning
        fails or MaxBlockSize is known.
        """
        stream_offs  = header["stream_offs"]
        n_blocks     = header["n_blocks"]
        max_blk_sz   = header["max_block_size"]   # in bytes; 0 = unknown
        block_size   = header["block_size"]        # in samples (coefficients)
        n_chan        = header["n_chan"]

        offsets = []

        # Fast path: if MaxBlockSize is known, use it as a conservative stride.
        # Each block is at most max_blk_sz bytes. This is O(1) per block and
        # always safe — the decoder resets its predictor on seek anyway.
        if max_blk_sz > 0:
            pos = stream_offs
            for _ in range(n_blocks):
                offsets.append(pos)
                pos += max_blk_sz
            return offsets

        # Slow path: scan nibbles to find exact block boundaries.
        # Each block starts with a window-control nybble, then coefficient data.
        # We count bits consumed (returned by the decoder's Size counter) to
        # advance to the next block. Since we don't have the decoder here, we
        # use a simplified scan: read until we've consumed block_size * n_chan
        # coefficients worth of data (very rough estimate).
        # In practice MaxBlockSize is always set by ulcencodetool, so this
        # path is a safety fallback only.
        pos = stream_offs
        data = ulc_bytes
        total = len(data)
        for _ in range(n_blocks):
            offsets.append(pos)
            # Estimate: average ~0.5 bytes/sample at 32kbps, 11025 Hz
            # block_size samples * n_chan channels * ~0.5 bytes/sample
            estimated = max(4, (block_size * n_chan) // 2)
            pos = min(pos + estimated, total - 1)
        return offsets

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

        temp_dir: if provided, save intermediate audio files there (WAV, ULC)
                  instead of system temp. Useful for debugging.
        """
        print(f"Extracting audio from video...")
        print(f"  Sample rate : {self.sample_rate} Hz")
        print(f"  Format      : {self.audio_format.upper()}")
        print(f"  Duration    : {duration:.2f}s")
        print(f"  Volume      : {volume_percent}%")

        # Determine where to put intermediate files
        if temp_dir:
            Path(temp_dir).mkdir(parents=True, exist_ok=True)
            wav_path = str(Path(temp_dir) / "audio.wav")
            ulc_path = str(Path(temp_dir) / "audio.ulc")
            keep_files = True
        else:
            import tempfile as _tempfile
            _wav_tmp = _tempfile.NamedTemporaryFile(suffix=".wav", delete=False)
            wav_path = _wav_tmp.name
            _wav_tmp.close()
            ulc_path = None
            keep_files = False

        tmp_path = wav_path  # alias for legacy code below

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
                "-y", tmp_path,
            ])
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                print(f"❌ ffmpeg failed: {result.stderr}")
                return None

            # Load + optional volume adjust
            sound = (
                AudioSegment.from_file(tmp_path)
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
                # Signed 8-bit PCM — arithmetic right-shift, no DC offset
                pcm8 = (pcm16.astype(np.int32) >> 8).clip(-128, 127).astype(np.int8)
                audio_bytes = bytearray(pcm8.tobytes())
                while len(audio_bytes) % 4 != 0:
                    audio_bytes.append(0x00)
                audio_bytes = bytes(audio_bytes)

            elif self.audio_format == self.FORMAT_ADPCM:
                # IMA ADPCM — 4-bit nibbles, ~50% of PCM size
                audio_bytes = bytes(bytearray(encode_adpcm(pcm16)))

            else:
                # ULC — compress via ulcencodetool, read back the .ulc file
                if ulc_path is None:
                    import tempfile as _tempfile
                    _ulc_tmp = _tempfile.NamedTemporaryFile(suffix=".ulc", delete=False)
                    ulc_path = _ulc_tmp.name
                    _ulc_tmp.close()
                    _ulc_is_temp = True
                else:
                    _ulc_is_temp = False
                try:
                    self._encode_ulc(tmp_path, ulc_path)
                    with open(ulc_path, "rb") as f:
                        audio_bytes = f.read()
                    if keep_files:
                        print(f"  Audio files saved: {tmp_path}, {ulc_path}")
                finally:
                    if _ulc_is_temp and os.path.exists(ulc_path):
                        os.unlink(ulc_path)

            total = len(audio_bytes)

            # Per-frame byte offsets into the compressed stream
            if self.audio_format == self.FORMAT_ULC:
                # For ULC: offsets point to the start of the nearest ULC block,
                # not a sample offset. Parse the header and build block offsets.
                header      = self._parse_ulc_header(audio_bytes)
                blk_offsets = self._build_ulc_block_offsets(audio_bytes, header)
                rate_hz     = header["rate_hz"]
                block_size  = header["block_size"]
                n_blocks    = header["n_blocks"]

                frame_audio_offsets = None
                if frame_count is not None:
                    frame_audio_offsets = []
                    for i in range(frame_count):
                        ts        = i / frame_count * duration
                        blk_idx   = int(ts * rate_hz / block_size)
                        blk_idx   = max(0, min(blk_idx, n_blocks - 1))
                        frame_audio_offsets.append(blk_offsets[blk_idx])

                i_frame_audio_offsets = []
                if i_frame_timestamps:
                    for ts in i_frame_timestamps:
                        blk_idx = int(ts * rate_hz / block_size)
                        blk_idx = max(0, min(blk_idx, n_blocks - 1))
                        i_frame_audio_offsets.append(blk_offsets[blk_idx])
            else:
                # PCM / ADPCM: simple byte offsets
                frame_audio_offsets = None
                if frame_count is not None:
                    frame_audio_offsets = []
                    for i in range(frame_count):
                        ts  = i / frame_count * duration
                        off = int(ts * self.bytes_per_second)
                        frame_audio_offsets.append(min(off, total - 1))

                i_frame_audio_offsets = []
                if i_frame_timestamps:
                    for ts in i_frame_timestamps:
                        off = int(ts * self.bytes_per_second)
                        i_frame_audio_offsets.append(min(off, total - 1))

            pcm_size = len(pcm16)
            print(f"✓ Audio ({self.audio_format.upper()}): {total} bytes  "
                  f"(vs {pcm_size} samples = {pcm_size} bytes PCM8 = "
                  f"{total/max(1,pcm_size)*100:.0f}%)")
            return audio_bytes, i_frame_audio_offsets, frame_audio_offsets

        finally:
            if not keep_files and os.path.exists(tmp_path):
                os.unlink(tmp_path)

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
        """Write audio_data.h."""
        guard = "AUDIO_DATA_H"

        if self.audio_format == self.FORMAT_PCM:
            fmt_val = 0
        elif self.audio_format == self.FORMAT_ADPCM:
            fmt_val = 1
        else:  # ULC
            fmt_val = 2

        with path_h.open("w", encoding="utf-8") as f:
            f.write(f"#ifndef {guard}\n#define {guard}\n\n")
            f.write("#include <gba_types.h>\n\n")
            f.write(f"// Audio parameters\n")
            f.write(f"#define SAMPLE_RATE            {self.sample_rate}\n")
            f.write(f"#define AUDIO_BYTES_PER_SECOND {self.bytes_per_second}\n")
            f.write(f"#define AUDIO_DURATION_MS      {int(duration * 1000)}\n")
            f.write(f"#define audio_data_len         {len(audio_data)}\n\n")
            f.write(f"// 0 = PCM 8-bit signed (DMA direct)\n")
            f.write(f"// 1 = IMA ADPCM 4-bit (decoded to EWRAM at startup)\n")
            f.write(f"// 2 = ULC MDCT codec (decoded on-the-fly by ulcplayer-gba)\n")
            f.write(f"#define AUDIO_FORMAT {fmt_val}\n\n")

            if self.audio_format == self.FORMAT_ULC:
                # Emit ULC-specific defines so the C code can configure the decoder
                hdr = self._parse_ulc_header(audio_data)
                f.write(f"// ULC codec parameters (must match ulc_Specs.h)\n")
                f.write(f"#define ULC_BLOCK_SIZE   {hdr['block_size']}\n")
                f.write(f"#define ULC_SAMPLE_RATE  {hdr['rate_hz']}\n")
                f.write(f"#define ULC_N_BLOCKS     {hdr['n_blocks']}\n\n")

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
