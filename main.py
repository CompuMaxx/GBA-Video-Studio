#!/usr/bin/env python3
"""
GBA Video Encoder - Main entry point
Converts video files to GBA-compatible format and builds the ROM.
"""

import sys
import os
import subprocess
import argparse
import signal
import shutil
from pathlib import Path

_encoder_proc = None  # global reference for cleanup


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

def _signal_handler(sig, frame):
    """Handle Ctrl+C — terminate encoder subprocess and clean temp/."""
    global _encoder_proc
    print("\n\n⚠️  Interrupted by user (Ctrl+C)")
    if _encoder_proc and _encoder_proc.poll() is None:
        _encoder_proc.terminate()
        try:
            _encoder_proc.wait(timeout=5)
        except Exception:
            _encoder_proc.kill()
    # Clean temp dir
    tmp_dir = Path(__file__).parent / "temp"
    if tmp_dir.exists():
        shutil.rmtree(str(tmp_dir), ignore_errors=True)
        print(f"🧹 Temp files cleaned up")
    sys.exit(0)

signal.signal(signal.SIGINT, _signal_handler)

def ensure_requirements():
    """Check if required Python packages are installed."""
    try:
        import cv2
        import numpy
        import numba
        import scipy
        import sklearn
        from pydub import AudioSegment
        print("✓ All Python dependencies are installed.")
    except ImportError as e:
        print(f"❌ Missing dependency: {e}")
        print("Install with: pip install -r requirements.txt")
        sys.exit(1)

def check_devkitpro():
    """Verify devkitPro is installed and available."""
    # Check Windows install path first (most reliable)
    win_gcc = Path("C:/devkitPro/devkitARM/bin/arm-none-eabi-gcc.exe")
    if win_gcc.exists():
        print("✓ devkitPro toolchain found at C:/devkitPro")
        return True
    # Fallback: check PATH
    try:
        result = subprocess.run(["arm-none-eabi-gcc", "--version"],
                               capture_output=True, text=True)
        if result.returncode == 0:
            print("✓ devkitPro toolchain found.")
            return True
    except FileNotFoundError:
        pass
    print("❌ devkitPro not found. Please install devkitPro with libgba.")
    print("Visit: https://devkitpro.org/wiki/Getting_Started")
    return False


def build_gba():
    """Run make via devkitPro MSYS2 shell to build the GBA ROM."""
    print("Building GBA ROM...")
    project_dir = str(Path(__file__).parent).replace("\\", "/")
    msys2_shell = Path("C:/devkitPro/msys2/msys2_shell.cmd")

    if msys2_shell.exists():
        # Use devkitPro's own MSYS2 shell — has correct PATH and env vars
        make_cmd = (
            f"cd '{project_dir}' && "
            f"export DEVKITPRO=/opt/devkitpro && "
            f"export DEVKITARM=/opt/devkitpro/devkitARM && "
            f"make"
        )
        cmd = [str(msys2_shell), "-defterm", "-no-start", "-mingw32", "-c", make_cmd]
    else:
        # Fallback: run make directly with Windows env vars
        print("  (MSYS2 shell not found, trying make directly)")
        env = os.environ.copy()
        env["DEVKITPRO"] = "C:/devkitPro"
        env["DEVKITARM"] = "C:/devkitPro/devkitARM"
        env["PATH"] = "C:/devkitPro/devkitARM/bin;" + env.get("PATH", "")
        try:
            result = subprocess.run(
                ["make"], check=True, text=True, capture_output=True,
                env=env, cwd=str(Path(__file__).parent)
            )
            print(result.stdout)
            if result.stderr:
                print("Build warnings:", result.stderr)
            gba_files = list(Path(__file__).parent.glob("*.gba"))
            if gba_files:
                print(f"✓ GBA ROM created: {gba_files[0].name}")
                return True
            print("❌ No .gba file generated.")
            return False
        except Exception as e:
            print(f"❌ Build failed: {e}")
            return False

    try:
        result = subprocess.run(cmd, check=True, text=True, capture_output=True,
                               cwd=str(Path(__file__).parent))
        if result.stdout:
            print(result.stdout)
        if result.stderr:
            print(result.stderr)
        gba_files = list(Path(__file__).parent.glob("*.gba"))
        if gba_files:
            print(f"✓ GBA ROM created: {gba_files[0].name}")
            return True
        print("❌ No .gba file generated.")
        return False
    except subprocess.CalledProcessError as e:
        print(f"❌ Build failed:")
        if e.stdout: print(e.stdout)
        if e.stderr: print(e.stderr)
        return False


def encode_video(input_path, output_base="video/video_data", **kwargs):
    """
    Encode a video file using the encoder.
    Returns True on success, False on failure.
    """
    encoder_path = Path(__file__).parent / "encoder" / "video_encoder.py"
    if not encoder_path.exists():
        print(f"❌ Encoder not found at {encoder_path}")
        return False
    
    cmd = [sys.executable, str(encoder_path), str(input_path)]
    
    # Add optional arguments
    if kwargs.get("fps") is not None:
        cmd.extend(["--fps", str(kwargs["fps"])])
    if kwargs.get("duration") is not None:
        cmd.extend(["--duration", str(kwargs["duration"])])
    if kwargs.get("i_frame_interval"):
        cmd.extend(["--i-frame-interval", str(kwargs["i_frame_interval"])])
    if kwargs.get("audio_sample_rate") is not None:
        cmd.extend(["--audio-sample-rate", str(kwargs["audio_sample_rate"])])
    if kwargs.get("audio_format"):
        cmd.extend(["--audio-format", str(kwargs["audio_format"])])
    if kwargs.get("ulc_bitrate"):
        cmd.extend(["--ulc-bitrate", str(kwargs["ulc_bitrate"])])
    if kwargs.get("ulc_blocksize"):
        cmd.extend(["--ulc-blocksize", str(kwargs["ulc_blocksize"])])
    if kwargs.get("no_audio"):
        cmd.append("--no-audio")
    if kwargs.get("dither", True):
        cmd.append("--dither")
    if kwargs.get("max_workers"):
        cmd.extend(["--max-workers", str(kwargs["max_workers"])])
    
    cmd.append("--out")
    cmd.append(str(output_base))
    
    print(f"Running encoder: {' '.join(cmd)}")
    try:
        global _encoder_proc
        _encoder_proc = subprocess.Popen(cmd, text=True)
        _encoder_proc.wait()
        if _encoder_proc.returncode != 0:
            print(f"❌ Encoder failed with exit code {_encoder_proc.returncode}")
            return False
        _encoder_proc = None
        return True
    except KeyboardInterrupt:
        return False
    except subprocess.CalledProcessError as e:
        print(f"❌ Encoder failed with exit code {e.returncode}")
        return False
    except Exception as e:
        print(f"❌ Encoder error: {e}")
        return False

def build_gba():
    """Run make to build the GBA ROM."""
    print("Building GBA ROM with 'make'...")
    try:
        result = subprocess.run(["make"], check=True, text=True, capture_output=True)
        print(result.stdout)
        if result.stderr:
            print("Build warnings:", result.stderr)
        
        # Check if .gba file was created
        gba_files = list(Path(".").glob("*.gba"))
        if gba_files:
            print(f"✓ GBA ROM created: {gba_files[0].name}")
            return True
        else:
            print("❌ No .gba file generated.")
            return False
    except subprocess.CalledProcessError as e:
        print(f"❌ Build failed:")
        print(e.stdout)
        print(e.stderr)
        return False
    except FileNotFoundError:
        print("❌ 'make' command not found. Ensure devkitPro is installed.")
        return False

def main():
    parser = argparse.ArgumentParser(
        description="Convert video to GBA ROM",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="Default behavior: encode full video at source FPS with dithering and 11025 Hz audio."
    )
    parser.add_argument("input", help="Input video file (MP4, AVI, etc.)")
    parser.add_argument("--duration", type=parse_duration, default=None,
                       help="Seconds to encode, or 'full' to use the entire video. Default: full video")
    parser.add_argument("--fps", type=float, default=None,
                       help="Target FPS — snapped to nearest supported GBA-native value "
                            "(5.9727, 6.6364, 7.4659, 8.5325, 9.9546, 11.9455, 14.9319, 19.9092). "
                            "Default: 11.9455 fps (597275/5)")
    parser.add_argument("--i-frame-interval", type=int, default=60,
                       help="Frames between I-frames (default: 60)")
    parser.add_argument("--audio-sample-rate", type=str, default="11025",
                       help="Audio sample rate. Use numbers like 11025, 18157, 22050, 44100, "
                            "or shortcuts: 11k, 18k, 22k, 44k. Default: 11025 (11k)")
    parser.add_argument("--audio-format", choices=["pcm", "adpcm", "ulc"], default="pcm",
                       help="Audio format: 'pcm' (8-bit signed, default), 'adpcm' "
                            "(IMA ADPCM 4-bit, ~50%% smaller), or 'ulc' "
                            "(ULC MDCT codec, best quality/size ratio)")
    parser.add_argument("--ulc-bitrate", type=int, default=32,
                       help="ULC target bitrate in kbps (default: 32). Only used with --audio-format ulc")
    parser.add_argument("--ulc-blocksize", type=int, default=512,
                       help="ULC block size in samples, power of 2 (default: 512). Only used with --audio-format ulc")
    parser.add_argument("--no-audio", action="store_true",
                       help="Skip audio encoding")
    parser.add_argument("--no-dither", action="store_true",
                       help="Disable Floyd-Steinberg dithering (dithering is on by default)")
    parser.add_argument("--skip-build", action="store_true",
                       help="Only encode video, don't build ROM")
    parser.add_argument("--output", default="video/video_data",
                       help="Base name for output files (default: video/video_data)")
    parser.add_argument("--max-workers", type=int, default=None,
                       help="Max parallel worker processes (default: CPU count - 1). "
                            "Reduce if you run out of memory.")
    
    args = parser.parse_args()
    
    # Validate input file
    input_path = Path(args.input)
    if not input_path.exists():
        print(f"❌ Input file not found: {input_path}")
        sys.exit(1)
    
    print(f"GBA Video Encoder")
    print(f"Input: {input_path.name}")
    print(f"Output base: {args.output}")
    print("-" * 50)
    
    # Step 1: Check dependencies
    ensure_requirements()
    
    # Step 2: Encode video
    print("\n[1/3] Encoding video...")
    encode_args = {
        "duration": args.duration,
        "fps": args.fps,
        "i_frame_interval": args.i_frame_interval,
        "audio_sample_rate": args.audio_sample_rate,
        "audio_format": args.audio_format,
        "ulc_bitrate": args.ulc_bitrate,
        "ulc_blocksize": args.ulc_blocksize,
        "no_audio": args.no_audio,
        "dither": not args.no_dither,
        "max_workers": args.max_workers,
    }
    
    if not encode_video(input_path, args.output, **encode_args):
        sys.exit(1)
    
    # Step 3: Check if devkitPro is available for building
    if not args.skip_build:
        print("\n[2/3] Checking build environment...")
        if not check_devkitpro():
            print("⚠️  Skipping ROM build. Install devkitPro to compile.")
            sys.exit(0)
        
        # Step 4: Build GBA ROM
        print("\n[3/3] Building GBA ROM...")
        if not build_gba():
            sys.exit(1)
    
    print("\n✅ Done!")
    if not args.skip_build:
        print("The .gba file is ready to run on a GBA emulator or flash cartridge.")

if __name__ == "__main__":
    main()
