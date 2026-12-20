"""
Haritaya halk üreticileri (HalkUretici) koyar: Dört Yol, Bakırcılar Çarşısı ve Ulu Cami önü.
Konumlar Veri/hikaye.json'daki yerlerden gelir. Önceki üreticiler silinip yeniden konur.

Komut satırından:
  set NEWROZ_HARITA=/Game/Haritalar/SurIci
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/halk_yerlestir.py" -unattended -nosplash
"""
import json
import os

import unreal

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
HARITA = os.environ.get("NEWROZ_HARITA") or "/Game/Haritalar/SurIci"
YERLER = [("dortYol", 14, 2500.0), ("demirhane", 10, 1800.0), ("uluCami", 8, 1800.0)]

with open(os.path.join(PROJE, "Veri", "hikaye.json"), encoding="utf-8") as f:
    yerler = {y["id"]: y["pos"] for y in json.load(f)["yerler"]}
with open(os.path.join(PROJE, "Veri", "harita.json"), encoding="utf-8") as f:
    yerler.update(json.load(f)["yerler"])

aktorler = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
seviye = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
seviye.load_level(HARITA)

sinif = unreal.load_class(None, "/Script/Newroz.HalkUretici")
for a in aktorler.get_all_level_actors():
    if a.get_class() == sinif:
        aktorler.destroy_actor(a)

for ad, sayi, yaricap in YERLER:
    p = yerler.get(ad)
    if not p:
        unreal.log_warning(f"Newroz: {ad} bulunamadı")
        continue
    u = aktorler.spawn_actor_from_class(sinif, unreal.Vector(p["x"] * 100, p["z"] * 100, p.get("y", 0) * 100))
    u.set_actor_label(f"Halk_{ad}")
    u.set_folder_path("Halk")
    u.set_editor_property("sayi", sayi)
    u.set_editor_property("yaricap", yaricap)
    unreal.log(f"Newroz: {ad} için {sayi} kişilik halk üreticisi kondu")

seviye.save_current_level()
