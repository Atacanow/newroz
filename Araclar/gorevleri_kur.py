"""
Görev tablosunu (/Game/Veri/DT_Gorevler) Veri/hikaye.json'dan kurar.

Her görev bir satır: başlık, açıklama, bitiş mesajı ve hedef yer (hikaye.json → yerler).
Satır adı yerin kimliği (ör. demirhane); kayıt dosyası biten görevleri bu adla tutar,
o yüzden bir görevin yerini değiştirince eski kayıtlarda o görev bitmemiş sayılır.

Editörde: Tools → Execute Python Script → bu dosya.
Komut satırından:
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/gorevleri_kur.py" -unattended -nosplash

Koordinat: Unreal X = x * 100, Y = z * 100, Z = y * 100 (cm), haritayi_kur.py ile aynı.
"""
import json
import os
import re

import unreal

TABLO = "/Game/Veri/DT_Gorevler"
SATIR = "/Script/Newroz.GorevSatiri"

# Varmak yetmeyen görevler: bu yerlerde görev, oradaki Newroz ateşi yanınca biter
# (ateşleri Araclar/ates_yerlestir.py koyar).
KOSULLAR = {"keciBurcu": "AtesiYak"}

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
with open(os.path.join(PROJE, "Veri", "hikaye.json"), encoding="utf-8") as f:
    HIKAYE = json.load(f)

yerler = {y["id"]: y for y in HIKAYE["yerler"]}
satirlar = []
for g in HIKAYE["gorevler"]:
    yer = yerler.get(g["landmarkId"])
    if yer is None:
        raise RuntimeError(f"Görevin yeri hikaye.json → yerler içinde yok: {g['landmarkId']}")
    p = yer["pos"]
    satirlar.append({
        "Name": g["landmarkId"],
        # "1/7 · " gibi sıra numarası oyunda ayrıca yazılıyor
        "Baslik": re.sub(r"^\s*\d+\s*/\s*\d+\s*·\s*", "", g["title"]),
        "Aciklama": g["desc"],
        "BitisMesaji": g["doneMsg"],
        "Yer": g["landmarkId"],
        "YerAdi": yer["name"],
        "Hedef": f"(X={p['x'] * 100:.1f},Y={p['z'] * 100:.1f},Z={p['y'] * 100:.1f})",
        "Yaricap": float(yer.get("r", 10)) * 100.0,
        "Kosul": KOSULLAR.get(g["landmarkId"], "Var"),
    })

satir_yapisi = unreal.load_object(None, SATIR)
if satir_yapisi is None:
    raise RuntimeError(f"{SATIR} bulunamadı; önce projeyi derle")

if unreal.EditorAssetLibrary.does_asset_exist(TABLO):
    tablo = unreal.load_asset(TABLO)
else:
    klasor, ad = TABLO.rsplit("/", 1)
    fabrika = unreal.DataTableFactory()
    fabrika.set_editor_property("struct", satir_yapisi)
    tablo = unreal.AssetToolsHelpers.get_asset_tools().create_asset(ad, klasor, unreal.DataTable, fabrika)

if not unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(tablo, json.dumps(satirlar, ensure_ascii=False)):
    raise RuntimeError("Görev tablosu doldurulamadı")
unreal.EditorAssetLibrary.save_loaded_asset(tablo, only_if_is_dirty=False)

for s in satirlar:
    unreal.log(f"Gorev: {s['Name']} [{s['Kosul']}] {s['Baslik']}")
unreal.log(f"Gorev tablosu kuruldu: {len(satirlar)} görev → {TABLO}")
