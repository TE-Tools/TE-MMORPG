"""
Setzt die Einzelbilder aus game/Saved/Film/frame_*.png zu Videos zusammen (30 Bilder/s, H.264):
  Portalis_30s_16x9.mp4  – Querformat 1920 × 1080 (Homepage, YouTube)
  Portalis_30s_9x16.mp4  – Hochformat 1080 × 1920 (Handy, Reels/Shorts), mittiger Ausschnitt
Mit weicher Ein- und Ausblendung. Das Logo (P2-12) wird eingeblendet, sobald es existiert.
Braucht: python -m pip install imageio-ffmpeg   (bringt ein kostenloses ffmpeg mit)
Aufruf: python tools/film/film_bauen.py [Zielordner]
"""
import os
import subprocess
import sys

import imageio_ffmpeg

repo = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
frames = os.path.join(repo, "game", "Saved", "Film")
out_dir = sys.argv[1] if len(sys.argv) > 1 else frames
os.makedirs(out_dir, exist_ok=True)
ffmpeg = imageio_ffmpeg.get_ffmpeg_exe()

count = len([f for f in os.listdir(frames) if f.startswith("frame_") and f.endswith(".png")])
if count < 30:
    sys.exit(f"Zu wenige Bilder in {frames} ({count}) – zuerst tools/film/film_aufnehmen.ps1 laufen lassen.")
seconds = count / 30.0
fade = f"fade=t=in:st=0:d=0.8,fade=t=out:st={seconds - 1.0:.2f}:d=1.0"

logo = os.path.join(repo, "game", "Content", "Slate", "Logo", "portalis_logo.png")
inputs = ["-framerate", "30", "-i", os.path.join(frames, "frame_%05d.png")]


def build(name, video_filter):
    target = os.path.join(out_dir, name)
    args = [ffmpeg, "-y", *inputs]
    if os.path.exists(logo):
        # Logo in den letzten 4 Sekunden mittig einblenden
        args += ["-loop", "1", "-framerate", "30", "-i", logo, "-filter_complex",
                 f"[0:v]{video_filter}[v];[1:v]scale=iw*0.5:-1,format=rgba,fade=t=in:st={seconds - 4:.2f}:d=1:alpha=1[l];"
                 f"[v][l]overlay=(W-w)/2:(H-h)/2:enable='gte(t,{seconds - 4:.2f})',{fade}[out]",
                 "-map", "[out]", "-t", f"{seconds:.2f}"]
    else:
        args += ["-vf", f"{video_filter},{fade}"]
    args += ["-c:v", "libx264", "-preset", "slow", "-crf", "18", "-pix_fmt", "yuv420p", "-movflags", "+faststart", target]
    subprocess.run(args, check=True, capture_output=True)
    print(f"{name}: {os.path.getsize(target) / 1e6:.1f} MB")


build("Portalis_30s_16x9.mp4", "scale=1920:1080")
build("Portalis_30s_9x16.mp4", "crop=ih*9/16:ih,scale=1080:1920")
print("Fertig:", out_dir)
