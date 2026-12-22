"""
Newroz ateşinin malzemelerini /Game/Efektler/Ates altına kurar (alev, duman, kıvılcım, odun).
Alevin şekli gürültüyle hesaplanıyor, doku dosyası kullanmıyor.

  UnrealEditor-Cmd.exe Newroz.uproject -ExecutePythonScript="Araclar/ates_malzeme.py" -unattended -nosplash
"""
import unreal

KLASOR = "/Game/Efektler/Ates"
mel = unreal.MaterialEditingLibrary
kutup = unreal.EditorAssetLibrary
araclar = unreal.AssetToolsHelpers.get_asset_tools()
MP = unreal.MaterialProperty

GURULTU = """
struct FG {
  float h(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
  float n(float2 p) {
    float2 i = floor(p), f = frac(p), u = f * f * (3.0 - 2.0 * f);
    return lerp(lerp(h(i), h(i + float2(1, 0)), u.x), lerp(h(i + float2(0, 1)), h(i + float2(1, 1)), u.x), u.y);
  }
  float fbm(float2 p) { return 0.5 * n(p) + 0.25 * n(p * 2.03) + 0.125 * n(p * 4.12) + 0.06; }
} g;
"""

ALEV = GURULTU + """
float x = UV.x - 0.5, y = 1.0 - UV.y;
float t = fmod(Zaman, 200.0);
float n1 = g.fbm(float2(x * 3.5 + Tohum, y * 2.6 - t * 2.4));
float n2 = g.fbm(float2(x * 7.0 - Tohum, y * 5.0 - t * 4.0));
float w = lerp(0.33, 0.015, pow(max(y, 0.001), 0.7));
float d = abs(x + (n1 - 0.5) * 0.7 * y);
float sekil = 1.0 - smoothstep(w * 0.1, w, d);
float sonme = (1.0 - smoothstep(0.25, 1.0, y + (n2 - 0.5) * 0.9)) * smoothstep(0.0, 0.06, y);
float b = saturate(sekil * sonme);
float3 c = lerp(float3(0.75, 0.05, 0.0), float3(1.0, 0.28, 0.015), b);
c = lerp(c, float3(1.0, 0.62, 0.16), b * b * b * b);
float a = b * Guc;
return float4(c * a * Parlaklik, a);
"""

DUMAN = GURULTU + """
float2 p = UV - 0.5;
float yuvarlak = saturate(1.0 - length(p) * 2.0);
return yuvarlak * yuvarlak * (0.45 + g.fbm(UV * 4.0 + Kayma * 7.0)) * Gorunurluk;
"""


def yeni(ad):
    yol = f"{KLASOR}/{ad}"
    if kutup.does_asset_exist(yol):
        kutup.delete_asset(yol)
    return araclar.create_asset(ad, KLASOR, unreal.Material, unreal.MaterialFactoryNew())


def dugum(m, sinif, x, y, **ayar):
    d = mel.create_material_expression(m, sinif, x, y)
    for k, v in ayar.items():
        d.set_editor_property(k, v)
    return d


def sayi(m, ad, deger, y):
    return dugum(m, unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=ad, default_value=deger)


def ozel(m, kod, tur, girdiler):
    c = dugum(m, unreal.MaterialExpressionCustom, -500, 0, code=kod, output_type=tur)
    liste = []
    for ad in girdiler:
        g = unreal.CustomInput()
        g.set_editor_property("input_name", ad)
        liste.append(g)
    c.set_editor_property("inputs", liste)
    for ad, d in girdiler.items():
        if not mel.connect_material_expressions(d, "", c, ad):
            unreal.log_error(f"NewrozAtes: {ad} baglanamadi")
    return c


def bagla(d, ozellik):
    if not mel.connect_material_property(d, "", ozellik):
        unreal.log_error(f"NewrozAtes: {ozellik} baglanamadi")


def bitir(m):
    mel.recompile_material(m)
    kutup.save_loaded_asset(m, only_if_is_dirty=False)
    unreal.log(f"NewrozAtes: {m.get_name()} hazir")


def isiksiz(m, karisim):
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", karisim)
    m.set_editor_property("two_sided", True)


m = yeni("M_Alev")
isiksiz(m, unreal.BlendMode.BLEND_ALPHA_COMPOSITE)
c = ozel(m, ALEV, unreal.CustomMaterialOutputType.CMOT_FLOAT4, {
    "UV": dugum(m, unreal.MaterialExpressionTextureCoordinate, -900, -200),
    "Zaman": dugum(m, unreal.MaterialExpressionTime, -900, -100),
    "Tohum": sayi(m, "Tohum", 0.0, 0),
    "Guc": sayi(m, "Guc", 1.0, 100),
    "Parlaklik": sayi(m, "Parlaklik", 1.3, 200),
})
renk = dugum(m, unreal.MaterialExpressionComponentMask, -200, -50, r=True, g=True, b=True, a=False)
alfa = dugum(m, unreal.MaterialExpressionComponentMask, -200, 100, r=False, g=False, b=False, a=True)
mel.connect_material_expressions(c, "", renk, "")
mel.connect_material_expressions(c, "", alfa, "")
bagla(renk, MP.MP_EMISSIVE_COLOR)
bagla(alfa, MP.MP_OPACITY)
bitir(m)

m = yeni("M_Duman")
isiksiz(m, unreal.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property("used_with_instanced_static_meshes", True)
c = ozel(m, DUMAN, unreal.CustomMaterialOutputType.CMOT_FLOAT1, {
    "UV": dugum(m, unreal.MaterialExpressionTextureCoordinate, -900, -200),
    "Gorunurluk": dugum(m, unreal.MaterialExpressionPerInstanceCustomData, -900, 0, data_index=0),
    "Kayma": dugum(m, unreal.MaterialExpressionPerInstanceCustomData, -900, 120, data_index=1),
})
bagla(dugum(m, unreal.MaterialExpressionConstant3Vector, -200, -150, constant=unreal.LinearColor(0.05, 0.045, 0.04, 1)), MP.MP_EMISSIVE_COLOR)
bagla(c, MP.MP_OPACITY)
bitir(m)

m = yeni("M_Kivilcim")
isiksiz(m, unreal.BlendMode.BLEND_OPAQUE)
m.set_editor_property("used_with_instanced_static_meshes", True)
bagla(dugum(m, unreal.MaterialExpressionConstant3Vector, -200, 0, constant=unreal.LinearColor(20, 6, 0.8, 1)), MP.MP_EMISSIVE_COLOR)
bitir(m)

# Odun ve taş: tek renk; Kor parametresi odunun kızarması
m = yeni("M_Odun")
renk = dugum(m, unreal.MaterialExpressionVectorParameter, -500, 0, parameter_name="Renk", default_value=unreal.LinearColor(0.09, 0.045, 0.02, 1))
kor = dugum(m, unreal.MaterialExpressionScalarParameter, -700, 250, parameter_name="Kor", default_value=0.0)
turuncu = dugum(m, unreal.MaterialExpressionConstant3Vector, -700, 350, constant=unreal.LinearColor(1.0, 0.16, 0.01, 1))
carp = dugum(m, unreal.MaterialExpressionMultiply, -400, 300)
mel.connect_material_expressions(kor, "", carp, "A")
mel.connect_material_expressions(turuncu, "", carp, "B")
bagla(renk, MP.MP_BASE_COLOR)
bagla(carp, MP.MP_EMISSIVE_COLOR)
bagla(dugum(m, unreal.MaterialExpressionConstant, -300, 150, r=0.9), MP.MP_ROUGHNESS)
bitir(m)
