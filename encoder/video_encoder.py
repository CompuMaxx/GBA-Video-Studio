#!/usr/bin/env python3

import argparse
import pathlib
import signal
import shutil
import sys

# Global temp dir reference for cleanup on interrupt
_tmp_dir = None


def parse_duration(value):
    if value is None:
        return None
    val = value.strip().lower()
    if val == "full":
        return None
    try:
        duration = float(value)
    except ValueError:
        raise argparse.ArgumentTypeError(
            "--duration must be a positive number or 'full'"
        )
    if duration < 0:
        raise argparse.ArgumentTypeError("--duration must be non-negative")
    return duration

def _cleanup_temp():
    """Remove temp/ directory if it exists."""
    global _tmp_dir
    if _tmp_dir and pathlib.Path(_tmp_dir).exists():
        try:
            shutil.rmtree(_tmp_dir, ignore_errors=True)
            print(f"\n🧹 Temp files cleaned up: {_tmp_dir}")
        except Exception:
            pass

def _signal_handler(sig, frame):
    """Handle Ctrl+C — clean up temp files then exit."""
    print("\n\n⚠️  Interrupted by user (Ctrl+C)")
    _cleanup_temp()
    sys.exit(0)

from video_encoder_core import VideoEncoderCore
from video_encoder_utils import extract_frames_from_video
from core_encoder import DEFAULT_UNIFIED_CODEBOOK_SIZE, DEFAULT_ENABLED_SEGMENTS_BITMAP, DEFAULT_ENABLED_MEDIUM_SEGMENTS_BITMAP
from motion_compensation import DEFAULT_UPDATE_THRESHOLD

def parse_sample_rate(value):
    """
    Parse sample rate from string like '11k', '22k', '18k', '44k', or raw number.
    Returns integer sample rate.
    """
    if isinstance(value, int):
        return value
    
    value = str(value).lower().strip()
    
    # Handle shortcuts like 11k, 22k, 18k, 44k
    import re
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
        raise argparse.ArgumentTypeError(f"Invalid sample rate: {value}. Use numbers like 11025, 18157, or shortcuts like 11k, 18k, 22k, 44k")

def main():
    global _tmp_dir

    # Register Ctrl+C handler
    signal.signal(signal.SIGINT, _signal_handler)

    pa = argparse.ArgumentParser(description="Encode to GBA YUV9 with unified codebook")
    pa.add_argument("input")
    pa.add_argument("--duration", type=parse_duration, default=None,
                   help="Seconds to encode, or 'full' to use the entire video. Default: full video")
    pa.add_argument("--fps", type=float, default=None,
                   help="Target FPS — snapped to nearest GBA-native value. Default: 11.9455")
    pa.add_argument("--out", default="video/video_data")
    pa.add_argument("--i-frame-interval", type=int, default=60)
    pa.add_argument("--diff-threshold", type=float, default=2.5)
    pa.add_argument("--force-i-threshold", type=float, default=0.7)
    pa.add_argument("--variance-threshold", type=float, default=10,
                   help="Variance threshold for flat vs texture block (default 10.0)")
    pa.add_argument("--color-fallback-threshold", type=float, default=10,
                   help="Color block fallback distance threshold (default 10.0)")
    pa.add_argument("--codebook-size", type=int, default=DEFAULT_UNIFIED_CODEBOOK_SIZE,
                   help=f"Unified codebook size (default {DEFAULT_UNIFIED_CODEBOOK_SIZE})")
    pa.add_argument("--kmeans-max-iter", type=int, default=200)
    pa.add_argument("--threads", type=int, default=None)
    pa.add_argument("--i-frame-weight", type=int, default=3,
                   help="I-frame block weight multiplier in clustering (default 3)")
    pa.add_argument("--max-workers", type=int, default=None,
                   help="Max worker processes for GOP processing (default: CPU count - 1)")
    pa.add_argument("--dither", action="store_true",
                   help="Enable Floyd-Steinberg dithering for better quality")
    pa.add_argument("--enabled-segments-bitmap", type=int, default=DEFAULT_ENABLED_SEGMENTS_BITMAP,
                   help=f"Bitmap of enabled small codebook segments (default 0x{DEFAULT_ENABLED_SEGMENTS_BITMAP:04X})")
    pa.add_argument("--enabled-medium-segments-bitmap", type=int, default=DEFAULT_ENABLED_MEDIUM_SEGMENTS_BITMAP,
                   help=f"Bitmap of enabled medium codebook segments (default 0x{DEFAULT_ENABLED_MEDIUM_SEGMENTS_BITMAP:02X})")
    pa.add_argument("--motion-compensation", action="store_true", default=True,
                   help="Enable motion compensation (default: enabled)")
    pa.add_argument("--no-motion-compensation", action="store_true",
                   help="Disable motion compensation")
    pa.add_argument("--motion-update-threshold", type=int, default=DEFAULT_UPDATE_THRESHOLD,
                   help="Motion compensation update threshold: max 2x2 blocks to update in 8x8 block (default 8)")
    pa.add_argument("--audio-sample-rate", type=parse_sample_rate, default=11025,
                   help="Audio sample rate. Use numbers like 11025, 18157, 22050, 44100, "
                        "or shortcuts: 11k, 18k, 22k, 44k. Default: 11025 (11k)")
    pa.add_argument("--audio-format", choices=["pcm", "adpcm", "ulc"], default="pcm",
                   help="Audio format: 'pcm' (8-bit signed, default), 'adpcm' "
                        "(IMA ADPCM 4-bit, ~50%% smaller), or 'ulc' "
                        "(ULC MDCT codec, best quality/size ratio)")
    pa.add_argument("--ulc-bitrate", type=int, default=32,
                   help="ULC target bitrate in kbps (default: 32). Only used with --audio-format ulc")
    pa.add_argument("--ulc-blocksize", type=int, default=512,
                   help="ULC block size in samples, power of 2 (default: 512). Only used with --audio-format ulc")
    pa.add_argument("--no-audio", action="store_true",
                   help="Disable audio extraction")
    pa.add_argument("--audio-only", action="store_true",
                   help="Export audio files only, skip video processing")
    pa.add_argument("--volume", type=float, default=100.0,
                   help="Audio volume percent (100=original, 200=double, 50=half)")
    args = pa.parse_args()

    # audio_only branch
    if args.audio_only:
        from audio_encoder import AudioEncoder
        audio_encoder = AudioEncoder(sample_rate=args.audio_sample_rate,
                                     audio_format=args.audio_format,
                                     ulc_bitrate=args.ulc_bitrate,
                                     ulc_blocksize=args.ulc_blocksize)
        full_duration = args.duration is None
        frames, actual_output_fps, mmap_path = extract_frames_from_video(
            args.input, args.duration, args.fps, full_duration, args.dither
        )
        frame_count = len(frames)
        audio_duration = frame_count / actual_output_fps
        audio_data, i_frame_audio_offsets, frame_audio_offsets = audio_encoder.extract_audio_from_video(
            args.input, audio_duration, frame_count=frame_count, volume_percent=args.volume,
            temp_dir=str(pathlib.Path(mmap_path).parent) if 'mmap_path' in dir() else None)
        output_base = pathlib.Path(args.out)
        output_base.parent.mkdir(parents=True, exist_ok=True)
        include_dir = pathlib.Path(__file__).parent.parent / "include" / "video"
        include_dir.mkdir(parents=True, exist_ok=True)
        audio_header_path = include_dir / "audio_data.h"
        audio_encoder.write_audio_header(audio_header_path, audio_data, audio_duration, i_frame_audio_offsets, frame_audio_offsets)
        audio_encoder.write_audio_bin_files(output_base.parent, audio_data, i_frame_audio_offsets, frame_audio_offsets)
        print(f"✓ Audio files generated: {audio_header_path} / audio_data.bin")
        return

    # Extract frames (saved to disk memmap, not held in RAM)
    full_duration = args.duration is None
    frames, actual_output_fps, mmap_path = extract_frames_from_video(
        args.input, args.duration, args.fps, full_duration, args.dither
    )
    _tmp_dir = str(pathlib.Path(mmap_path).parent)  # register for cleanup on Ctrl+C

    if args.fps is not None and args.fps > actual_output_fps:
        print(f"⚠️  Requested FPS ({args.fps:.4f}) > source FPS ({actual_output_fps:.4f}). Using source FPS.")
    used_fps = actual_output_fps

    # Audio
    audio_data = None
    audio_duration = len(frames) / used_fps
    if not args.no_audio:
        from audio_encoder import AudioEncoder
        audio_encoder = AudioEncoder(sample_rate=args.audio_sample_rate,
                                     audio_format=args.audio_format,
                                     ulc_bitrate=args.ulc_bitrate,
                                     ulc_blocksize=args.ulc_blocksize)
        audio_data, i_frame_audio_offsets, frame_audio_offsets = audio_encoder.extract_audio_from_video(
            args.input, audio_duration, frame_count=len(frames), volume_percent=args.volume,
            temp_dir=_tmp_dir)
        if audio_data is None:
            print("⚠️  Audio extraction failed, continuing with video only...")

    # Motion compensation flag
    motion_compensation_enabled = args.motion_compensation and not args.no_motion_compensation

    try:
        # Encode
        encoder = VideoEncoderCore()
        result = encoder.encode_video(
            frames=frames,
            output_path=args.out,
            i_frame_interval=args.i_frame_interval,
            diff_threshold=args.diff_threshold,
            force_i_threshold=args.force_i_threshold,
            variance_threshold=args.variance_threshold,
            color_fallback_threshold=args.color_fallback_threshold,
            codebook_size=args.codebook_size,
            kmeans_max_iter=args.kmeans_max_iter,
            i_frame_weight=args.i_frame_weight,
            max_workers=args.max_workers,
            enabled_segments_bitmap=args.enabled_segments_bitmap,
            enabled_medium_segments_bitmap=args.enabled_medium_segments_bitmap,
            fps=used_fps,
            motion_compensation_enabled=motion_compensation_enabled,
            motion_update_threshold=args.motion_update_threshold
        )

        if len(result) == 3:
            all_data, frame_offsets, i_frame_timestamps = result
        else:
            all_data, frame_offsets = result
            i_frame_timestamps = None

        # Write audio files
        if audio_data is not None:
            output_base = pathlib.Path(args.out)
            output_base.parent.mkdir(parents=True, exist_ok=True)
            include_dir = pathlib.Path(__file__).parent.parent / "include" / "video"
            include_dir.mkdir(parents=True, exist_ok=True)
            audio_header_path = include_dir / "audio_data.h"
            audio_encoder.write_audio_header(audio_header_path, audio_data, audio_duration, i_frame_audio_offsets, frame_audio_offsets)
            audio_encoder.write_audio_bin_files(output_base.parent, audio_data, i_frame_audio_offsets, frame_audio_offsets)
            print(f"✓ Audio files generated: {audio_header_path} / audio_data.bin")

    except KeyboardInterrupt:
        print("\n\n⚠️  Interrupted by user (Ctrl+C)")
    finally:
        # Always clean up temp files
        del frames
        _cleanup_temp()

if __name__ == "__main__":
    main()
