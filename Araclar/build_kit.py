"""
Builds the building kit the Sur builders use: stone textures, surface materials and kit meshes.

The assets it writes are committed, so run it only when the kit itself changes:
  UnrealEditor-Cmd Newroz.uproject -run=pythonscript -script=Araclar/build_kit.py -AllowCommandletRendering

Textures are the CC0 Poly Haven sets credited in Kaynaklar/Dokular/KAYNAK.md. They are downloaded
into Saved/Downloads once; existing assets are updated in place so references to them stay valid.
"""
import json
import math
import os
import urllib.request

import unreal

MATERIALS = "/Game/Malzemeler"
TEXTURES = "/Game/Malzemeler/Dokular"
MESHES = "/Game/Modeller/Kit"
CACHE = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "Downloads")

# Poly Haven map names and the suffix each gets here. nor_dx is the DirectX normal map Unreal expects.
MAPS = {"Diffuse": "diff", "nor_dx": "nor", "arm": "arm"}

# Diyarbakir basalt is close to black and its limestone bands are bright: the contrast the walls are known for.
# Surface: (Poly Haven set, linear tint, saturation, tile size in metres, normal strength)
SURFACES = {
    "Basalt": ("castle_wall_slates", (0.075, 0.072, 0.07), 0.1, 3.0, 1.0),
    "DarkBasalt": ("castle_wall_slates", (0.05, 0.048, 0.046), 0.1, 2.5, 1.2),
    "Limestone": ("castle_wall_slates", (1.15, 1.05, 0.88), 0.35, 2.0, 0.6),
    "Wood": ("brown_planks_05", (0.45, 0.36, 0.28), 1.0, 2.0, 1.0),
}

# Blend weights from the surface normal, sharpened so the three projections don't smear into each other
WEIGHTS = "float3 w = pow(abs(N), 4); w /= dot(w, 1); float3 p = WP * Scale;"

TRIPLANAR_SAMPLE = WEIGHTS + """
return Tex.Sample(TexSampler, p.yz) * w.x + Tex.Sample(TexSampler, p.xz) * w.y + Tex.Sample(TexSampler, p.xy) * w.z;
"""

# Whiteout blend (Ben Golus, "Normal Mapping for a Triplanar Shader"): each projection's tangent
# normal is turned into world space before blending, so lighting stays right on every face of the
# stretched kit parts.
TRIPLANAR_NORMAL = WEIGHTS + """
float3 tx = Tex.Sample(TexSampler, p.yz).xyz * 2 - 1;
float3 ty = Tex.Sample(TexSampler, p.xz).xyz * 2 - 1;
float3 tz = Tex.Sample(TexSampler, p.xy).xyz * 2 - 1;
tx.xy *= Strength; ty.xy *= Strength; tz.xy *= Strength;
float3 nx = float3(tx.xy + N.zy, abs(tx.z) * N.x);
float3 ny = float3(ty.xy + N.xz, abs(ty.z) * N.y);
float3 nz = float3(tz.xy + N.xy, abs(tz.z) * N.z);
return normalize(nx.zyx * w.x + ny.xzy * w.y + nz.xyz * w.z);
"""

# Phones get one sample on the plane the face looks along instead of three. The gradients come
# from the continuous position, so the mip level does not jump where the plane switches.
PLANAR = "float3 a = abs(N); float3 p = WP * Scale; float3 px = ddx(p); float3 py = ddy(p);"

PLANAR_SAMPLE = PLANAR + """
if (a.z >= max(a.x, a.y)) return Tex.SampleGrad(TexSampler, p.xy, px.xy, py.xy);
if (a.x >= a.y) return Tex.SampleGrad(TexSampler, p.yz, px.yz, py.yz);
return Tex.SampleGrad(TexSampler, p.xz, px.xz, py.xz);
"""

PLANAR_NORMAL = PLANAR + """
float3 t;
if (a.z >= max(a.x, a.y))
{
    t = Tex.SampleGrad(TexSampler, p.xy, px.xy, py.xy).xyz * 2 - 1; t.xy *= Strength;
    return normalize(float3(t.xy + N.xy, abs(t.z) * N.z));
}
if (a.x >= a.y)
{
    t = Tex.SampleGrad(TexSampler, p.yz, px.yz, py.yz).xyz * 2 - 1; t.xy *= Strength;
    return normalize(float3(t.xy + N.zy, abs(t.z) * N.x).zyx);
}
t = Tex.SampleGrad(TexSampler, p.xz, px.xz, py.xz).xyz * 2 - 1; t.xy *= Strength;
return normalize(float3(t.xy + N.xz, abs(t.z) * N.y).xzy);
"""

assets = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
# The editor subsystem does not exist in a commandlet run; the older library does the same job there
MESH_LIB = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem) or unreal.EditorStaticMeshLibrary


def load_or_create(folder, name, cls, factory=None):
    path = f"{folder}/{name}"
    return unreal.load_asset(path) if eal.does_asset_exist(path) else assets.create_asset(name, folder, cls, factory)


# --- Textures ---------------------------------------------------------------
def download(name):
    files = {}
    listing = None
    for key, short in MAPS.items():
        path = os.path.join(CACHE, f"{name}_{short}_1k.jpg")
        if not os.path.exists(path):
            if listing is None:
                listing = fetch_json(f"https://api.polyhaven.com/files/{name}")
            os.makedirs(CACHE, exist_ok=True)
            with fetch(listing[key]["1k"]["jpg"]["url"]) as response:
                data = response.read()
            # Written whole or not at all: a half-written file would be taken for the cached texture next run
            with open(path + ".part", "wb") as f:
                f.write(data)
            os.replace(path + ".part", path)
        files[short] = path
    return files


def fetch(url):
    # Poly Haven refuses Python's default user agent
    return urllib.request.urlopen(urllib.request.Request(url, headers={"User-Agent": "newroz-kit"}))


def fetch_json(url):
    with fetch(url) as response:
        return json.load(response)


def texture(name, short):
    asset = f"T_{name}_{short}"
    if eal.does_asset_exist(f"{TEXTURES}/{asset}"):
        return unreal.load_asset(f"{TEXTURES}/{asset}")
    task = unreal.AssetImportTask()
    source = download(name)[short]
    task.set_editor_property("filename", source)
    # The default (Interchange) import keeps the source's full path as the asset's node id, which
    # would commit the home folder of whoever ran this; the plain factory keeps only a file name
    task.set_editor_property("factory", unreal.TextureFactory())
    task.set_editor_property("destination_path", TEXTURES)
    task.set_editor_property("destination_name", asset)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", False)
    assets.import_asset_tasks([task])
    tex = unreal.load_asset(f"{TEXTURES}/{asset}")
    tex.get_editor_property("asset_import_data").scripted_add_filename(os.path.basename(source), 0, "")
    if short != "diff":
        # Read as raw data by the projection nodes: no sRGB and no normal-map unpacking
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    eal.save_loaded_asset(tex)
    return tex


# --- Materials --------------------------------------------------------------
def expr(mat, cls, x, y, **props):
    e = mel.create_material_expression(mat, cls, x, y)
    for key, value in props.items():
        e.set_editor_property(key, value)
    return e


def link(source, target, pin):
    mel.connect_material_expressions(source, "", target, pin)


def custom(mat, x, y, code, output, inputs):
    pins = []
    for name in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    return expr(mat, unreal.MaterialExpressionCustom, x, y, code=code, output_type=output, inputs=pins)


def surface_material():
    """World-aligned stone: the kit stretches a few meshes to any size, so UVs cannot carry the texture."""
    mat = load_or_create(MATERIALS, "M_Surface", unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    # The projection nodes already return a world-space normal
    mat.set_editor_property("tangent_space_normal", False)

    float3, float4 = unreal.CustomMaterialOutputType.CMOT_FLOAT3, unreal.CustomMaterialOutputType.CMOT_FLOAT4
    wp = expr(mat, unreal.MaterialExpressionWorldPosition, -1700, 0)
    n = expr(mat, unreal.MaterialExpressionVertexNormalWS, -1700, 120)
    strength = expr(mat, unreal.MaterialExpressionScalarParameter, -1700, 900, parameter_name="NormalStrength", default_value=1.0)

    def per_metre(name, default, y):
        # Scale that turns centimetres into texture repeats: 1 / (metres * 100)
        metres = expr(mat, unreal.MaterialExpressionScalarParameter, -1900, y, parameter_name=name, default_value=default)
        centimetres = expr(mat, unreal.MaterialExpressionMultiply, -1750, y, const_b=100.0)
        link(metres, centimetres, "A")
        scale = expr(mat, unreal.MaterialExpressionDivide, -1600, y, const_a=1.0)
        link(centimetres, scale, "B")
        return scale

    scale = per_metre("TileMeters", 3.0, 300)

    def sample(tex, code, output, y, tile=scale, normal=False):
        node = custom(mat, -1100, y, code, output, ["Tex", "WP", "N", "Scale"] + (["Strength"] if normal else []))
        link(tex, node, "Tex")
        link(wp, node, "WP")
        link(n, node, "N")
        link(tile, node, "Scale")
        if normal:
            link(strength, node, "Strength")
        return node

    def projected(name, y, desktop, phone, output, normal=False):
        tex = expr(mat, unreal.MaterialExpressionTextureObjectParameter, -1500, y, parameter_name=name)
        switch = expr(mat, unreal.MaterialExpressionFeatureLevelSwitch, -800, y)
        link(sample(tex, desktop, output, y, normal=normal), switch, "Default")
        link(sample(tex, phone, output, y + 150, normal=normal), switch, "ES3_1")
        return tex, switch

    color_tex, color = projected("BaseColor", -400, TRIPLANAR_SAMPLE, PLANAR_SAMPLE, float4)
    _, arm = projected("ARM", 100, TRIPLANAR_SAMPLE, PLANAR_SAMPLE, float4)
    _, normal = projected("Normal", 600, TRIPLANAR_NORMAL, PLANAR_NORMAL, float3, normal=True)

    # Base colour = tint * colour with its saturation pulled toward grey
    rgb = expr(mat, unreal.MaterialExpressionComponentMask, -600, -400, r=True, g=True, b=True, a=False)
    link(color, rgb, "")
    saturation = expr(mat, unreal.MaterialExpressionScalarParameter, -750, -250, parameter_name="Saturation", default_value=1.0)
    grey = expr(mat, unreal.MaterialExpressionOneMinus, -600, -250)
    link(saturation, grey, "")
    desaturated = expr(mat, unreal.MaterialExpressionDesaturation, -450, -400)
    link(rgb, desaturated, "")
    link(grey, desaturated, "Fraction")
    tint = expr(mat, unreal.MaterialExpressionVectorParameter, -450, -250, parameter_name="Tint",
                default_value=unreal.LinearColor(1, 1, 1, 1))
    tinted = expr(mat, unreal.MaterialExpressionMultiply, -300, -350)
    link(desaturated, tinted, "A")
    link(tint, tinted, "B")

    # A second, much larger sample of the same texture breaks up the repeat along a long wall.
    # It is centred on 1 so it shades the tint up and down without shifting its mean.
    macro = sample(color_tex, PLANAR_SAMPLE, float4, -800, tile=per_metre("MacroMeters", 40.0, -800))
    macro_grey = expr(mat, unreal.MaterialExpressionDesaturation, -800, -800)
    link(macro, macro_grey, "")
    macro_amount = expr(mat, unreal.MaterialExpressionScalarParameter, -800, -650, parameter_name="MacroAmount", default_value=1.2)
    macro_lift = expr(mat, unreal.MaterialExpressionLinearInterpolate, -600, -750, const_a=0.5)
    link(macro_grey, macro_lift, "B")
    link(macro_amount, macro_lift, "Alpha")
    macro_gain = expr(mat, unreal.MaterialExpressionMultiply, -450, -750, const_b=2.0)
    link(macro_lift, macro_gain, "A")
    base = expr(mat, unreal.MaterialExpressionMultiply, -150, -400)
    link(tinted, base, "A")
    link(macro_gain, base, "B")
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # ARM packs ambient occlusion, roughness and metalness into one texture
    for i, prop in enumerate((unreal.MaterialProperty.MP_AMBIENT_OCCLUSION, unreal.MaterialProperty.MP_ROUGHNESS,
                              unreal.MaterialProperty.MP_METALLIC)):
        channel = expr(mat, unreal.MaterialExpressionComponentMask, -600, 100 + 100 * i, r=i == 0, g=i == 1, b=i == 2, a=False)
        link(arm, channel, "")
        mel.connect_material_property(channel, "", prop)
    mel.connect_material_property(normal, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def surface(master, name, source, tint, saturation, tile, strength):
    mi = load_or_create(MATERIALS, f"MI_{name}", unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    mel.set_material_instance_parent(mi, master)
    for param, short in (("BaseColor", "diff"), ("Normal", "nor"), ("ARM", "arm")):
        mel.set_material_instance_texture_parameter_value(mi, param, texture(source, short))
    mel.set_material_instance_vector_parameter_value(mi, "Tint", unreal.LinearColor(*tint, 1.0))
    mel.set_material_instance_scalar_parameter_value(mi, "Saturation", saturation)
    mel.set_material_instance_scalar_parameter_value(mi, "TileMeters", tile)
    mel.set_material_instance_scalar_parameter_value(mi, "NormalStrength", strength)
    eal.save_loaded_asset(mi)
    return mi


# --- Kit meshes -------------------------------------------------------------
def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


class Mesh:
    """Triangles in centimetres. Vertices shared between triangles shade smooth; separate ones leave a hard edge."""

    def __init__(self):
        self.points = []
        self.triangles = []

    def vertex(self, point):
        self.points.append(tuple(float(c) for c in point))
        return len(self.points) - 1

    def triangle(self, a, b, c, outward):
        """Adds a triangle that faces `outward`."""
        normal = cross(sub(self.points[b], self.points[a]), sub(self.points[c], self.points[a]))
        # Unreal's front face has (b - a) x (c - a) pointing into the surface
        self.triangles.append(((a, c, b) if dot(normal, outward) > 0 else (a, b, c), outward))

    def flat(self, corners, outward):
        """A flat fan with its own vertices."""
        ids = [self.vertex(p) for p in corners]
        for i in range(1, len(ids) - 1):
            self.triangle(ids[0], ids[i], ids[i + 1], outward)

    def strip(self, first, second, outward_of):
        """Quads between two rows of points, smooth along the rows. outward_of(i) gives quad i's facing."""
        a = [self.vertex(p) for p in first]
        b = [self.vertex(p) for p in second]
        for i in range(len(a) - 1):
            self.triangle(a[i], a[i + 1], b[i + 1], outward_of(i))
            self.triangle(a[i], b[i + 1], b[i], outward_of(i))


# Must match SurPart::ArchRise in Source/Newroz/SurKit.h
ARCH_RISE = 0.625


def arch_head(steps=8):
    """The two spandrels over a pointed opening, 1 m wide and deep, ARCH_RISE tall, standing on z = 0.

    The profile is the web version's: each half a quadratic curve from the springing point to the crown.
    """
    mesh = Mesh()
    top = 100.0 * ARCH_RISE
    for side in (-1, 1):
        spring, control, crown = (side * 50.0, 0.0), (side * 50.0, top - 10.0), (0.0, top)
        curve = []
        for i in range(steps + 1):
            t = i / steps
            curve.append(tuple((1 - t) ** 2 * s + 2 * (1 - t) * t * c + t * t * k for s, c, k in zip(spring, control, crown)))
        for y in (-50.0, 50.0):
            corner = (side * 50.0, y, top)
            for i in range(steps):
                mesh.flat([corner, (curve[i][0], y, curve[i][1]), (curve[i + 1][0], y, curve[i + 1][1])], (0, y, 0))

        def into_opening(i):
            # Perpendicular to the curve, on the side of the opening (below and toward the middle)
            dx, dz = curve[i + 1][0] - curve[i][0], curve[i + 1][1] - curve[i][1]
            return (-side * dz, 0, side * dx)

        mesh.strip([(x, -50.0, z) for x, z in curve], [(x, 50.0, z) for x, z in curve], into_opening)
    mesh.flat([(-50, -50, top), (50, -50, top), (50, 50, top), (-50, 50, top)], (0, 0, 1))
    return mesh


def static_mesh(name, mesh, material):
    asset = load_or_create(MESHES, name, unreal.StaticMesh)
    asset.set_editor_property("static_materials", [unreal.StaticMaterial(material_interface=material, material_slot_name="Surface")])
    description = unreal.StaticMesh.create_static_mesh_description(asset)
    group = description.create_polygon_group()
    description.set_polygon_group_material_slot_name(group, "Surface")
    vertices = []
    for point in mesh.points:
        vertex = description.create_vertex()
        description.set_vertex_position(vertex, unreal.Vector(*point))
        vertices.append(vertex)
    for corners, outward in mesh.triangles:
        # UVs are only a fallback (the kit surfaces are world-aligned): metres on the plane the face looks along
        axis = max(range(3), key=lambda i: abs(outward[i]))
        u, v = [i for i in range(3) if i != axis]
        instances = []
        for corner in corners:
            instance = description.create_vertex_instance(vertices[corner])
            description.set_vertex_instance_uv(instance, unreal.Vector2D(mesh.points[corner][u] / 100, mesh.points[corner][v] / 100), 0)
            instances.append(instance)
        description.create_triangle(group, instances)
    asset.build_from_static_mesh_descriptions([description], False, False)
    # No baked lighting in this project, so the second UV channel would be dead weight
    settings = MESH_LIB.get_lod_build_settings(asset, 0)
    settings.set_editor_property("generate_lightmap_u_vs", False)
    MESH_LIB.set_lod_build_settings(asset, 0, settings)
    eal.save_loaded_asset(asset)
    return asset


def main():
    master = surface_material()
    surfaces = {name: surface(master, name, *spec) for name, spec in SURFACES.items()}
    static_mesh("SM_ArchHead", arch_head(), surfaces["Basalt"])
    unreal.log("Newroz: building kit is ready.")


main()
