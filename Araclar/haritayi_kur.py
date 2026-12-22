"""
Sur İçi taslak haritasını (blockout) Veri/harita.json'dan kurar.

Editörde: Tools → Execute Python Script → bu dosya.
Komut satırından:
  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/haritayi_kur.py" -unattended -nosplash

Harita /Game/Haritalar/SurIci olarak kaydedilir. Var olan harita silinip baştan kurulur.
Web sürümünün ölçüleri kullanılır: sur 12 m yüksek, 3,2 m kalın; burçlar 15-19 m.
Koordinat: Unreal X = x * 100, Y = z * 100, Z = y * 100 (cm).
"""
import json
import math
import os

import unreal

HARITA = "/Game/Haritalar/SurIci"
MALZEME_KLASORU = "/Game/Malzemeler/Taslak"

PROJE = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
with open(os.path.join(PROJE, "Veri", "harita.json"), encoding="utf-8") as f:
    H = json.load(f)
with open(os.path.join(PROJE, "Veri", "hikaye.json"), encoding="utf-8") as f:
    HIKAYE = json.load(f)

SUR_Y, SUR_K = 12.0, 3.2          # sur yüksekliği ve kalınlığı (m)
KAPI_G = H["kapiGenisligi"]       # kapı boşluğu (m)

KUP = unreal.load_asset("/Engine/BasicShapes/Cube.Cube")
SILINDIR = unreal.load_asset("/Engine/BasicShapes/Cylinder.Cylinder")
DUZLEM = unreal.load_asset("/Engine/BasicShapes/Plane.Plane")

# Türkçe ve Kurmancî harfli etiket yazı tipi (Araclar/yazitipi_kur.py üretir). Yoksa motorun yazı tipi kalır; ş, ı, ê görünmez.
ETIKET_YAZITIPI = unreal.load_asset("/Game/Arayuz/Yazitipleri/Font_NotoSans_Etiket")

aktorler = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
seviye = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
varliklar = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary


def cm(x, z, y=0.0):
    return unreal.Vector(x * 100.0, z * 100.0, y * 100.0)


# --- Malzemeler: tek renk parametreli ana malzeme ve renk örnekleri ---------
def ana_malzeme():
    yol = f"{MALZEME_KLASORU}/M_TaslakRenk"
    if unreal.EditorAssetLibrary.does_asset_exist(yol):
        return unreal.load_asset(yol)
    m = varliklar.create_asset("M_TaslakRenk", MALZEME_KLASORU, unreal.Material, unreal.MaterialFactoryNew())
    renk = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, -400, 0)
    renk.set_editor_property("parameter_name", "Renk")
    renk.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1))
    puruz = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, -400, 200)
    puruz.set_editor_property("parameter_name", "Puruz")
    puruz.set_editor_property("default_value", 0.85)
    mel.connect_material_property(renk, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(puruz, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m)
    return m


def renk_ornegi(ad, r, g, b, puruz=0.85):
    yol = f"{MALZEME_KLASORU}/MI_{ad}"
    if unreal.EditorAssetLibrary.does_asset_exist(yol):
        return unreal.load_asset(yol)
    mi = varliklar.create_asset(f"MI_{ad}", MALZEME_KLASORU, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, ANA)
    mel.set_material_instance_vector_parameter_value(mi, "Renk", unreal.LinearColor(r, g, b, 1))
    mel.set_material_instance_scalar_parameter_value(mi, "Puruz", puruz)
    unreal.EditorAssetLibrary.save_loaded_asset(mi)
    return mi


ANA = ana_malzeme()
BAZALT = renk_ornegi("Bazalt", 0.045, 0.042, 0.04)
BURC = renk_ornegi("BazaltBurc", 0.06, 0.055, 0.05)
TOPRAK = renk_ornegi("Toprak", 0.32, 0.26, 0.18)
YOL = renk_ornegi("Yol", 0.18, 0.17, 0.16)
SU = renk_ornegi("Su", 0.03, 0.12, 0.16, 0.1)
CIMEN = renk_ornegi("Hevsel", 0.12, 0.22, 0.06)
ISARET = renk_ornegi("Isaret", 0.9, 0.35, 0.05, 0.5)


# --- Yardımcılar -------------------------------------------------------------
def kutu(ad, klasor, merkez, boyut_m, yaw=0.0, malzeme=BAZALT):
    a = aktorler.spawn_actor_from_object(KUP, merkez, unreal.Rotator(0, 0, yaw))
    a.set_actor_label(ad)
    a.set_folder_path(klasor)
    a.set_actor_scale3d(unreal.Vector(*boyut_m))  # küp 1 m, ölçek = metre
    a.static_mesh_component.set_material(0, malzeme)
    return a


def duvar(ad, klasor, ax, az, bx, bz, yukseklik=SUR_Y, kalinlik=SUR_K, malzeme=BAZALT, taban=0.0):
    dx, dz = bx - ax, bz - az
    boy = math.hypot(dx, dz)
    if boy < 0.5:
        return
    yaw = math.degrees(math.atan2(dz, dx))
    kutu(ad, klasor, cm((ax + bx) / 2, (az + bz) / 2, taban + yukseklik / 2), (boy, kalinlik, yukseklik), yaw, malzeme)


def burc(ad, x, z, yaricap, yukseklik):
    a = aktorler.spawn_actor_from_object(SILINDIR, cm(x, z, yukseklik / 2))
    a.set_actor_label(ad)
    a.set_folder_path("Sur/Burclar")
    a.set_actor_scale3d(unreal.Vector(yaricap * 2, yaricap * 2, yukseklik))
    a.static_mesh_component.set_material(0, BURC)


def etiket(ad, x, z, y, metin, klasor="Yerler"):
    t = aktorler.spawn_actor_from_class(unreal.TextRenderActor, cm(x, z, y), unreal.Rotator(0, 0, 0))
    t.set_actor_label(f"Etiket_{ad}")
    t.set_folder_path(klasor)
    yazi = t.text_render
    yazi.set_editor_property("text", metin)
    yazi.set_editor_property("world_size", 220.0)
    yazi.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    yazi.set_editor_property("text_render_color", unreal.Color(255, 210, 80, 255))
    if ETIKET_YAZITIPI:
        yazi.set_font(ETIKET_YAZITIPI)
    yazi.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return t


# --- Haritayı baştan kur ------------------------------------------------------
if unreal.EditorAssetLibrary.does_asset_exist(HARITA):
    unreal.EditorAssetLibrary.delete_asset(HARITA)
seviye.new_level(HARITA)

# Işık ve gökyüzü: güneş, atmosfer, gökyüzü ışığı, sis, bulutlar
gunes = aktorler.spawn_actor_from_class(unreal.DirectionalLight, cm(0, 0, 30), unreal.Rotator(0, -38, 135))
gunes.set_actor_label("Gunes")
gunes.set_folder_path("Isik")
gunes.light_component.set_editor_property("atmosphere_sun_light", True)
gunes.light_component.set_editor_property("intensity", 10.0)
for sinif, ad in ((unreal.SkyAtmosphere, "Gokyuzu"), (unreal.SkyLight, "GokIsigi"), (unreal.ExponentialHeightFog, "Sis"), (unreal.VolumetricCloud, "Bulutlar")):
    a = aktorler.spawn_actor_from_class(sinif, cm(0, 0, 0))
    a.set_actor_label(ad)
    a.set_folder_path("Isik")
gok = [a for a in aktorler.get_all_level_actors() if isinstance(a, unreal.SkyLight)][0]
gok.light_component.set_editor_property("real_time_capture", True)
gok.light_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

# Zemin: 3 km'lik düz toprak (arazi daha sonra Veri/arazi_1009.r16'dan Landscape olarak gelecek)
zemin = aktorler.spawn_actor_from_object(DUZLEM, cm(0, 0, 0))
zemin.set_actor_label("Zemin")
zemin.set_folder_path("Arazi")
zemin.set_actor_scale3d(unreal.Vector(3000, 3000, 1))
zemin.static_mesh_component.set_material(0, TOPRAK)

# Dış sur: her kenar bir duvar, her köşe bir burç; kapı kenarlarında ortada boşluk
sur = H["disSur"]
kapi_kenari = {k["edge"]: k for k in H["kapilar"]}
buyuk = set(H["buyukBurclar"])
for i, (ax, az) in enumerate(sur):
    bx, bz = sur[(i + 1) % len(sur)]
    if i in kapi_kenari:
        mx, mz = (ax + bx) / 2, (az + bz) / 2
        boy = math.hypot(bx - ax, bz - az)
        ux, uz = (bx - ax) / boy, (bz - az) / boy
        y = KAPI_G / 2
        duvar(f"Sur_{i:02d}a", "Sur/Duvarlar", ax, az, mx - ux * y, mz - uz * y)
        duvar(f"Sur_{i:02d}b", "Sur/Duvarlar", mx + ux * y, mz + uz * y, bx, bz)
        # kapının üstündeki kemer: boşluğun üstünü kapatan 4 m'lik lento
        duvar(f"Kapi_{kapi_kenari[i]['id']}", "Sur/Kapilar", mx - ux * y, mz - uz * y, mx + ux * y, mz + uz * y, 4.0, SUR_K + 0.6, BURC, SUR_Y - 3.0)
        etiket(kapi_kenari[i]["id"], mx, mz, SUR_Y + 6, kapi_kenari[i]["name"], "Sur/Kapilar")
    else:
        duvar(f"Sur_{i:02d}", "Sur/Duvarlar", ax, az, bx, bz)
    burc(f"Burc_{i:02d}", ax, az, 9.5 if i in buyuk else 6.0, 19.0 if i in buyuk else 15.0)

# İçkale suru (kapısı İçkale Kapısı / Artuklu Kemeri)
ic = H["ickaleSuru"]
kapi = H["ickaleKapisi"]
for i in range(len(ic) - 1):
    ax, az = ic[i]
    bx, bz = ic[i + 1]
    boy = math.hypot(bx - ax, bz - az)
    ux, uz = (bx - ax) / boy, (bz - az) / boy
    t = (kapi["x"] - ax) * ux + (kapi["z"] - az) * uz
    if 0 < t < boy and abs((kapi["x"] - ax) * uz - (kapi["z"] - az) * ux) < 3:
        y = KAPI_G / 2
        duvar(f"Ickale_{i}a", "Sur/Ickale", ax, az, ax + ux * (t - y), az + uz * (t - y), 10)
        duvar(f"Ickale_{i}b", "Sur/Ickale", ax + ux * (t + y), az + uz * (t + y), bx, bz, 10)
        etiket("ickaleKapi", kapi["x"], kapi["z"], 14, "İçkale Kapısı")
    else:
        duvar(f"Ickale_{i}", "Sur/Ickale", ax, az, bx, bz, 10)

# Amida Höyük: İçkale'deki tepe (basık silindir)
hy = H["hoyuk"]
hoyuk = aktorler.spawn_actor_from_object(SILINDIR, cm(hy["x"], hy["z"], hy["h"] / 2))
hoyuk.set_actor_label("AmidaHoyuk")
hoyuk.set_folder_path("Arazi")
hoyuk.set_actor_scale3d(unreal.Vector(hy["r"] * 2, hy["r"] * 2, hy["h"]))
hoyuk.static_mesh_component.set_material(0, TOPRAK)

# Caddeler
for i, r in enumerate(H["yollar"]):
    duvar(f"Cadde_{i}", "Yollar", r["from"]["x"], r["from"]["z"], r["to"]["x"], r["to"]["z"], 0.06, r["width"], YOL)

# Dicle: nehir yatağını 40 m genişliğinde su şeridiyle göster (her 8 noktada bir parça)
d = H["dicle"]
for i in range(0, len(d) - 8, 8):
    a, b = d[i], d[i + 8]
    duvar(f"Dicle_{i:03d}", "Dicle", a["x"], a["z"], b["x"], b["z"], 0.1, 40.0, SU, 0.02)
# Hevsel Bahçeleri: sur ile nehir arasındaki yeşil şerit
for i in range(0, len(d) - 8, 8):
    a, b = d[i], d[i + 8]
    if -400 < a["z"] < 400:
        duvar(f"Hevsel_{i:03d}", "Hevsel", a["x"] - 50, a["z"], b["x"] - 50, b["z"], 0.05, 60.0, CIMEN, 0.01)

# Önemli yerler: turuncu direk ve isim
for yer in HIKAYE["yerler"]:
    p = yer["pos"]
    direk = kutu(f"Yer_{yer['id']}", "Yerler", cm(p["x"], p["z"], p.get("y", 0) + 2), (0.6, 0.6, 4.0), 0, ISARET)
    direk.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    etiket(yer["id"], p["x"], p["z"], p.get("y", 0) + 6, yer["name"])

# Oyuncu başlangıcı: Dört Yol (Gazi Caddesi ile Melik Ahmet Caddesi'nin kesiştiği yer)
dy = H["yerler"]["dortYol"]
# Dört Yol'un 15 m güneyinde, kuzeye (Dağ Kapı'ya) bakarak başla
bas = aktorler.spawn_actor_from_class(unreal.PlayerStart, cm(dy["x"], dy["z"] + 15, 1.2), unreal.Rotator(0, 0, -90))
bas.set_actor_label("OyuncuBaslangici")

seviye.save_current_level()
unreal.log("Newroz: SurIci haritası kuruldu ve kaydedildi.")
