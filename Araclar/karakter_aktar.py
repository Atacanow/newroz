"""
Kaynaklar/Modeller altındaki karakterleri Unreal'a aktarır: iskeletli model parçaları, iskelet,
malzemeler ve 14 animasyon /Game/Karakterler/<Ad> altına gelir.

Komut satırından:
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/karakter_aktar.py" -unattended -nosplash
"""
import os

import unreal

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
KARAKTERLER = [
    ("kawa.glb", "/Game/Karakterler/Kawa"),
    ("halk_erkek.glb", "/Game/Karakterler/HalkErkek"),
    ("halk_kadin.glb", "/Game/Karakterler/HalkKadin"),
    ("halk_ranger.glb", "/Game/Karakterler/HalkRanger"),
]

gorevler = []
for dosya, hedef in KARAKTERLER:
    # Eski aktarımı temizle (parça adları değişirse artık kalmasın)
    if unreal.EditorAssetLibrary.does_directory_exist(hedef):
        unreal.EditorAssetLibrary.delete_directory(hedef)
    gorev = unreal.AssetImportTask()
    gorev.filename = os.path.join(PROJE, "Kaynaklar", "Modeller", dosya)
    gorev.destination_path = hedef
    gorev.automated = True
    gorev.replace_existing = True
    gorev.save = True
    gorevler.append(gorev)
unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)

for _, hedef in KARAKTERLER:
    for yol in sorted(unreal.EditorAssetLibrary.list_assets(hedef, recursive=True)):
        varlik = unreal.load_asset(yol)
        if isinstance(varlik, (unreal.SkeletalMesh, unreal.AnimSequence)):
            unreal.log(f"Newroz: {type(varlik).__name__} {yol}")
    unreal.EditorAssetLibrary.save_directory(hedef)
unreal.log("Newroz: karakterler aktarıldı.")
