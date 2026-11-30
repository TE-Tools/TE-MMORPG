"""Misst Waffenmodelle und listet Knochen/Sockets der Spielfigur. Protokoll: game/Saved/Rundgang/waffen.log"""
import os
import unreal

lines = []
for name in ("SM_Sword", "SM_axe", "SM_Greatsword", "SM_Dagger"):
    m = unreal.load_asset(f"/Game/FreeMeleeWeaps/Static_Meshes/{name}")
    b = m.get_bounds()
    lines.append(f"{name}: origin={b.origin} extent={b.box_extent}")

for path in ("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin", "/Game/Characters/Echo/Meshes/SKM_Echo"):
    sk = unreal.load_asset(path)
    if not sk:
        lines.append(f"fehlt: {path}")
        continue
    skel = sk.get_editor_property("skeleton")
    lines.append(f"{path}: skeleton={skel.get_path_name()}")
    names = []
    for i in range(400):
        try:
            n = unreal.SkeletalMeshEditorSubsystem if False else None
        except Exception:
            pass
    try:
        refpose = skel.get_reference_pose()
        names = [str(n) for n in refpose.get_bone_names()]
    except Exception as e:
        names = [f"Fehler {e}"]
    hands = [n for n in names if "hand" in n.lower() or "weapon" in n.lower() or "prop" in n.lower() or n.startswith("Fehler")]
    lines.append(f"  Knochen mit hand/weapon/prop: {hands}")

gen = unreal.load_object(None, "/Game/Blueprints/SandboxCharacter_Mover.SandboxCharacter_Mover_C")
lines.append(f"Figur-Klasse: {gen}")

path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "waffen.log")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
