"""
Lädt Tier-Pakete von Quaternius (https://quaternius.com, Lizenz CC0 – frei und kostenlos) aus den
öffentlichen Google-Drive-Ordnern, die auf den Paketseiten verlinkt sind (Aufgabe P2-26, PC 2).
Nur die FBX-Fassung wird behalten (die braucht tools/editor-scripts/quaternius_import.py).

Ziel: Umgebungsvariable PORTALIS_QUATERNIUS, sonst <Repo>/downloads/quaternius (in .gitignore).
Braucht: python -m pip install --user gdown
Aufruf: python tools/assets/quaternius_laden.py
Bereits geladene Pakete werden übersprungen.
"""
import os
import sys

import gdown

PACKS = {
    # Paket (Seite quaternius.com/packs/<name>.html): Google-Drive-Ordner
    "ultimateanimatedanimals": "https://drive.google.com/drive/folders/1uJ3N5HfB7jKTseJUNQr3N4YaN0UuEtHk",
    "farmanimal": "https://drive.google.com/drive/folders/1is1ax2V0mIEDS7BbbzBV_x2Pabya1dVJ",
    "animatedfish": "https://drive.google.com/drive/folders/1SvlOveJJjmhSn-FgCRyojc1T5QHjjGkF",
    "ultimatemonsters": "https://drive.google.com/drive/folders/18m4KpzpEzhC9wl7jzr6dUc0N8Jozr79C",
}

repo = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
out = os.environ.get("PORTALIS_QUATERNIUS") or os.path.join(repo, "downloads", "quaternius")
os.makedirs(out, exist_ok=True)

only = sys.argv[1:]
for name, url in PACKS.items():
    if only and name not in only:
        continue
    target = os.path.join(out, name)
    if os.path.isdir(target) and any(os.scandir(target)):
        print(f"{name}: schon da")
        continue
    print(f"{name}: lade …")
    try:
        gdown.download_folder(url, output=target, quiet=True)
    except Exception as e:   # einzelne Dateien (OBJ/Blend) brauchen wir nicht – FBX zählt
        print(f"{name}: nicht alles geladen ({str(e).splitlines()[0]})")
    n = sum(len(f) for _, _, f in os.walk(target))
    print(f"{name}: {n} Dateien")
