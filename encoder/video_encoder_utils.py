#!/usr/bin/env python3

from typing import Optional
import pathlib
import struct
import textwrap
import subprocess
import os
from core_encoder import BYTES_PER_BLOCK

# ---------------------------------------------------------------------------
# GBA-native FPS values (tested and supported set)
# Reduced to values that work smoothly on hardware/emulator.
# Preferred quality tiers:
#  - High: 19.9092
#  - Medium: 14.9319
#  - Low: 11.9455
# Experimental/for-testing: 9.9546, 8.5325, 7.4659, 6.6364, 5.9727
# ---------------------------------------------------------------------------
GBA_NATIVE_FPS = {
    1: 19.9092,
    2: 14.9319,
    3: 11.9455,
    4: 9.9546,
    5: 8.5325,
    6: 7.4659,
    7: 6.6364,
    8: 5.9727,
}

# Valid GBA audio sample rates
GBA_AUDIO_RATES = [11025, 22050, 44100]

def nearest_gba_fps(fps: float) -> float:
    """Return the GBA-native FPS closest to the requested value."""
    return min(GBA_NATIVE_FPS.values(), key=lambda x: abs(x - fps))

def nearest_gba_audio_rate(rate: int) -> int:
    """Return the nearest valid GBA audio sample rate."""
    return min(GBA_AUDIO_RATES, key=lambda x: abs(x - rate))


def write_header(path_h: pathlib.Path, frame_cnt: int, total_bytes: int,
                 codebook_size: int, output_fps: float):
    """Generate C header file for video data."""
    guard = "VIDEO_DATA_H"
    DECODER_BYTES_PER_BLOCK = 6  # YUV420: 4Y + 1Cb + 1Cr

    with path_h.open("w", encoding="utf-8") as f:
        f.write(textwrap.dedent(f"""\
            #ifndef {guard}
            #define {guard}

            #define VIDEO_FRAME_COUNT   {frame_cnt}
            #define VIDEO_WIDTH         {240}
            #define VIDEO_HEIGHT        {160}
            #define VIDEO_TOTAL_BYTES   {total_bytes}
            #define VIDEO_FPS           {int(round(output_fps * 10000))}
            #define UNIFIED_CODEBOOK_SIZE {codebook_size}
            #define EFFECTIVE_UNIFIED_CODEBOOK_SIZE {254}

            // Frame type definitions
            #define FRAME_TYPE_I        0x00
            #define FRAME_TYPE_P        0x01

            // Special markers
            #define COLOR_BLOCK_MARKER  0xFF

            // Block parameters
            #define BLOCK_WIDTH         2
            #define BLOCK_HEIGHT        2
            #define BYTES_PER_BLOCK     {DECODER_BYTES_PER_BLOCK}

            extern const unsigned char video_data_bin[VIDEO_TOTAL_BYTES];
            extern const unsigned char frame_offsets_bin[VIDEO_FRAME_COUNT * 4];

            #define video_data video_data_bin
            #define frame_offsets ((const unsigned int *)frame_offsets_bin)

            #endif // {guard}
            """))


def _write_binary(path: pathlib.Path, data: bytes):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as f:
        f.write(data)


def _write_int32_bin(path: pathlib.Path, values: list):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("wb") as f:
        for value in values:
            f.write(struct.pack("<I", value))


def write_source(path_bin: pathlib.Path, data: bytes, frame_offsets: list):
    """Generate binary files for video data."""
    _write_binary(path_bin, data)
    offsets_path = path_bin.with_name("frame_offsets.bin")
    _write_int32_bin(offsets_path, frame_offsets)
    # Note: do NOT generate a C TU with INCBIN here — the Makefile already
    # converts .bin files into object files (bin2o). Creating a separate
    # `src/binary_data.c` defines the same symbols and causes multiple-definition
    # linker errors. Keep generation limited to writing the .bin files only.


def _get_video_info(video_path: str) -> tuple:
    """Return (src_fps, width, height, duration_seconds) using ffprobe."""
    try:
        result = subprocess.run(
            ["ffprobe", "-v", "error", "-select_streams", "v:0",
             "-show_entries", "stream=width,height,r_frame_rate,duration",
             "-of", "csv=p=0", video_path],
            capture_output=True, text=True, check=True
        )
        parts = result.stdout.strip().split(",")
        w = int(parts[0])
        h = int(parts[1])
        # r_frame_rate is "num/den"
        num, den = parts[2].split("/")
        fps = float(num) / float(den)
        dur = float(parts[3]) if len(parts) > 3 else 0.0
        return fps, w, h, dur
    except Exception:
        return None, None, None, None


def _compute_letterbox_crop(src_w: int, src_h: int, dst_w: int = 240, dst_h: int = 160) -> dict:
    """
    Compute ffmpeg vf filter string to fit src into dst while preserving aspect ratio.
    Adds black bars (letterbox/pillarbox) as needed.
    Returns dict with 'vf' key containing the filter string.
    """
    src_ratio = src_w / src_h
    dst_ratio = dst_w / dst_h

    if abs(src_ratio - dst_ratio) < 0.01:
        # Same ratio — just scale
        return {"vf": f"scale={dst_w}:{dst_h}"}

    if src_ratio > dst_ratio:
        # Wider than target — letterbox (black bars top/bottom)
        scaled_w = dst_w
        scaled_h = int(dst_w / src_ratio)
        if scaled_h % 2 != 0:
            scaled_h -= 1
        pad_y = (dst_h - scaled_h) // 2
        vf = f"scale={scaled_w}:{scaled_h},pad={dst_w}:{dst_h}:0:{pad_y}:black"
    else:
        # Taller than target — pillarbox (black bars left/right)
        scaled_h = dst_h
        scaled_w = int(dst_h * src_ratio)
        if scaled_w % 2 != 0:
            scaled_w -= 1
        pad_x = (dst_w - scaled_w) // 2
        vf = f"scale={scaled_w}:{scaled_h},pad={dst_w}:{dst_h}:{pad_x}:0:black"

    return {"vf": vf}


def _transcode_to_temp(video_path: str, target_fps: float, duration: Optional[float],
                       full_duration: bool, tmp_dir: pathlib.Path,
                       src_w: int, src_h: int) -> str:
    """
    Use ffmpeg to pre-transcode the video to exact target FPS and 240x160
    with letterboxing. Returns path to the temp video file.
    """
    tmp_video = str(tmp_dir / "input_resampled.mp4")
    lb = _compute_letterbox_crop(src_w, src_h)
    vf = lb["vf"]

    cmd = ["ffmpeg", "-y", "-i", video_path]
    if not full_duration and duration > 0:
        cmd.extend(["-t", str(duration)])
    cmd.extend([
        "-vf", f"{vf},fps={target_fps:.6f}",
        "-c:v", "libx264", "-preset", "ultrafast", "-crf", "18",
        "-an",  # no audio in temp video
        tmp_video
    ])

    print(f"  Pre-transcoding to {target_fps:.4f} fps, 240×160 (letterboxed)...")
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"  ⚠️  ffmpeg transcode failed: {result.stderr[-500:]}")
        return None
    return tmp_video


def extract_frames_from_video(video_path: str, duration: Optional[float], fps,
                               full_duration: bool = False, dither: bool = False):
    """
    Extract frames from a video file.

    - duration: seconds to encode, or None for full video.
    - fps: target FPS. If None, uses nearest GBA-native FPS to source FPS.
           If a float/int, snaps to nearest GBA-native FPS.
    - Pre-transcodes via ffmpeg to exact GBA-native FPS before frame extraction
      to ensure perfect frame timing and audio sync.
    - Applies letterboxing to preserve aspect ratio.
    - Saves frames to a memmap on disk to avoid RAM accumulation.

    Returns (frames_mmap, actual_fps, mmap_path_str)
    """
    import cv2
    import numpy as np
    from core_encoder import pack_yuv444_frame
    from dither_opt import apply_dither_optimized

    # --- Get source video info ---
    src_fps, src_w, src_h, src_dur = _get_video_info(video_path)
    if src_fps is None:
        # Fallback: open with OpenCV
        cap_probe = cv2.VideoCapture(video_path)
        src_fps = cap_probe.get(cv2.CAP_PROP_FPS) or 24.0
        src_w   = int(cap_probe.get(cv2.CAP_PROP_FRAME_WIDTH))
        src_h   = int(cap_probe.get(cv2.CAP_PROP_FRAME_HEIGHT))
        src_dur = cap_probe.get(cv2.CAP_PROP_FRAME_COUNT) / src_fps
        cap_probe.release()

    # --- Snap to nearest GBA-native FPS ---
    if fps is None:
        target_fps = nearest_gba_fps(src_fps)
    else:
        target_fps = nearest_gba_fps(float(fps))

    print(f"Source: {src_fps:.4f} fps, {src_w}×{src_h}")
    print(f"Target: {target_fps:.4f} fps (GBA-native), 240×160")

    # --- Setup temp dir ---
    script_dir = pathlib.Path(__file__).parent.parent
    tmp_dir = script_dir / "temp"
    if tmp_dir.exists():
        import shutil
        shutil.rmtree(str(tmp_dir), ignore_errors=True)
        print("🧹 Cleaned previous temp files")
    tmp_dir.mkdir(exist_ok=True)

    # --- Pre-transcode to exact GBA FPS + letterbox ---
    tmp_video = _transcode_to_temp(video_path, target_fps, duration,
                                   full_duration, tmp_dir, src_w, src_h)
    if tmp_video is None:
        # Fallback: use original video
        tmp_video = video_path
        print("  ⚠️  Using original video without pre-transcoding")

    # --- Open transcoded video ---
    cap = cv2.VideoCapture(tmp_video)
    if not cap.isOpened():
        raise SystemExit(f"❌ Cannot open transcoded video: {tmp_video}")

    actual_fps = cap.get(cv2.CAP_PROP_FPS) or target_fps
    total_frames = int(cap.get(cv2.CAP_PROP_FRAME_COUNT))

    if full_duration:
        grab_max = total_frames
        print(f"Encoding full video: {total_frames} frames, {total_frames/actual_fps:.2f}s")
    else:
        grab_max = min(total_frames, int(duration * actual_fps))
        print(f"Encoding {duration}s: {grab_max} frames")

    if dither:
        print("🎨 Dithering enabled (serpentine Floyd-Steinberg)")

    # --- Allocate memmap ---
    mmap_path = tmp_dir / "frames.mmap"
    BLOCKS_H, BLOCKS_W, BPB = 80, 120, 12
    expected = max(1, grab_max)
    mmap = np.memmap(str(mmap_path), dtype=np.uint8, mode='w+',
                     shape=(expected, BLOCKS_H, BLOCKS_W, BPB))

    frame_count = 0
    print("Extracting frames...")

    for idx in range(grab_max):
        ret, frm = cap.read()
        if not ret:
            break
        # Video is already 240×160 from ffmpeg, but ensure size
        if frm.shape[1] != 240 or frm.shape[0] != 160:
            frm = cv2.resize(frm, (240, 160), cv2.INTER_AREA)
        frm = cv2.GaussianBlur(frm, (3, 3), 0.41)
        if dither:
            frm = apply_dither_optimized(frm)
        frame_blocks = pack_yuv444_frame(frm)
        if frame_count < expected:
            mmap[frame_count] = frame_blocks
            frame_count += 1
        pct = min(frame_count / expected, 1.0)
        filled = int(30 * pct)
        bar = "█" * filled + "░" * (30 - filled)
        print(f"\r  [{bar}] {pct*100:5.1f}%  {frame_count}/{expected} frames",
              end="", flush=True)

    cap.release()
    print()

    if frame_count == 0:
        raise SystemExit("❌ No frames were sampled")

    mmap.flush()
    del mmap

    frames_mmap = np.memmap(str(mmap_path), dtype=np.uint8, mode='r',
                            shape=(frame_count, BLOCKS_H, BLOCKS_W, BPB))

    print(f"Total frames extracted: {frame_count}  ({frame_count/target_fps:.2f}s @ {target_fps:.4f} fps)")
    print(f"Frames saved to: {mmap_path}")
    return frames_mmap, target_fps, str(mmap_path)
