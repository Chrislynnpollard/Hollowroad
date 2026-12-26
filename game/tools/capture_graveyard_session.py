"""Capture a staged graveyard visit using the real firmware loop and SD art."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def encode(output):
    # Match the existing simulator GUI: its Qt text layer is separate from pixels.
    os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")
    from PySide6.QtGui import QColor, QFont, QGuiApplication, QImage, QPainter
    app = QGuiApplication.instance() or QGuiApplication([])
    video = output / "graveyard-session.mp4"
    command = [
        "ffmpeg", "-hide_banner", "-loglevel", "error", "-n",
        "-f", "rawvideo", "-pixel_format", "rgb24", "-video_size", "240x135",
        "-framerate", "1000/99", "-i", "pipe:0",
        "-vf", "scale=960:540:flags=neighbor", "-c:v", "libx264", "-crf", "18",
        "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(video),
    ]
    with subprocess.Popen(command, stdin=subprocess.PIPE) as process:
        with (output / "frames.rgb").open("rb") as raw, (output / "text-frames.jsonl").open() as texts:
            for line in texts:
                pixels = raw.read(240 * 135 * 3)
                if len(pixels) != 240 * 135 * 3:
                    raise ValueError("Incomplete captured framebuffer")
                image = QImage(pixels, 240, 135, 720, QImage.Format.Format_RGB888).copy()
                painter = QPainter(image)
                painter.setRenderHint(QPainter.RenderHint.TextAntialiasing, False)
                painter.setFont(QFont("DejaVu Sans Mono", 7))
                for item in json.loads(line):
                    color = item["color"]
                    painter.setPen(QColor((color >> 11) * 255 // 31,
                                          ((color >> 5) & 63) * 255 // 63,
                                          (color & 31) * 255 // 31))
                    for number, text in enumerate(item["text"].split("\n")):
                        painter.drawText(item["x"], item["y"] + 8 + number * 9, text)
                painter.end()
                process.stdin.write(bytes(image.constBits()))
            if raw.read(1):
                raise ValueError("Captured text/frame counts differ")
        process.stdin.close()
        if process.wait():
            raise RuntimeError("ffmpeg failed")
    duration=json.loads((output / "summary.json").read_text())["frames"] * .099
    for name, seconds in (("warning", 2), ("keeper-retreat", 18),
                          ("alone", 22), ("graves-stir", 58),
                          ("encounter", 62), ("dawn", 196)):
        if seconds >= duration:
            continue
        subprocess.run([
            "ffmpeg", "-hide_banner", "-loglevel", "error", "-n",
            "-ss", str(seconds), "-i", str(video), "-frames:v", "1",
            "-update", "1", str(output / f"{name}.png"),
        ], check=True)
    # Keep the compressed capture, event trace and isolated saves, not 200 MB of RGB.
    (output / "frames.rgb").unlink()
    print(video)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="New directory; existing saves are never overwritten")
    parser.add_argument("--seed", type=int, default=49)
    parser.add_argument("--auto-after-ms", type=int, default=36000)
    args = parser.parse_args()
    if args.output.exists():
        parser.error("output must be a new directory")
    if not 31000 <= args.auto_after_ms <= 180000:
        parser.error("auto-after-ms must be between 31000 and 180000")
    with tempfile.TemporaryDirectory(prefix="hr-graveyard-capture-") as temporary:
        binary = Path(temporary) / "session"
        subprocess.run(["g++", "-std=c++17", "-O1",
                        str(ROOT / "tools/run_graveyard_session.cpp"), "-o", str(binary)], check=True)
        subprocess.run([str(binary), str(args.output.resolve()), str(ROOT / "sdcard"),
                        str(args.seed), str(args.auto_after_ms)], check=True)
    encode(args.output)
