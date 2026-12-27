#!/usr/bin/env python3
"""Capture showcase screenshots, synchronized MP4 videos, and PS2 vs PC Enhanced side-by-side comparisons.

Examples:
    # List curated showcase scenes
    python3 tools/capture_showcase.py --list

    # Capture Title + Dream Zanarkand screenshots & 50fps MP4s with audio (no save card needed)
    python3 tools/capture_showcase.py --disc /path/to/ffx.iso --scenes title dream_zanarkand --compare

    # Capture a custom probe scene (requires --card with a saved game)
    python3 tools/capture_showcase.py --disc /path/to/ffx.iso --card /path/to/card --probe map:70 --name besaid --compare
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FFX = ROOT / "build" / "ffx"
NEW_GAME_PAD = ROOT / "tests" / "new_game.pad"

# Curated FFX showcase scenes.
# Scenes with pad=NEW_GAME_PAD require only the disc image; probe scenes use --card + --probe.
SCENES = {
    "title": {
        "title": "Title Screen & Opening Logos",
        "pad": NEW_GAME_PAD,
        "shot_vsyncs": [600, 1450],
        "video_from": 200,
        "vsyncs": 1600,
    },
    "dream_zanarkand": {
        "title": "Dream Zanarkand (Listen to My Story & City)",
        "pad": NEW_GAME_PAD,
        "shot_vsyncs": [7800, 10800, 14200],
        "video_from": 10200,
        "vsyncs": 14600,
    },
    "sinspawn_battle": {
        "title": "Sinspawn Ammes & Sinscales Battle",
        "pad": NEW_GAME_PAD,
        "shot_vsyncs": [45500, 56000, 62000],
        "video_from": 54500,
        "vsyncs": 63000,
    },
    "besaid": {
        "title": "Besaid Village",
        "probe": "event:17",
        "probe_at": 2050,
        "shot_vsyncs": [2450, 2750],
        "video_from": 2300,
        "vsyncs": 2900,
    },
    "kilika": {
        "title": "Kilika Woods",
        "probe": "event:18",
        "probe_at": 2050,
        "shot_vsyncs": [2450, 2750],
        "video_from": 2300,
        "vsyncs": 2900,
    },
    "blitzball": {
        "title": "Luca Blitzball Stadium",
        "probe": "event:62",
        "probe_at": 2050,
        "shot_vsyncs": [2450, 2750],
        "video_from": 2300,
        "vsyncs": 2900,
    },
    "battle_showcase": {
        "title": "High-Res Battle & Effects",
        "probe": "battle:38207488",
        "probe_at": 2050,
        "shot_vsyncs": [2450, 2750],
        "video_from": 2300,
        "vsyncs": 2900,
    },
}

PROBE_BOOT_PAD = "1400 4 START\n1610 4 CROSS EVERY=60 UNTIL=1800\n"


def run_cmd(cmd, label):
    print(f"[showcase] {label}: {' '.join(str(c) for c in cmd)}", flush=True)
    res = subprocess.run([str(c) for c in cmd])
    if res.returncode != 0:
        raise RuntimeError(f"{label} failed with exit code {res.returncode}")


def mux_audio(video_path: Path, wav_path: Path, out_path: Path, video_from_vsync: int, fps: int):
    """Trim WAV audio to match video_from_vsync (PAL 50Hz) and mux into MP4."""
    offset_sec = video_from_vsync / 50.0
    vf_args = ["-r", str(fps)] if fps != 50 else []
    cmd = [
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(video_path),
        "-ss", f"{offset_sec:.4f}", "-i", str(wav_path),
        "-map", "0:v:0", "-map", "1:a:0",
        "-c:v", "copy" if not vf_args else "libx264",
        *vf_args,
        "-c:a", "aac", "-b:a", "192k",
        "-shortest", "-movflags", "+faststart",
        str(out_path),
    ]
    run_cmd(cmd, f"mux audio -> {out_path.name}")


def make_side_by_side_png(ps2_png: Path, enh_png: Path, out_png: Path, scale: int, aspect: str):
    """Build a crisp side-by-side PNG comparing 1x 4:3 PS2 vs Enhanced PC."""
    # Scale both to 720p height preserving each image's display aspect ratio, then hstack.
    ps2_w = 960   # 720 * 4/3
    enh_w = 1280 if aspect == "16:9" else 1152 if aspect == "16:10" else 1706 if aspect == "21:9" else 960
    filt = (
        f"[0:v]scale={ps2_w}:720:flags=neighbor[left];"
        f"[1:v]scale={enh_w}:720:flags=lanczos[right];"
        f"[left][right]hstack=inputs=2"
    )
    cmd = [
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(ps2_png), "-i", str(enh_png),
        "-filter_complex", filt,
        str(out_png),
    ]
    run_cmd(cmd, f"compare PNG ({scale}x {aspect}) -> {out_png.name}")


def make_side_by_side_mp4(ps2_mp4: Path, enh_mp4: Path, out_mp4: Path, aspect: str):
    """Build a side-by-side comparison MP4 with audio from the enhanced clip."""
    ps2_w = 960
    enh_w = 1280 if aspect == "16:9" else 1152 if aspect == "16:10" else 1706 if aspect == "21:9" else 960
    filt = (
        f"[0:v]scale={ps2_w}:720:flags=neighbor[left];"
        f"[1:v]scale={enh_w}:720:flags=lanczos[right];"
        f"[left][right]hstack=inputs=2[v]"
    )
    cmd = [
        "ffmpeg", "-y", "-loglevel", "error",
        "-i", str(ps2_mp4), "-i", str(enh_mp4),
        "-filter_complex", filt,
        "-map", "[v]", "-map", "1:a?",
        "-c:v", "libx264", "-preset", "fast", "-crf", "18", "-pix_fmt", "yuv420p",
        "-c:a", "aac", "-b:a", "192k",
        "-shortest", "-movflags", "+faststart",
        str(out_mp4),
    ]
    run_cmd(cmd, f"compare MP4 -> {out_mp4.name}")


def capture_variant(args, scene_name: str, scene: dict, out_dir: Path, variant: str,
                    scale: int, aspect: str, enhanced: bool):
    """Run ffx to capture PNG screenshots and optional MP4+WAV for one variant."""
    shots = []
    with tempfile.TemporaryDirectory() as tmp:
        tmp_path = Path(tmp)
        cmd = [
            args.ffx,
            "--disc", args.disc,
            "--clock", "20260101120000",
            "--renderer", "gs",
            "--scale", str(scale),
            "--aspect", aspect,
            "--vsyncs", str(scene["vsyncs"]),
            "--hang", "60",
        ]
        if enhanced:
            cmd.extend([
                "--sharpen", args.sharpen,
                "--bloom", args.bloom,
                "--color", args.color,
                "--crt", args.crt,
                "--aniso", args.aniso,
            ])
            if args.camera_smooth:
                cmd.append("--camera-smooth")

        if "probe" in scene:
            if not args.card:
                raise RuntimeError(f"Scene '{scene_name}' uses --probe and requires --card")
            card_copy = tmp_path / "card"
            shutil.copytree(args.card, card_copy)
            pad_file = tmp_path / "probe.pad"
            pad_file.write_text(PROBE_BOOT_PAD)
            cmd.extend([
                "--card", card_copy,
                "--pad", pad_file,
                "--probe", scene["probe"],
                "--probe-at", str(scene.get("probe_at", 2050)),
            ])
        else:
            cmd.extend(["--pad", scene["pad"]])
            if args.card:
                card_copy = tmp_path / "card"
                shutil.copytree(args.card, card_copy)
                cmd.extend(["--card", card_copy])

        for v in scene["shot_vsyncs"]:
            png = out_dir / f"{scene_name}_{variant}_{v}.png"
            cmd.extend(["--screenshot", str(v), png])
            shots.append((v, png))

        raw_mp4 = tmp_path / f"{scene_name}_{variant}_raw.mp4"
        wav_path = tmp_path / f"{scene_name}_{variant}.wav"
        final_mp4 = out_dir / f"{scene_name}_{variant}.mp4"

        if not args.screenshots_only:
            first_render = min([scene["video_from"]] + list(scene["shot_vsyncs"]))
            cmd.extend([
                "--dump-video", raw_mp4,
                "--video-from", str(scene["video_from"]),
                "--video-every", str(args.video_every),
                "--render-from", str(max(0, first_render - 16)),
            ])
            if args.audio:
                cmd.extend(["--sound", args.sound, "--wav", wav_path])
                if enhanced and args.audio_hq:
                    cmd.append("--audio-hq")
            else:
                cmd.extend(["--sound", "null"])
        else:
            cmd.extend(["--sound", "null", "--sparse"])

        run_cmd(cmd, f"{scene_name} ({variant}: {scale}x {aspect})")

        if not args.screenshots_only and raw_mp4.exists():
            if args.audio and wav_path.exists() and wav_path.stat().st_size > 44:
                mux_audio(raw_mp4, wav_path, final_mp4, scene["video_from"], args.fps)
            else:
                shutil.copy2(raw_mp4, final_mp4)
            return shots, final_mp4
    return shots, None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--ffx", type=Path, default=DEFAULT_FFX, help="Path to ffx executable")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"), help="Path to FFX PAL ISO (or FFX_DISC)")
    parser.add_argument("--card", type=Path, help="Memory card folder for probe scenes")
    parser.add_argument("--out", type=Path, default=ROOT / "showcase", help="Output directory (default: showcase/)")
    parser.add_argument("--scenes", nargs="+", default=["title", "dream_zanarkand"],
                        help="Curated scene names to capture")
    parser.add_argument("--probe", help="Custom --probe spec (e.g. map:70, event:100, battle:10)")
    parser.add_argument("--name", default="custom_probe", help="Output prefix for --probe")
    parser.add_argument("--list", action="store_true", help="List available curated scenes and exit")
    parser.add_argument("--scale", type=int, default=4, choices=range(1, 6), help="Enhanced internal scale (default: 4)")
    parser.add_argument("--aspect", default="16:9", choices=["4:3", "16:10", "16:9", "21:9"])
    parser.add_argument("--sharpen", default="medium", choices=["off", "subtle", "medium", "strong"])
    parser.add_argument("--bloom", default="subtle", choices=["off", "subtle", "medium", "strong"])
    parser.add_argument("--color", default="subtle", choices=["authentic", "deband", "subtle", "vivid"])
    parser.add_argument("--crt", default="off", choices=["off", "scanlines", "trinitron"])
    parser.add_argument("--aniso", default="8x", choices=["off", "4x", "8x"])
    parser.add_argument("--camera-smooth", action="store_true")
    parser.add_argument("--compare", action="store_true", help="Also capture 1x 4:3 PS2 baseline and build side-by-side comparisons")
    parser.add_argument("--screenshots-only", action="store_true", help="Skip MP4 video capture")
    parser.add_argument("--no-audio", dest="audio", action="store_false", help="Disable WAV/AAC audio recording")
    parser.add_argument("--sound", default="native", choices=["native", "iop"], help="Audio backend (default: native)")
    parser.add_argument("--audio-hq", action="store_true", default=True, help="Enable 32-bit float HQ audio for enhanced captures")
    parser.add_argument("--fps", type=int, default=50, choices=[25, 50, 60], help="Output MP4 framerate (default: 50)")
    parser.add_argument("--video-every", type=int, default=1, help="Capture every N vertical blanks (default: 1)")
    args = parser.parse_args()

    if args.list:
        for k, v in SCENES.items():
            kind = f"probe={v['probe']} (needs --card)" if "probe" in v else "new_game.pad (disc only)"
            print(f"  {k:18s} {v['title']} [{kind}]")
        return 0

    if not args.disc or not Path(args.disc).exists():
        print("error: disc image required (--disc PATH or FFX_DISC env var)", file=sys.stderr)
        return 2
    if not args.ffx.exists():
        print(f"error: ffx executable not found at {args.ffx}", file=sys.stderr)
        return 2
    if not shutil.which("ffmpeg"):
        print("error: ffmpeg not found on PATH", file=sys.stderr)
        return 2

    args.out.mkdir(parents=True, exist_ok=True)
    targets = []
    if args.probe:
        targets.append((args.name, {
            "title": f"Probe {args.probe}",
            "probe": args.probe,
            "probe_at": 2050,
            "shot_vsyncs": [2450, 2750],
            "video_from": 2300,
            "vsyncs": 2900,
        }))
    else:
        for name in args.scenes:
            if name not in SCENES:
                print(f"error: unknown scene '{name}' (use --list)", file=sys.stderr)
                return 2
            targets.append((name, SCENES[name]))

    for name, scene in targets:
        print(f"\n=== Capturing {name}: {scene['title']} ===", flush=True)
        enh_shots, enh_mp4 = capture_variant(
            args, name, scene, args.out, "enhanced", args.scale, args.aspect, enhanced=True
        )
        if args.compare:
            ps2_shots, ps2_mp4 = capture_variant(
                args, name, scene, args.out, "ps2", 1, "4:3", enhanced=False
            )
            for (v, ps2_png), (_, enh_png) in zip(ps2_shots, enh_shots):
                if ps2_png.exists() and enh_png.exists():
                    make_side_by_side_png(ps2_png, enh_png, args.out / f"{name}_compare_{v}.png",
                                          args.scale, args.aspect)
            if ps2_mp4 and enh_mp4 and ps2_mp4.exists() and enh_mp4.exists():
                make_side_by_side_mp4(ps2_mp4, enh_mp4, args.out / f"{name}_compare.mp4", args.aspect)

    print(f"\nShowcase artifacts written to {args.out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
