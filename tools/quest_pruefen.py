"""Prüft, welche Quests der Startgebiete spielbar sind (P2-43, PC 2): Questgeber und Abgabe in der Welt,
Gegnerart mit Lager, Ort für „erreichen“, Quelle für „sammeln“ (Beute oder Sammelstelle).
Aufruf: python tools/quest_pruefen.py .   (im Hauptordner des Projekts)"""
import glob
import json
import os
import re
import sys
from collections import Counter, defaultdict

root = sys.argv[1]
cd = os.path.join(root, "content-data")
src = os.path.join(root, "game", "Source", "PortalisGame", "Private")


def load(sub):
    out = {}
    for f in glob.glob(os.path.join(cd, sub, "*.json")):
        with open(f, encoding="utf-8") as h:
            j = json.load(h)
        out[j["id"]] = j
    return out


quests, npcs, creatures = load("quests"), load("npcs"), load("creatures")
spawns = load("spawns")
zs = open(os.path.join(src, "PortalisZoneSpawns.cpp"), encoding="utf-8").read()
mon = open(os.path.join(src, "PortalisMonster.cpp"), encoding="utf-8").read()
qui = open(os.path.join(src, "PortalisQuestUi.cpp"), encoding="utf-8").read()

# Kartenblöcke in ZoneSpawns
maps = {"Falkenrast": ["falkenrast", "graufichtenwald"], "Glutkessel": ["asharra", "glutkessel"],
        "Frostkamm": ["velmhir", "frostkamm"], "Gruenschleier": ["lethwyn", "gruenschleier"], "KalteKammer": ["kalte-kammer"], "HoheMark": ["hohe-mark"],
        "Gezeitenbucht": ["maelis", "gezeitenbucht"]}
blocks = {}
parts = re.split(r'Map\.EndsWith\(TEXT\("(\w+)"\)\)', zs)
for i in range(1, len(parts), 2):
    blocks[parts[i]] = parts[i + 1]
spawned_npcs = set(re.findall(r'TEXT\("([a-z]+(?:-[a-z]+)+)"\)', zs)) & set(npcs)
spawned_npcs |= {"elwine-sternhold"}
types = set(re.findall(r'(?:ByRule|Friendly)\(TEXT\("([a-z-]+)"\)', mon))
camps = defaultdict(set)
for m, b in blocks.items():
    camps[m] |= set(re.findall(r'Camp\(TEXT\("([a-z-]+)"\)', b))
alias = {"soeldner": "graufichtenwolf"}

zone_of_map = {z: m for m, zl in maps.items() for z in zl}
# Orte je Karte: Karten-JSON + Zusatzorte in QuestUi
places = defaultdict(set)
def simple(s):  # wie Simplify() in PortalisQuestUi.cpp: „Die/Der/Das“ vorne zählt nicht
    for p in ("Die ", "Der ", "Das "):
        if s.startswith(p):
            s = s[len(p):]
    return s.lower()
for m, f in (("Falkenrast", "falkenrast"), ("Glutkessel", "glutkessel"), ("Frostkamm", "frostkamm"), ("Gruenschleier", "gruenschleier"),
             ("Gezeitenbucht", "gezeitenbucht")):
    kp = os.path.join(root, "game", "Content", "Slate", "Karte", f + ".json")
    if os.path.exists(kp):
        with open(kp, encoding="utf-8") as h:
            places[m] |= {simple(o["name"]) for o in json.load(h).get("orte", [])}
for m, n in re.findall(r'\{ TEXT\("(\w+)"\), TEXT\("([^"]+)"\)', qui):
    places[m].add(simple(n))
# Questbeute: Gegenstand → Arten, die ihn fallen lassen
drops = defaultdict(set)
for c in creatures.values():
    for e in c.get("loot", []):
        drops[e.get("item")].add(c["id"])
report = defaultdict(list)
stats = Counter()
otypes = Counter()
for q in sorted(quests.values(), key=lambda q: q["level"]):
    g = npcs.get(q.get("giver"), {})
    z = g.get("zone")
    m = zone_of_map.get(z)
    if not m:
        continue
    probs = []
    if q.get("giver") not in spawned_npcs:
        probs.append(f"Geber {q.get('giver')} fehlt")
    if q.get("turnIn") and q["turnIn"] not in spawned_npcs:
        probs.append(f"Abgabe {q['turnIn']} fehlt")
    for o in q.get("objectives", []):
        otypes[o["type"]] += 1
        if o["type"] == "toeten":
            c = alias.get(o["creature"], o["creature"])
            if c not in types:
                probs.append(f"Art {c} fehlt")
            elif not any(c in camps[mm] for mm in camps):
                probs.append(f"Art {c} ohne Lager")
        elif o["type"] == "sprechen" and o["npc"] not in spawned_npcs:
            probs.append(f"Figur {o['npc']} fehlt")
        elif o["type"] == "erreichen" and o.get("place") and simple(o["place"]) not in places[m]:
            probs.append(f"Ort '{o['place']}' fehlt")
        elif o["type"] == "sammeln":
            gather = open(os.path.join(src, "PortalisGather.cpp"), encoding="utf-8").read()
            src_ok = [c for c in drops.get(o["item"], ()) if any(alias.get(c, c) in camps[mm] or c in camps[mm] for mm in camps)]
            if f'TEXT("{o["item"]}")' in gather:
                src_ok.append("Sammelstelle")
            if not src_ok:
                probs.append(f"Sammelstelle {o['item']} fehlt (Beute von: {','.join(drops.get(o['item'], [])) or '-'})")
    stats[(m, bool([p for p in probs if not p.startswith('sammeln') and not p.endswith('?')]))] += 1
    report[m].append(f"  St.{q['level']:>2} {q['id']} [{q['kind']}] " + ("OK" if not probs else "; ".join(probs)))

for m in maps:
    ok = stats[(m, False)]
    bad = stats[(m, True)]
    print(f"== {m}: {ok} spielbar(?), {bad} mit fehlenden Figuren/Arten")
    for l in report[m]:
        print(l)
print("Zieltypen:", dict(otypes))
print("Arten im Code:", len(types), "Figuren gespawnt:", len(spawned_npcs))
