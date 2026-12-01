"""
Schwerthiebe für die Spielfigur (Thomas, 01.12.: „es wird mit Fäusten zugehauen“):
rechnet die Einhand-Hiebe aus dem Fab-Paket „Mega Spear Animation Pack“ (Ordner SpearAnimationsV2, UE4-Skelett)
auf das UEFN-Skelett unserer Figuren um und legt je Hieb eine Montage an.
Ergebnis: /Game/Portalis/Animationen/Schwert/AM_Hieb_* (nicht im Repo – abgeleitet aus Fab-Inhalt, siehe docs/credits.md).
Voraussetzung: game/Content/SpearAnimationsV2 (tools/assets/fab-sync.ps1).
Protokoll: game/Saved/Rundgang/schwert_animationen.log
"""
import os
import unreal

DST = "/Game/Portalis/Animationen/Schwert"
SRC = "/Game/SpearAnimationsV2/Animations/Character/1Hand/"
HIEBE = {   # Name im Spiel: Quelle
    "Hieb_Seite": "Pose02/A_1H_02_Swing_Mid_Left",
    "Hieb_Hoch": "Pose02/A_1H_02_Swing_High_Left",
    "Hieb_Senkrecht": "Pose02/A_1H_02_Swing_VerticalDown",
    "Hieb_Aufwaerts": "Pose02/A_1H_02_Swing_VerticalUp",
    "Hieb_Tief": "Pose03/A_1H_03_Swing_Low",
    "Hieb_Schlag": "Pose03/A_1H_03_Swing_Down",
    "Hieb_Mitte": "Pose04/A_1H_04_Swing_Mid",
}
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "schwert_animationen.log")


def log(m):
    unreal.log("[Schwert] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
try:
    src_mesh = unreal.load_asset("/Game/SpearAnimationsV2/Mannequin/Character/Mesh/SK_Mannequin")
    dst_mesh = unreal.load_asset("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin")
    ik_src = unreal.load_asset("/Game/Characters/UE4_Mannequin/Rigs/IK_UE4_Mannequin_Retarget")
    ik_dst = unreal.load_asset("/Game/Characters/UEFN_Mannequin/Rigs/IK_UEFN_Mannequin")
    log(f"Quelle {src_mesh}, Ziel {dst_mesh}, IK {ik_src} → {ik_dst}")

    rtg_path = f"{DST}/RTG_UE4_zu_UEFN"
    rtg = unreal.load_asset(rtg_path) if eal.does_asset_exist(rtg_path) else \
        tools.create_asset("RTG_UE4_zu_UEFN", DST, unreal.IKRetargeter, unreal.IKRetargetFactory())
    c = unreal.IKRetargeterController.get_controller(rtg)
    c.set_ik_rig(unreal.RetargetSourceOrTarget.SOURCE, ik_src)
    c.set_ik_rig(unreal.RetargetSourceOrTarget.TARGET, ik_dst)
    c.set_preview_mesh(unreal.RetargetSourceOrTarget.SOURCE, src_mesh)
    c.set_preview_mesh(unreal.RetargetSourceOrTarget.TARGET, dst_mesh)
    for name in ("add_default_ops", "assign_ik_rig_to_all_ops"):
        if hasattr(c, name):
            try:
                getattr(c, name)() if name == "add_default_ops" else getattr(c, name)(unreal.RetargetSourceOrTarget.TARGET, ik_dst)
                log(f"{name} ok")
            except Exception as e:
                log(f"{name}: {e}")
    try:
        c.auto_map_chains(unreal.AutoMapChainType.FUZZY, True)
    except TypeError:
        c.auto_map_chains(unreal.AutoMapChainType.FUZZY, True, None)
    eal.save_loaded_asset(rtg)
    log("Retargeter angelegt")

    reg = unreal.AssetRegistryHelpers.get_asset_registry()
    datas = []
    for name, rel in HIEBE.items():
        d = reg.get_asset_by_object_path(SRC + rel + "." + rel.split("/")[-1])
        if d and d.is_valid():
            datas.append(d)
        else:
            log(f"fehlt: {rel}")
    op = unreal.IKRetargetBatchOperation
    log("Batch-Funktion: " + (op.duplicate_and_retarget.__doc__ or "").split("\n")[0])
    out = op.duplicate_and_retarget(datas, src_mesh, dst_mesh, rtg, search="", replace="", prefix="", suffix="_UEFN",
                                    target_path=DST, use_source_path=False, include_referenced_assets=False, overwrite_existing_files=True)
    log(f"{len(out)} Animationen umgerechnet")
    # Umgerechnete Animationen umbenennen (A_Hieb_…) und je eine Montage bauen
    for name, rel in HIEBE.items():
        base = rel.split("/")[-1] + "_UEFN"
        src_path = f"{DST}/{base}"
        if not eal.does_asset_exist(src_path):
            log(f"nicht umgerechnet: {base}")
            continue
        anim_path = f"{DST}/A_{name}"
        if eal.does_asset_exist(anim_path):
            eal.delete_asset(anim_path)
        eal.rename_asset(src_path, anim_path)
        anim = unreal.load_asset(anim_path)
        f = unreal.AnimMontageFactory()
        f.set_editor_property("source_animation", anim)
        m_path = f"{DST}/AM_{name}"
        if eal.does_asset_exist(m_path):
            eal.delete_asset(m_path)
        m = tools.create_asset(f"AM_{name}", DST, unreal.AnimMontage, f)
        eal.save_loaded_asset(m)
        log(f"{name}: {anim.get_play_length():.2f} s, Montage {m_path}")
    log("FERTIG")
except Exception as e:
    import traceback
    log("FEHLER: " + str(e))
    log(traceback.format_exc())

os.makedirs(os.path.dirname(log_path), exist_ok=True)
with open(log_path, "w", encoding="utf-8") as fh:
    fh.write("\n".join(lines) + "\n")
