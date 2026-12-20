"""
Kaynaklar/Modeller/kawa.glb'yi Unreal'a aktarır: iskeletli model, iskelet, malzemeler ve 14 animasyon
/Game/Karakterler/Kawa altına gelir.

Komut satırından:
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/karakter_aktar.py" -unattended -nosplash
"""
import os

import unreal

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
HEDEF = "/Game/Karakterler/Kawa"

# Eski aktarımı temizle (parça adları değişirse artık kalmasın)
if unreal.EditorAssetLibrary.does_directory_exist(HEDEF):
    unreal.EditorAssetLibrary.delete_directory(HEDEF)

gorev = unreal.AssetImportTask()
gorev.filename = os.path.join(PROJE, "Kaynaklar", "Modeller", "kawa.glb")
gorev.destination_path = HEDEF
gorev.automated = True
gorev.replace_existing = True
gorev.save = True
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([gorev])

for yol in sorted(unreal.EditorAssetLibrary.list_assets(HEDEF, recursive=True)):
    varlik = unreal.load_asset(yol)
    unreal.log(f"Newroz: {type(varlik).__name__} {yol}")
unreal.EditorAssetLibrary.save_directory(HEDEF)
unreal.log("Newroz: Kawa aktarıldı.")
