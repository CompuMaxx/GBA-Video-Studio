#!/usr/bin/env python3

import subprocess
import tempfile
import os
import struct
from pathlib import Path
from pydub import AudioSegment
import numpy as np

class AudioEncoder:
    """Audio encoder: extracts audio from a video file and converts it to GBA PCM format."""

    # Valid GBA audio sample rates
    VALID_RATES = [11025, 22050, 44100]

    def __init__(self, sample_rate=11025):
        # Snap to nearest valid GBA audio rate
        self.sample_rate = min(self.VALID_RATES, key=lambda x: abs(x - sample_rate))
        if self.sample_rate != sample_rate:
            print(f"  Audio rate snapped: {sample_rate} Hz → {self.sample_rate} Hz (nearest GBA-native)")
        self.bytes_per_second = self.sample_rate  # mono, 8-bit PCM
    
    def extract_audio_from_video(self, video_path: str, duration: float, start_time: float = 0.0,
                                  i_frame_timestamps=None, frame_count=None, volume_percent=100):
        """
        Extract audio from a video file and optionally adjust volume.
        volume_percent: 100 = original, 200 = double, 50 = half.
        """
        print(f"Extracting audio from video...")
        print(f"  Sample rate: {self.sample_rate} Hz")
        print(f"  Audio duration: {duration:.2f}s")
        print(f"  Volume: {volume_percent}%")
        
        with tempfile.NamedTemporaryFile(suffix=".wav", delete=False) as temp_audio:
            temp_audio_path = temp_audio.name
        
        try:
            # Use ffmpeg to extract audio
            cmd = ["ffmpeg", "-i", video_path]
            if start_time > 0:
                cmd.extend(["-ss", str(start_time)])
            if duration > 0:
                cmd.extend(["-t", str(duration)])
            cmd.extend([
                "-vn",                   # no video
                "-acodec", "pcm_s16le",  # 16-bit PCM
                "-y",                    # overwrite output
                temp_audio_path
            ])
            
            result = subprocess.run(cmd, capture_output=True, text=True)
            if result.returncode != 0:
                print(f"❌ ffmpeg audio extraction failed: {result.stderr}")
                return None
            
            # Load and process audio with pydub
            sound = AudioSegment.from_file(temp_audio_path)
            sound = sound.set_channels(1).set_frame_rate(self.sample_rate).set_sample_width(1)
            
            # Volume adjustment
            if volume_percent != 100:
                sound = sound + (20 * np.log10(volume_percent / 100.0))
            
            actual_audio_duration = sound.duration_seconds
            if actual_audio_duration < duration:
                print(f"⚠️  Actual audio duration ({actual_audio_duration:.2f}s) < requested ({duration:.2f}s). Trimming.")
                duration = actual_audio_duration
            
            raw_data = sound.raw_data
            pcm8 = list(raw_data)
            
            # Ensure 4-byte alignment
            while len(pcm8) % 4 != 0:
                pcm8.append(0x80)  # GBA silence center value
            
            # Compute per-frame audio offsets
            frame_audio_offsets = None
            if frame_count is not None:
                frame_audio_offsets = []
                for i in range(frame_count):
                    timestamp = i / frame_count * duration
                    offset = int(timestamp * self.bytes_per_second)
                    frame_audio_offsets.append(min(offset, len(pcm8) - 1))
            
            # Compute I-frame audio offsets
            i_frame_audio_offsets = []
            if i_frame_timestamps:
                for timestamp in i_frame_timestamps:
                    offset = int(timestamp * self.bytes_per_second)
                    i_frame_audio_offsets.append(min(offset, len(pcm8) - 1))
            
            print(f"✓ Audio extracted: {len(pcm8)} bytes")
            print(f"✓ I-frame audio offsets: {len(i_frame_audio_offsets)} points")
            
            return bytes(pcm8), i_frame_audio_offsets, frame_audio_offsets
            
        finally:
            if os.path.exists(temp_audio_path):
                os.unlink(temp_audio_path)
    
    def _write_binary(self, path: Path, data: bytes):
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("wb") as f:
            f.write(data)

    def _write_int32_bin(self, path: Path, values: list):
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open("wb") as f:
            for value in values:
                f.write(struct.pack("<I", value))

    def write_audio_header(self, path_h: Path, audio_data: bytes, duration: float,
                            i_frame_audio_offsets=None, frame_audio_offsets=None):
        """Generate C wrapper header for binary audio data."""
        guard = "AUDIO_DATA_H"
        
        with path_h.open("w", encoding="utf-8") as f:
            f.write(f"""#ifndef {guard}
#define {guard}

#include <gba_types.h>

// Audio parameters
#define SAMPLE_RATE {self.sample_rate}
#define AUDIO_BYTES_PER_SECOND {self.bytes_per_second}
#define AUDIO_DURATION_MS {int(duration * 1000)}
#define audio_data_len {len(audio_data)}

// I-frame audio offset count
#define I_FRAME_AUDIO_OFFSET_COUNT {len(i_frame_audio_offsets) if i_frame_audio_offsets else 0}

extern const unsigned char audio_data_bin[audio_data_len];
#define audio_data audio_data_bin
""")
            
            if i_frame_audio_offsets:
                f.write(f"extern const unsigned char i_frame_audio_offsets_bin[{len(i_frame_audio_offsets) * 4}];\n")
                f.write("#define i_frame_audio_offsets ((const unsigned int *)i_frame_audio_offsets_bin)\n")
            
            if frame_audio_offsets:
                f.write(f"#define FRAME_AUDIO_OFFSET_COUNT {len(frame_audio_offsets)}\n")
                f.write(f"extern const unsigned char frame_audio_offsets_bin[{len(frame_audio_offsets) * 4}];\n")
                f.write("#define frame_audio_offsets ((const unsigned int *)frame_audio_offsets_bin)\n")
            
            f.write(f"\n#endif // {guard}\n")
    
    def write_audio_bin_files(self, output_dir: Path, audio_data: bytes,
                               i_frame_audio_offsets=None, frame_audio_offsets=None):
        """Generate binary files for audio data and offsets."""
        self._write_binary(output_dir / "audio_data.bin", audio_data)
        if i_frame_audio_offsets:
            self._write_int32_bin(output_dir / "i_frame_audio_offsets.bin", i_frame_audio_offsets)
        if frame_audio_offsets:
            self._write_int32_bin(output_dir / "frame_audio_offsets.bin", frame_audio_offsets)
                                # Do not generate or append to a C TU here; the Makefile's bin2o rule
                                # converts the .bin files into object files and provides the symbols.
