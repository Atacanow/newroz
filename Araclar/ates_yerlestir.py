"""
Haritaya Newroz ateşlerini koyar: Dört Yol'a orta boy, Keçi Burcu'nun tepesine büyük.
Sadece daha önce konmuş ateşleri silip yeniden koyar, haritadaki başka hiçbir şeye dokunmaz.

  set NEWROZ_HARITA=/Game/Haritalar/SurIci
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/ates_yerlestir.py" -unattended -nosplash
"""
import json
import os

import unreal

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
HARITA = os.environ.get("NEWROZ_HARITA") or "/Game/Haritalar/SurIci"
YERLER = [("dortYol", 1.6), ("keciBurcu", 2.6)]

with open(os.path.join(PROJE, "Veri", "harita.json"), encoding="utf-8") as f:
    yerler = json.load(f)["yerler"]

aktorler = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
seviye = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not seviye.load_level(HARITA):
    raise RuntimeError(f"{HARITA} acilamadi")

sinif = unreal.load_class(None, "/Script/Newroz.NewrozAtesi")
for a in aktorler.get_all_level_actors():
    if a.get_class() == sinif:
        aktorler.destroy_actor(a)


# Yükseklik 0 veriliyor; ateş oyun başlarken altındaki zemine kendisi oturuyor (bZemineOtur)
for ad, boyut in YERLER:
    p = yerler[ad]
    x, y = p["x"] * 100, p["z"] * 100
    a = aktorler.spawn_actor_from_class(sinif, unreal.Vector(x, y, 0))
    a.set_actor_label(f"NewrozAtesi_{ad}")
    a.set_folder_path("Ates")
    a.set_editor_property("boyut", boyut)
    unreal.log(f"NewrozAtes: {ad} boyut={boyut}")

if not seviye.save_current_level():
    unreal.log_error("NewrozAtes: harita kaydedilemedi (kilitli olabilir, git lfs locks ile bak)")
