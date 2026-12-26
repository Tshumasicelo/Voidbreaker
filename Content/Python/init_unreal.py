"""Builds the game's textures and materials the first time the project opens in the editor.

Unreal runs this file by itself at start-up. It imports the pictures in Content/Art and creates the
materials in /Game/Generated. Later starts skip anything that has not changed, and bring in new versions
of anything that has. A note of what was imported is kept in Saved/VoidBreakerArt.json.

To rebuild everything, delete the Generated folder in the Content Browser and restart the editor.
"""
import hashlib
import json
import os

import unreal

FOLDER = "/Game/Generated"
ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()), "Art")

# Folders of interface pictures. Every file in them is imported under the same name.
PICTURES = ("UI", "People")
SOUNDS = os.path.join(os.path.dirname(ART), "Audio")
NOTES = os.path.join(os.path.dirname(os.path.dirname(ART)), "Saved", "VoidBreakerArt.json")

lib = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary

# Name: (is colour, is normal map)
TEXTURES = {
    "Hull_Colour": (True, False), "Hull_Normal": (False, True), "Hull_Lights": (True, False),
    "Alien_Colour": (True, False), "Alien_Normal": (False, True), "Alien_Lights": (True, False),
    **{f"Sky{number}": (True, False) for number in range(1, 7)}, "Earth": (True, False), "Fire": (True, False), "Flare": (True, False), "Energy": (True, False), "Land": (True, False),
    "PlanetRed": (True, False), "PlanetTeal": (True, False),
}


def signature(path):
    with open(path, "rb") as file:
        return hashlib.md5(file.read()).hexdigest()


def read_notes():
    try:
        with open(NOTES, encoding="utf-8") as file:
            return json.load(file)
    except (OSError, ValueError):
        return {}


def write_notes():
    os.makedirs(os.path.dirname(NOTES), exist_ok=True)
    with open(NOTES, "w", encoding="utf-8") as file:
        json.dump(notes, file, indent=1, sort_keys=True)


notes = read_notes()


def is_new(asset, path):
    """True if the asset is missing or was made from an older version of the file."""
    return not assets.does_asset_exist(f"{FOLDER}/{asset}") or notes.get(asset) != signature(path)


def missing_textures():
    return [name for name in TEXTURES if is_new(name, os.path.join(ART, name + ".png"))]


def import_textures(names):
    tasks = []
    for name in names:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(ART, name + ".png"))
        task.set_editor_property("destination_path", FOLDER)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name in names:
        is_colour, is_normal = TEXTURES[name]
        texture = unreal.load_asset(f"{FOLDER}/{name}")
        if not texture:
            unreal.log_error(f"Void Breaker: could not import the picture {name}")
            continue
        texture.set_editor_property("srgb", is_colour)
        if is_normal:
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        assets.save_loaded_asset(texture)


def missing_pictures():
    found = []
    for folder in PICTURES:
        path = os.path.join(ART, folder)
        for file in sorted(os.listdir(path)) if os.path.isdir(path) else []:
            name, kind = os.path.splitext(file)
            if kind in (".png", ".jpg") and is_new(f"{folder}/{name}", os.path.join(ART, folder, file)):
                found.append((folder, name, os.path.join(path, file)))
    return found


def import_pictures(found):
    tasks = []
    for folder, name, path in found:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", f"{FOLDER}/{folder}")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for folder, name, _ in found:
        texture = unreal.load_asset(f"{FOLDER}/{folder}/{name}")
        if not texture:
            unreal.log_error(f"Void Breaker: could not import the picture {name}")
            continue
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
        texture.set_editor_property("never_stream", True)
        # Icons are drawn at many sizes, so they keep smaller copies. Frames and banners do not need them.
        if not name.startswith(("Icon_", "Round")):
            texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        assets.save_loaded_asset(texture)


def missing_sounds():
    names = [os.path.splitext(file)[0] for file in sorted(os.listdir(SOUNDS)) if file.endswith(".wav")]
    return [name for name in names if is_new(f"Audio/{name}", os.path.join(SOUNDS, name + ".wav"))]


def import_sounds(names):
    tasks = []
    for name in names:
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", os.path.join(SOUNDS, name + ".wav"))
        task.set_editor_property("destination_path", f"{FOLDER}/Audio")
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", False)
        tasks.append(task)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for name in names:
        sound = unreal.load_asset(f"{FOLDER}/Audio/{name}")
        if not sound:
            unreal.log_error(f"Void Breaker: could not import the sound {name}")
            continue
        sound.set_editor_property("looping", name.startswith(("Music_", "Loop_")))
        assets.save_loaded_asset(sound)


class Graph:
    """A short way to write a material's node graph."""

    def __init__(self, name, unlit=False, additive=False, two_sided=False):
        tools = unreal.AssetToolsHelpers.get_asset_tools()
        self.material = tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())
        if unlit:
            self.material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        if additive:
            self.material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
        self.material.set_editor_property("two_sided", two_sided)
        self.count = 0

    def node(self, kind, **properties):
        self.count += 1
        made = lib.create_material_expression(self.material, kind, -1400 + 220 * (self.count % 6), 160 * (self.count // 6))
        for key, value in properties.items():
            made.set_editor_property(key, value)
        return made

    def join(self, source, target, pin, output=""):
        if not lib.connect_material_expressions(source, output, target, pin):
            raise RuntimeError(f"{self.material.get_name()}: cannot connect pin '{pin}'")
        return target

    def scalar(self, name, value):
        return self.node(unreal.MaterialExpressionScalarParameter, parameter_name=name, default_value=value)

    def colour(self, name="Color"):
        return self.node(unreal.MaterialExpressionVectorParameter, parameter_name=name, default_value=unreal.LinearColor(1, 1, 1, 1))

    def constant(self, value):
        return self.node(unreal.MaterialExpressionConstant, r=value)

    def picture(self, name, default, normal=False, uv=None):
        sampler = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
        made = self.node(unreal.MaterialExpressionTextureSampleParameter2D, parameter_name=name,
                         texture=unreal.load_asset(f"{FOLDER}/{default}"), sampler_type=sampler)
        if uv:
            self.join(uv, made, "UVs")
        return made

    def multiply(self, a, b, a_out=""):
        made = self.node(unreal.MaterialExpressionMultiply)
        self.join(a, made, "A", a_out)
        return self.join(b, made, "B")

    def add(self, a, b):
        made = self.node(unreal.MaterialExpressionAdd)
        self.join(a, made, "A")
        return self.join(b, made, "B")

    def invert(self, a):
        return self.join(a, self.node(unreal.MaterialExpressionOneMinus), "")

    def power(self, base, exponent):
        made = self.node(unreal.MaterialExpressionPower)
        self.join(base, made, "Base")
        return self.join(exponent, made, "Exp")

    def edge(self, exponent):
        """0 where the surface faces the camera, up to 1 at its outline."""
        return self.node(unreal.MaterialExpressionFresnel, exponent=exponent, base_reflect_fraction=0.0)

    def along(self):
        """The V texture coordinate."""
        uv = self.node(unreal.MaterialExpressionTextureCoordinate)
        return self.join(uv, self.node(unreal.MaterialExpressionComponentMask, r=False, g=True, b=False, a=False), "")

    def code(self, text, inputs, size=1):
        """A few lines of shader code. Inputs are (name, node) pairs, and size is how many numbers it returns."""
        made = self.node(unreal.MaterialExpressionCustom)
        pins = []
        for name, _ in inputs:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        made.set_editor_property("inputs", pins)
        kinds = unreal.CustomMaterialOutputType
        made.set_editor_property("output_type", {1: kinds.CMOT_FLOAT1, 3: kinds.CMOT_FLOAT3}[size])
        made.set_editor_property("code", text)
        for name, source in inputs:
            self.join(source, made, name)
        return made

    def output(self, source, target, output=""):
        if not lib.connect_material_property(source, output, target):
            raise RuntimeError(f"{self.material.get_name()}: cannot connect an output")

    def finish(self):
        lib.recompile_material(self.material)
        assets.save_loaded_asset(self.material)


def build_hull(name):
    """Painted metal. The game swaps in the alien textures for alien ships."""
    g = Graph(name)
    paint = g.multiply(g.picture("PanelColour", "Hull_Colour"), g.colour(), "RGB")
    g.output(paint, unreal.MaterialProperty.MP_BASE_COLOR)
    g.output(g.picture("PanelNormal", "Hull_Normal", normal=True), unreal.MaterialProperty.MP_NORMAL, "RGB")
    g.output(g.scalar("Metallic", 0.35), unreal.MaterialProperty.MP_METALLIC)
    g.output(g.scalar("Roughness", 0.48), unreal.MaterialProperty.MP_ROUGHNESS)
    lights = g.multiply(g.picture("PanelLights", "Hull_Lights"), g.scalar("LightStrength", 6.0), "RGB")
    # A little light of its own keeps the shaded side visible against black space.
    g.output(g.add(lights, g.multiply(paint, g.scalar("Fill", 0.12))), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_glass(name):
    g = Graph(name)
    g.output(g.colour(), unreal.MaterialProperty.MP_BASE_COLOR)
    g.output(g.constant(0.9), unreal.MaterialProperty.MP_METALLIC)
    g.output(g.constant(0.08), unreal.MaterialProperty.MP_ROUGHNESS)
    g.finish()


def build_glow(name):
    g = Graph(name, unlit=True)
    g.output(g.multiply(g.colour(), g.scalar("Strength", 6.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_flame(name):
    """Flames and laser beams: brightest at the start and along the middle, fading to nothing."""
    g = Graph(name, unlit=True, additive=True)
    length = g.power(g.invert(g.along()), g.scalar("Fade", 1.6))
    middle = g.power(g.invert(g.edge(1.0)), g.constant(1.8))
    shape = g.multiply(length, middle)
    core = g.multiply(g.power(shape, g.constant(3.0)), g.constant(0.8))  # White-hot centre.
    light = g.multiply(g.add(g.multiply(g.colour(), g.constant(1.0)), core), shape)
    g.output(g.multiply(light, g.scalar("Strength", 4.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_sprite(name):
    """A flat picture made of light. Scale and offset choose one frame of a sheet."""
    g = Graph(name, unlit=True, additive=True, two_sided=True)
    uv = g.multiply(g.node(unreal.MaterialExpressionTextureCoordinate), g.scalar("Scale", 1.0))
    offset = g.node(unreal.MaterialExpressionAppendVector)
    g.join(g.scalar("OffsetU", 0.0), offset, "A")
    g.join(g.scalar("OffsetV", 0.0), offset, "B")
    picture = g.picture("Picture", "Flare", uv=g.add(uv, offset))
    g.output(g.multiply(g.multiply(picture, g.colour(), "RGB"), g.scalar("Strength", 2.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_shield(name):
    """An energy bubble: a bright outline with lightning across it."""
    g = Graph(name, unlit=True, additive=True)
    rim = g.edge(2.5)
    veins = g.multiply(g.picture("Veins", "Energy"), g.add(rim, g.constant(0.25)), "RGB")
    light = g.multiply(g.add(veins, g.multiply(rim, g.constant(1.5))), g.colour())
    g.output(g.multiply(light, g.scalar("Strength", 2.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_planet(name):
    """A world with an edge of air. If Sunlight is set, the air only shines where the sun can reach it."""
    g = Graph(name)
    g.output(g.multiply(g.picture("Picture", "Earth"), g.constant(0.45), "RGB"), unreal.MaterialProperty.MP_BASE_COLOR)
    g.output(g.constant(0.85), unreal.MaterialProperty.MP_ROUGHNESS)
    way = g.node(unreal.MaterialExpressionVectorParameter, parameter_name="Sunlight", default_value=unreal.LinearColor(0, 0, 0, 1))
    air = g.code("""float Lit = dot(Way, Way) > 0.01 ? saturate(dot(normalize(Up), -Way) * 1.4 + 0.12) : 1;
return Edge * Lit;""", [("Way", way), ("Up", g.node(unreal.MaterialExpressionVertexNormalWS)), ("Edge", g.edge(2.6))])
    g.output(g.multiply(g.multiply(air, g.colour("Air")), g.scalar("AirStrength", 1.4)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_ghost(name):
    """A shape made of light with a bright outline, for cloaked, phased and false ships."""
    g = Graph(name, unlit=True, additive=True)
    light = g.multiply(g.add(g.multiply(g.edge(1.6), g.constant(1.5)), g.constant(0.12)), g.colour())
    g.output(g.multiply(light, g.scalar("Strength", 2.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_lane(name):
    """A flat sheet of light, for warnings on the field and its closing sides."""
    g = Graph(name, unlit=True, additive=True, two_sided=True)
    g.output(g.multiply(g.colour(), g.scalar("Strength", 0.5)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_ray(name):
    """Soft shafts of light and the wave in front of a fast ship: strongest along the middle, fading outward."""
    g = Graph(name, unlit=True, additive=True, two_sided=True)
    shape = g.code("""float Middle = sin(UV.x * 3.14159);
return Middle * Middle * pow(saturate(1 - UV.y), 1.6) * smoothstep(0, 0.14, UV.y);""", [("UV", g.node(unreal.MaterialExpressionTextureCoordinate))])
    g.output(g.multiply(g.multiply(shape, g.colour()), g.scalar("Strength", 0.4)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_land(name):
    """Ground: dust where it is flat, dark rock where it is steep, and haze in the distance."""
    g = Graph(name)
    haze = [("Depth", g.node(unreal.MaterialExpressionPixelDepth))]
    ground = g.code("""float Fog = pow(saturate((Depth - 900) / 4600), 0.75);
float3 Paint = lerp(Steep, Flat, smoothstep(0.5, 0.92, normalize(Up).z));
return Paint * sqrt(Rock.r) * 2.1 * (1 - Fog);""", haze + [
        ("Steep", g.colour("Steep")), ("Flat", g.colour()), ("Up", g.node(unreal.MaterialExpressionVertexNormalWS)), ("Rock", g.picture("Picture", "Land"))], 3)
    g.output(ground, unreal.MaterialProperty.MP_BASE_COLOR)
    g.output(g.constant(0.95), unreal.MaterialProperty.MP_ROUGHNESS)
    fog = g.code("return Haze * pow(saturate((Depth - 900) / 4600), 0.75);", haze + [("Haze", g.colour("Haze"))], 3)
    g.output(fog, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_room(name):
    """Interior mapping: works out what the eye would see in the room behind each window, without building any rooms."""
    g = Graph(name, unlit=True)
    eye = g.node(unreal.MaterialExpressionTransform, transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD,
                 transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
    g.join(g.node(unreal.MaterialExpressionCameraVectorWS), eye, "")
    view = g.code("""float2 Cell = floor(UV), F = frac(UV);
// Follow the line of sight into a room that is 1 wide, 1 high and 1 deep. Real rooms are 1.5 times as wide as they are high.
float3 D = float3(-Eye.x, -Eye.y * 1.5, max(Eye.z, 0.02));
D.xy += (abs(D.xy) < 0.0001) * 0.0001;
float3 P = float3(F, 0);
float3 T = (step(0, D) - P) / D;
float Reach = min(T.x, min(T.y, T.z));
float3 Hit = P + D * Reach;
float A = frac(sin(dot(Cell, float2(12.9898, 78.233))) * 43758.5453);
float B = frac(sin(dot(Cell + 7.3, float2(12.9898, 78.233))) * 43758.5453);
float3 Lamp = lerp(float3(1, 0.62, 0.28), float3(0.45, 0.75, 1), step(0.72, B));
float Shade = 0.5;
if (Reach == T.z) { Shade = 0.75 * (0.7 + 0.5 * step(0.12, abs(Hit.x - B)) * step(0.2, Hit.y)); }
else if (Reach == T.y) { Shade = D.y > 0 ? 0.28 : 1.5 * (0.35 + 2 * step(abs(Hit.x - 0.5), 0.18)); }
Shade *= 1.15 - 0.65 * Hit.z;
// A desk, and sometimes a person, as flat shapes part of the way in.
float Near = 0.35 + 0.3 * B;
float3 G = P + D * (Near / D.z);
if (Near / D.z < Reach)
{
	float Off = abs(G.x - (0.25 + 0.5 * A));
	if (G.y > 0.62 && Off < 0.24) { Shade *= 0.16; }
	if (B > 0.45 && Off < 0.05 && G.y > 0.38) { Shade *= 0.12; }
}
float Glass = step(0.05, F.x) * step(F.x, 0.95) * step(0.09, F.y) * step(F.y, 0.91);
return Lamp * Shade * (step(0.45, A) * 0.95 + 0.03) * Glass + float3(0.012, 0.016, 0.022);""", [
        ("UV", g.node(unreal.MaterialExpressionTextureCoordinate)), ("Eye", eye)], 3)
    g.output(g.multiply(view, g.scalar("Strength", 1.0)), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


def build_sky(name):
    g = Graph(name, unlit=True, two_sided=True)
    g.output(g.multiply(g.picture("Picture", "Sky1"), g.scalar("Strength", 1.0), "RGB"), unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    g.finish()


MATERIALS = {
    "M_Hull": build_hull, "M_Glass": build_glass, "M_Glow": build_glow, "M_Flame": build_flame,
    "M_Sprite": build_sprite, "M_Shield": build_shield, "M_Sky": build_sky, "M_Planet": build_planet, "M_Ghost": build_ghost, "M_Lane": build_lane,
    "M_Ray": build_ray, "M_Land": build_land, "M_Room": build_room,
}


def build():
    recipe = os.path.abspath(__file__) if "__file__" in globals() else os.path.join(os.path.dirname(ART), "Python", "init_unreal.py")
    textures, pictures, sounds = missing_textures(), missing_pictures(), missing_sounds()
    materials = [name for name in MATERIALS if is_new(name, recipe)]
    if not materials and not pictures and not sounds and not textures:
        return
    unreal.log("Void Breaker: building textures, materials and sounds. This takes a while the first time.")
    if textures:
        import_textures(textures)
    if pictures:
        import_pictures(pictures)
    for name in materials:
        try:
            if assets.does_asset_exist(f"{FOLDER}/{name}"):
                assets.delete_asset(f"{FOLDER}/{name}")
            MATERIALS[name](name)
        except Exception as error:  # Report it, remove the half-built material and carry on with the others.
            unreal.log_error(f"Void Breaker: {name} failed: {error}")
            assets.delete_asset(f"{FOLDER}/{name}")
    if sounds:
        import_sounds(sounds)

    # Remember what each one was made from. Anything that failed is left out, so the next start tries again.
    made = [(name, os.path.join(ART, name + ".png")) for name in textures] + [(name, recipe) for name in materials]
    made += [(f"{folder}/{name}", path) for folder, name, path in pictures] + [(f"Audio/{name}", os.path.join(SOUNDS, name + ".wav")) for name in sounds]
    for asset, path in made:
        if assets.does_asset_exist(f"{FOLDER}/{asset}"):
            notes[asset] = signature(path)
    write_notes()
    unreal.log("Void Breaker: textures and materials are ready")


def when_ready(_delta):
    """Waits until the editor has finished finding the project's files."""
    if unreal.AssetRegistryHelpers.get_asset_registry().is_loading_assets():
        return
    unreal.unregister_slate_post_tick_callback(handle)
    build()


# Packaging and other command-line runs have no editor window to wait for.
if not unreal.SystemLibrary.is_unattended():
    handle = unreal.register_slate_post_tick_callback(when_ready)
