# Haven island greybox generator for Unreal Engine 5.9.
# Skyburns World. Creates /Game/Maps/L_Haven_Island. Does not touch L_Haven.
#
# Headless (Windows):
#   UnrealEditor-Cmd.exe SkyburnProtocol.uproject -ExecutePythonScript="Content/Python/build_haven_island.py"
#
# Heightmap only (no editor):
#   python Content/Python/build_haven_island.py --heightmap-only
#
# Layout (Austin, Jan 1): small island hub, ocean around it, Plaza Market in the
# center, ring road, Neon Wake north-west, Cosmetics west, Relay quest terminals
# south, INDOOR HANGARS east (enclosed, Loan Skiff inside), OUTDOOR HANGARS on
# the south-east waterfront, rooftop pads on the hangar roofs. No Dock Row, no
# piers, no boats. Ships only. Multiplayer capacity: 50 players, ~60 ship pads.
# Haven services: real-money cosmetics, scrip casino, quests. No selling, no cargo banking.

from __future__ import annotations

import math
import os
import struct
import sys
import zlib

# ---------------------------------------------------------------------------
# Tunables. Distances are Unreal centimeters. North is +Y, east is +X.
# ---------------------------------------------------------------------------

MAP_ASSET = "/Game/Maps/L_Haven_Island"
MAP_NAME = "L_Haven_Island"
LABEL_PREFIX = "HI_"

HEIGHTMAP_SIZE = 505  # 8 components * 63 quads + 1
LANDSCAPE_SCALE_XY = 200.0  # cm per quad. 504 * 200 = 100800 cm (~1008 m) of terrain
LANDSCAPE_SCALE_Z = 100.0
LANDSCAPE_Z = 0.0
HEIGHT_MID = 32768

ISLAND_RADIUS_CM = 40000.0  # 800 m across. Grown from 680 m only as needed for 60 Holdfast pads.
OCEAN_FLOOR_CM = -900.0
BEACH_HEIGHT_CM = 80.0
INLAND_HEIGHT_CM = 420.0
CLIFF_HEIGHT_CM = 980.0
SEA_LEVEL_CM = 0.0

# Holdfast is the largest ship: about 14 m long, 8 m wide. Pads are 20 m across
# with 34 m center spacing so two Holdfast hulls cannot overlap.
HOLDFAST_LENGTH_CM = 1400.0
HOLDFAST_WIDTH_CM = 800.0
PAD_RADIUS_CM = 1000.0
PAD_SPACING_CM = 3400.0
APPROACH_LANE_CM = 1800.0

# Plaza sits west of the indoor hangar so the Loan Skiff pad can stay at the
# current GameMode ship spawn (2400, -2200) without changing gameplay code.
PLAZA = (-16000.0, -2000.0)
PLAZA_RADIUS = 7200.0
RING_RADIUS = 9800.0
RING_WIDTH = 1400.0
PATH_WIDTH = 800.0

NEON_WAKE = (-25000.0, 10000.0)
COSMETICS = (-28000.0, -2000.0)
QUEST_BOARD = (-16000.0, -16000.0)
INDOOR_HANGAR = (2400.0, -2200.0)  # Loan Skiff pad I-01. Matches current GameMode ship spawn.
PLAYER_START = (1200.0, -2200.0)  # Inside hangar A, west of the Skiff pad
OUTDOOR_HANGARS = (18000.0, -20000.0)

INDOOR_HALF_X = 4500.0
INDOOR_HALF_Y = 9000.0
INDOOR_HEIGHT = 1800.0
DOOR_WIDTH = 2200.0
DOOR_HEIGHT = 1400.0

INDOOR_BAY_COUNT = 20
OUTDOOR_PAD_COUNT = 28
ROOFTOP_PAD_COUNT = 12

CAPTURE_SIZE = 2048
CAPTURE_ORTHO_WIDTH = 98000.0
MAP_EXPORT_REL = os.path.join("Planets", "HavenIsland", "T_HavenIsland_Map.png")

SEED = 17


def log(msg):
    _emit("log", "[Haven Island] " + str(msg))


def warn(msg):
    _emit("warning", "[Haven Island] " + str(msg))


def error(msg):
    _emit("error", "[Haven Island] " + str(msg))


def _emit(kind, msg):
    try:
        import unreal  # noqa: F401
        if kind == "warning":
            unreal.log_warning(msg)
        elif kind == "error":
            unreal.log_error(msg)
        else:
            unreal.log(msg)
        return
    except Exception:
        pass
    stream = sys.stderr if kind != "log" else sys.stdout
    stream.write(msg + "\n")


# ---------------------------------------------------------------------------
# Heightmap. Stdlib only, so this file can write PNG/R16 without the editor.
# ---------------------------------------------------------------------------

def _hash(ix, iy, seed):
    n = (ix * 374761393 + iy * 668265263 + seed * 1274126177) & 0xFFFFFFFF
    n = (n ^ (n >> 13)) * 1274126177 & 0xFFFFFFFF
    return (n & 0xFFFFFF) / float(0xFFFFFF)


def _smooth(t):
    return t * t * (3.0 - 2.0 * t)


def value_noise(x, y, seed):
    x0 = math.floor(x)
    y0 = math.floor(y)
    fx = _smooth(x - x0)
    fy = _smooth(y - y0)
    v00 = _hash(int(x0), int(y0), seed)
    v10 = _hash(int(x0) + 1, int(y0), seed)
    v01 = _hash(int(x0), int(y0) + 1, seed)
    v11 = _hash(int(x0) + 1, int(y0) + 1, seed)
    a = v00 + (v10 - v00) * fx
    b = v01 + (v11 - v01) * fx
    return a + (b - a) * fy


def fbm(x, y, seed, octaves=5):
    total = 0.0
    amp = 0.5
    freq = 1.0
    norm = 0.0
    for i in range(octaves):
        total += value_noise(x * freq, y * freq, seed + i * 19) * amp
        norm += amp
        amp *= 0.5
        freq *= 2.03
    return total / max(norm, 1e-6)


def clamp(v, lo, hi):
    return lo if v < lo else hi if v > hi else v


def lerp(a, b, t):
    return a + (b - a) * t


def landscape_half_extent():
    return 0.5 * (HEIGHTMAP_SIZE - 1) * LANDSCAPE_SCALE_XY


def world_to_uv(x, y):
    half = landscape_half_extent()
    u = (x + half) / (2.0 * half)
    v = (y + half) / (2.0 * half)
    return u, v


def uv_to_world(u, v):
    half = landscape_half_extent()
    x = -half + u * 2.0 * half
    y = -half + v * 2.0 * half
    return x, y


def island_radius_at(angle):
    # Mild coastline warp so the island is not a perfect circle.
    warp = (
        0.055 * math.sin(angle * 3.0 + 0.4)
        + 0.035 * math.sin(angle * 5.0 - 1.1)
        + 0.022 * math.sin(angle * 8.0 + 0.7)
    )
    return ISLAND_RADIUS_CM * (1.0 + warp)


def flatten_weight(x, y, cx, cy, radius, fade):
    d = math.hypot(x - cx, y - cy)
    if d <= radius:
        return 1.0
    if d >= radius + fade:
        return 0.0
    return 1.0 - _smooth((d - radius) / fade)


def haven_island_height_cm(x, y):
    """World Z in cm for a landscape vertex. Sea level is 0."""
    dist = math.hypot(x, y)
    angle = math.atan2(y, x)
    coast = island_radius_at(angle)
    inland = coast - dist

    n_large = fbm(x / 18000.0, y / 18000.0, SEED, 5)
    n_med = fbm(x / 7000.0, y / 7000.0, SEED + 3, 4)
    n_fine = fbm(x / 2200.0, y / 2200.0, SEED + 9, 3)
    rock = fbm(x / 1400.0, y / 1400.0, SEED + 21, 4)

    # Low cliffs on the north-west and south-west rims; beach on the south-east waterfront.
    cliff_mask = clamp(0.35 + 0.65 * math.cos(angle - 2.4), 0.0, 1.0)
    se_beach = clamp(0.55 + 0.45 * math.cos(angle + 0.7), 0.0, 1.0)

    if inland < -4500.0:
        shelf = clamp((-inland - 4500.0) / 18000.0, 0.0, 1.0)
        return lerp(-180.0, OCEAN_FLOOR_CM, shelf) + (n_fine - 0.5) * 40.0

    if inland < 0.0:
        t = clamp(-inland / 4500.0, 0.0, 1.0)
        shore = lerp(BEACH_HEIGHT_CM, -180.0, _smooth(t))
        return shore + (n_fine - 0.5) * 30.0

    beach_width = lerp(1800.0, 4200.0, se_beach)
    if inland < beach_width:
        t = inland / beach_width
        h = lerp(BEACH_HEIGHT_CM, INLAND_HEIGHT_CM * 0.55, _smooth(t))
        h += (n_fine - 0.5) * 35.0
        return h

    rim = clamp(1.0 - inland / 9000.0, 0.0, 1.0)
    cliff = cliff_mask * rim * (CLIFF_HEIGHT_CM - INLAND_HEIGHT_CM) * (0.45 + 0.55 * rock)
    hills = (n_large - 0.5) * 280.0 + (n_med - 0.5) * 140.0 + (n_fine - 0.5) * 40.0
    h = INLAND_HEIGHT_CM + hills + cliff

    # Flatten the walkable hub so roads and pads sit on a readable plane.
    pads = (
        (PLAZA[0], PLAZA[1], PLAZA_RADIUS + 400.0, 1800.0, INLAND_HEIGHT_CM),
        (PLAZA[0], PLAZA[1], RING_RADIUS + RING_WIDTH, 1400.0, INLAND_HEIGHT_CM),
        (NEON_WAKE[0], NEON_WAKE[1], 6200.0, 1800.0, INLAND_HEIGHT_CM + 20.0),
        (COSMETICS[0], COSMETICS[1], 5600.0, 1600.0, INLAND_HEIGHT_CM + 10.0),
        (QUEST_BOARD[0], QUEST_BOARD[1], 4800.0, 1600.0, INLAND_HEIGHT_CM),
        (INDOOR_HANGAR[0], INDOOR_HANGAR[1], 12000.0, 2000.0, INLAND_HEIGHT_CM),
        (14000.0, -2200.0, 12000.0, 2000.0, INLAND_HEIGHT_CM),
        (2400.0, 16000.0, 12000.0, 2000.0, INLAND_HEIGHT_CM),
        (14000.0, 16000.0, 12000.0, 2000.0, INLAND_HEIGHT_CM),
        (OUTDOOR_HANGARS[0], OUTDOOR_HANGARS[1], 14000.0, 2200.0, BEACH_HEIGHT_CM + 80.0),
    )
    for cx, cy, radius, fade, target in pads:
        w = flatten_weight(x, y, cx, cy, radius, fade)
        if w > 0.0:
            h = lerp(h, target, w)
    return h


def height_cm_to_u16(height_cm):
    stored = HEIGHT_MID + (height_cm - LANDSCAPE_Z) * 128.0 / LANDSCAPE_SCALE_Z
    return int(clamp(round(stored), 0, 65535))


def build_height_samples():
    samples = []
    heights_cm = []
    for iy in range(HEIGHTMAP_SIZE):
        v = iy / float(HEIGHTMAP_SIZE - 1)
        for ix in range(HEIGHTMAP_SIZE):
            u = ix / float(HEIGHTMAP_SIZE - 1)
            x, y = uv_to_world(u, v)
            h = haven_island_height_cm(x, y)
            heights_cm.append(h)
            samples.append(height_cm_to_u16(h))
    return samples, heights_cm


def write_png16(path, size, heights):
    def chunk(tag, data):
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    raw = bytearray()
    for y in range(size):
        raw.append(0)
        row = heights[y * size : (y + 1) * size]
        for sample in row:
            raw.extend(struct.pack(">H", sample))
    ihdr = struct.pack(">IIBBBBB", size, size, 16, 0, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(png)


def write_r16(path, heights):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        for sample in heights:
            handle.write(struct.pack("<H", sample))


def write_preview_png8(path, size, heights_cm):
    """8-bit RGB satellite-style preview from the height field. Used if SceneCapture cannot export."""
    raw = bytearray()
    # PNG row 0 is the top of the image. Landscape iy=0 is min Y (south), so
    # write north-up: image top is max Y.
    for y in range(size):
        raw.append(0)
        src_y = size - 1 - y
        for x in range(size):
            h = heights_cm[src_y * size + x]
            if h < SEA_LEVEL_CM - 40.0:
                depth = clamp((-h) / 900.0, 0.0, 1.0)
                r, g, b = int(18 + 20 * (1.0 - depth)), int(48 + 40 * (1.0 - depth)), int(78 + 50 * (1.0 - depth))
            elif h < 140.0:
                r, g, b = 168, 154, 112
            elif h > 780.0:
                r, g, b = 112, 108, 102
            else:
                t = clamp((h - 140.0) / 640.0, 0.0, 1.0)
                r, g, b = int(92 + 30 * t), int(118 - 10 * t), int(72 + 8 * t)
            raw.extend((r, g, b))

    def chunk(tag, data):
        crc = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(png)


def content_dir_fallback():
    here = os.path.dirname(os.path.abspath(__file__))
    # Content/Python -> Content
    return os.path.abspath(os.path.join(here, ".."))


def heightmap_paths(content_root=None):
    root = content_root or content_dir_fallback()
    folder = os.path.join(root, "Planets", "HavenIsland")
    return {
        "folder": folder,
        "png": os.path.join(folder, "HM_HavenIsland.png"),
        "r16": os.path.join(folder, "HM_HavenIsland.r16"),
        "preview": os.path.join(folder, "T_HavenIsland_Map.png"),
    }


def generate_heightmaps(content_root=None):
    paths = heightmap_paths(content_root)
    samples, heights_cm = build_height_samples()
    write_png16(paths["png"], HEIGHTMAP_SIZE, samples)
    write_r16(paths["r16"], samples)
    write_preview_png8(paths["preview"], HEIGHTMAP_SIZE, heights_cm)
    log("Wrote heightmap %s" % paths["png"])
    log("Wrote heightmap %s" % paths["r16"])
    log("Wrote height preview %s" % paths["preview"])
    return paths, samples, heights_cm


def indoor_halls():
    """Four fly-in halls. Hall A keeps the Loan Skiff pad at (2400, -2200)."""
    return (
        ("A", 2400.0, -2200.0),
        ("B", 14000.0, -2200.0),
        ("C", 2400.0, 16000.0),
        ("D", 14000.0, 16000.0),
    )


def indoor_pads():
    pads = []
    # I-01 is the Loan Skiff pad and stays on the GameMode spawn.
    pads.append({
        "id": "I-01",
        "kind": "indoor",
        "hall": "A",
        "x": INDOOR_HANGAR[0],
        "y": INDOOR_HANGAR[1],
        "loan_skiff": True,
    })
    index = 2
    for hall, cx, cy in indoor_halls():
        for bay in range(5):
            y = cy + (bay - 2) * PAD_SPACING_CM
            if hall == "A" and abs(cx - INDOOR_HANGAR[0]) < 1.0 and abs(y - INDOOR_HANGAR[1]) < 1.0:
                continue
            pads.append({
                "id": "I-%02d" % index,
                "kind": "indoor",
                "hall": hall,
                "x": cx,
                "y": y,
                "loan_skiff": False,
            })
            index += 1
    return pads


def outdoor_pads():
    pads = []
    cols, rows = 7, 4
    origin_x = OUTDOOR_HANGARS[0] - 0.5 * (cols - 1) * PAD_SPACING_CM
    origin_y = OUTDOOR_HANGARS[1] - 0.5 * (rows - 1) * PAD_SPACING_CM
    index = 1
    for row in range(rows):
        for col in range(cols):
            pads.append({
                "id": "O-%02d" % index,
                "kind": "outdoor",
                "x": origin_x + col * PAD_SPACING_CM,
                "y": origin_y + row * PAD_SPACING_CM,
            })
            index += 1
    return pads


def rooftop_pads():
    pads = []
    index = 1
    for hall, cx, cy in indoor_halls():
        for slot, oy in enumerate((-3400.0, 0.0, 3400.0)):
            pads.append({
                "id": "R-%02d" % index,
                "kind": "rooftop",
                "hall": hall,
                "x": cx,
                "y": cy + oy,
            })
            index += 1
    return pads


def all_landing_pads():
    return indoor_pads() + outdoor_pads() + rooftop_pads()


def pad_counts():
    return {
        "indoor": len(indoor_pads()),
        "outdoor": len(outdoor_pads()),
        "rooftop": len(rooftop_pads()),
        "total": len(all_landing_pads()),
    }


def sample_height_cm(heights_cm, x, y):
    if not heights_cm:
        return haven_island_height_cm(x, y)
    u, v = world_to_uv(x, y)
    fx = clamp(u, 0.0, 1.0) * (HEIGHTMAP_SIZE - 1)
    fy = clamp(v, 0.0, 1.0) * (HEIGHTMAP_SIZE - 1)
    x0 = int(math.floor(fx))
    y0 = int(math.floor(fy))
    x1 = min(HEIGHTMAP_SIZE - 1, x0 + 1)
    y1 = min(HEIGHTMAP_SIZE - 1, y0 + 1)
    tx = fx - x0
    ty = fy - y0
    h00 = heights_cm[y0 * HEIGHTMAP_SIZE + x0]
    h10 = heights_cm[y0 * HEIGHTMAP_SIZE + x1]
    h01 = heights_cm[y1 * HEIGHTMAP_SIZE + x0]
    h11 = heights_cm[y1 * HEIGHTMAP_SIZE + x1]
    return lerp(lerp(h00, h10, tx), lerp(h01, h11, tx), ty)


# ---------------------------------------------------------------------------
# Unreal editor build
# ---------------------------------------------------------------------------

def run_unreal():
    import unreal

    ctx = EditorContext(unreal)
    ctx.run()


class EditorContext(object):
    def __init__(self, unreal):
        self.unreal = unreal
        self.heights_cm = None
        self.landscape = None
        self.used_fallback_terrain = False

    def run(self):
        log("Build start. Target map %s. L_Haven is left untouched." % MAP_ASSET)
        content = self.project_content_dir()
        paths, _samples, heights_cm = generate_heightmaps(content)
        self.heights_cm = heights_cm
        self.ensure_map()
        self.clear_generated()
        self.build_landscape(paths)
        self.build_water()
        self.build_lighting()
        self.build_roads()
        self.build_plaza()
        self.build_neon_wake()
        self.build_cosmetics()
        self.build_quest_board()
        self.build_indoor_hangars()
        self.build_outdoor_hangars()
        self.build_paths_and_greenery()
        self.scatter_rocks_and_trees()
        self.place_markers()
        self.place_player_start()
        self.place_world_layout()
        self.capture_satellite_map(paths)
        self.save_all()
        log("Build done. Open /Game/Maps/L_Haven_Island.")
        if self.used_fallback_terrain:
            warn("Landscape import did not stick. Greybox island tiles are in the level.")
            warn("Manual: Landscape Mode > Import from File > %s (505x505, scale 200,200,100)." % paths["r16"])
        log("Satellite map: %s" % paths["preview"])

    def project_content_dir(self):
        path = self.unreal.Paths.project_content_dir()
        try:
            return self.unreal.Paths.convert_relative_path_to_full(path)
        except Exception:
            return path

    def actor_sub(self):
        return self.unreal.get_editor_subsystem(self.unreal.EditorActorSubsystem)

    def level_sub(self):
        return self.unreal.get_editor_subsystem(self.unreal.LevelEditorSubsystem)

    def all_actors(self):
        try:
            return list(self.actor_sub().get_all_level_actors())
        except Exception:
            return []

    def find_label(self, label):
        for actor in self.all_actors():
            if actor and actor.get_actor_label() == label:
                return actor
        return None

    def set_prop(self, obj, names, value):
        if not obj:
            return False
        for name in names:
            try:
                obj.set_editor_property(name, value)
                return True
            except Exception:
                continue
        return False

    def rotator(self, pitch, yaw, roll=0.0):
        rot = self.unreal.Rotator()
        try:
            rot.pitch = float(pitch)
            rot.yaw = float(yaw)
            rot.roll = float(roll)
            return rot
        except Exception:
            return self.unreal.Rotator(float(pitch), float(yaw), float(roll))

    def spawn(self, cls, location, rotation=None, label=None):
        if not cls:
            return None
        if rotation is None:
            rotation = self.rotator(0.0, 0.0, 0.0)
        actor = None
        try:
            actor = self.actor_sub().spawn_actor_from_class(cls, location, rotation)
        except Exception as exc:
            warn("Spawn failed for %s: %s" % (label or cls, exc))
            return None
        if actor and label:
            try:
                actor.set_actor_label(label)
            except Exception:
                pass
        return actor

    def destroy(self, actor):
        if not actor:
            return
        try:
            self.actor_sub().destroy_actor(actor)
        except Exception:
            try:
                actor.destroy_actor()
            except Exception:
                pass

    def ground_z(self, x, y):
        return sample_height_cm(self.heights_cm, x, y)

    def load_mesh(self, *paths):
        for path in paths:
            if not path:
                continue
            try:
                if self.unreal.EditorAssetLibrary.does_asset_exist(path):
                    mesh = self.unreal.EditorAssetLibrary.load_asset(path)
                    if mesh:
                        return mesh
            except Exception:
                continue
        try:
            return self.unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
        except Exception:
            return None

    def paint(self, comp, color):
        if not comp:
            return
        mat = None
        for path in (
            "/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR",
            "/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial",
        ):
            try:
                if self.unreal.EditorAssetLibrary.does_asset_exist(path):
                    mat = self.unreal.EditorAssetLibrary.load_asset(path)
                    if mat:
                        break
            except Exception:
                continue
        if mat:
            try:
                comp.set_material(0, mat)
            except Exception:
                pass
        try:
            mid = comp.create_dynamic_material_instance(0)
            if mid:
                mid.set_vector_parameter_value("Color", color)
                mid.set_vector_parameter_value("BaseColor", color)
                mid.set_vector_parameter_value("BaseColorTint", color)
        except Exception:
            pass

    def spawn_mesh(self, location, scale, label, mesh_path=None, yaw=0.0, color=None, collision=True, shadows=True):
        existing = self.find_label(label)
        actor = existing if existing else self.spawn(
            self.unreal.StaticMeshActor, location, self.rotator(0.0, yaw, 0.0), label
        )
        if not actor:
            return None
        try:
            actor.set_actor_location(location, False, False)
            actor.set_actor_rotation(self.rotator(0.0, yaw, 0.0), False)
            actor.set_actor_scale3d(scale)
        except Exception:
            pass
        mesh = self.load_mesh(
            mesh_path,
            "/Engine/BasicShapes/Cube.Cube",
        )
        comp = None
        try:
            comp = actor.static_mesh_component
        except Exception:
            comp = None
        if mesh and comp:
            try:
                comp.set_static_mesh(mesh)
                comp.set_mobility(self.unreal.ComponentMobility.STATIC)
                if collision:
                    comp.set_collision_enabled(self.unreal.CollisionEnabled.QUERY_AND_PHYSICS)
                    comp.set_collision_profile_name("BlockAll")
                else:
                    comp.set_collision_enabled(self.unreal.CollisionEnabled.NO_COLLISION)
                self.set_prop(comp, ("cast_shadow", "cast_shadows"), bool(shadows))
            except Exception as exc:
                warn("Mesh setup failed on %s: %s" % (label, exc))
            if color is not None:
                self.paint(comp, color)
        return actor

    def spawn_label(self, text, location, yaw=0.0, size=180.0, color=None):
        label = LABEL_PREFIX + "Label_" + text.replace(" ", "_")
        actor = self.find_label(label)
        cls = getattr(self.unreal, "TextRenderActor", None)
        if not cls:
            warn("TextRenderActor missing; skip label " + text)
            return None
        if not actor:
            actor = self.spawn(cls, location, self.rotator(0.0, yaw, 0.0), label)
        if not actor:
            return None
        try:
            actor.set_actor_location(location, False, False)
            actor.set_actor_rotation(self.rotator(0.0, yaw, 0.0), False)
        except Exception:
            pass
        comp = None
        try:
            comp = actor.get_component_by_class(self.unreal.TextRenderComponent)
        except Exception:
            try:
                comp = actor.text_render
            except Exception:
                comp = None
        if comp:
            try:
                comp.set_text(text)
            except Exception:
                self.set_prop(comp, ("text",), text)
            self.set_prop(comp, ("world_size",), float(size))
            if color is not None:
                self.set_prop(comp, ("text_render_color",), color)
            try:
                align = getattr(self.unreal, "HorizTextAligment", None)
                if align is not None:
                    comp.set_editor_property("horizontal_alignment", align.EHTA_CENTER)
            except Exception:
                pass
        return actor

    def ensure_folder(self, path):
        try:
            if not self.unreal.EditorAssetLibrary.does_directory_exist(path):
                self.unreal.EditorAssetLibrary.make_directory(path)
        except Exception as exc:
            warn("Could not create folder %s: %s" % (path, exc))

    def ensure_map(self):
        self.ensure_folder("/Game/Maps")
        level_editor = self.level_sub()
        exists = False
        try:
            exists = self.unreal.EditorAssetLibrary.does_asset_exist(MAP_ASSET)
        except Exception:
            exists = False
        if exists:
            log(MAP_NAME + " already exists; rebuilding generated actors")
            if not level_editor.load_level(MAP_ASSET):
                raise RuntimeError("Could not open " + MAP_ASSET)
            return
        ok = False
        try:
            ok = level_editor.new_level(MAP_ASSET, False)
        except Exception as exc:
            warn("new_level failed: %s" % exc)
        if not ok:
            try:
                ok = self.unreal.EditorLevelLibrary.new_level(MAP_ASSET)
            except Exception as exc:
                warn("EditorLevelLibrary.new_level failed: %s" % exc)
        if not ok:
            raise RuntimeError("Failed to create " + MAP_ASSET)
        log("Created " + MAP_NAME)
        try:
            level_editor.save_current_level()
        except Exception:
            pass

    def clear_generated(self):
        keep_classes = set()
        for actor in list(self.all_actors()):
            if not actor:
                continue
            try:
                label = actor.get_actor_label()
            except Exception:
                continue
            if label.startswith(LABEL_PREFIX) or label.startswith("TerrainFallback_HavenIsland"):
                self.destroy(actor)
        log("Cleared previous Haven Island greybox actors")

    def landscape_has_components(self, actor):
        try:
            comps = actor.get_components_by_class(self.unreal.LandscapeComponent)
            return bool(comps)
        except Exception:
            return False

    def find_landscape(self):
        landscape_cls = getattr(self.unreal, "Landscape", None)
        proxy_cls = getattr(self.unreal, "LandscapeProxy", None)
        for actor in self.all_actors():
            if not actor:
                continue
            try:
                if landscape_cls and isinstance(actor, landscape_cls):
                    return actor
                if proxy_cls and isinstance(actor, proxy_cls) and self.landscape_has_components(actor):
                    return actor
            except Exception:
                name = ""
                try:
                    name = actor.get_class().get_name()
                except Exception:
                    name = ""
                if "Landscape" in name and "Spline" not in name:
                    return actor
        return None

    def landscape_material(self):
        for path in (
            "/Game/Materials/M_SkyburnProtocolLandscape.M_SkyburnProtocolLandscape",
            "/Game/Materials/M_SkyburnProtocolPBR.M_SkyburnProtocolPBR",
        ):
            try:
                if self.unreal.EditorAssetLibrary.does_asset_exist(path):
                    return self.unreal.EditorAssetLibrary.load_asset(path)
            except Exception:
                continue
        return None

    def build_landscape(self, paths):
        existing = self.find_landscape()
        if existing and self.landscape_has_components(existing):
            log("Landscape already present; reimporting heightmap")
            if self.import_heightmap(existing, paths):
                self.landscape = existing
                return
        created = self.try_create_landscape()
        if created:
            self.landscape = created
            try:
                created.set_actor_label(LABEL_PREFIX + "Landscape")
            except Exception:
                pass
            if self.import_heightmap(created, paths):
                log("Landscape created and heightmap imported")
                return
            warn("Landscape actor exists but height import failed")
        self.build_fallback_terrain()

    def try_create_landscape(self):
        unreal = self.unreal
        material = self.landscape_material()
        location = unreal.Vector(0.0, 0.0, LANDSCAPE_Z)
        rotation = self.rotator(0.0, 0.0, 0.0)
        scale = unreal.Vector(LANDSCAPE_SCALE_XY, LANDSCAPE_SCALE_XY, LANDSCAPE_SCALE_Z)
        subsystem_cls = getattr(unreal, "LandscapeEditorSubsystem", None)
        if subsystem_cls:
            try:
                subsystem = unreal.get_editor_subsystem(subsystem_cls)
            except Exception as exc:
                warn("LandscapeEditorSubsystem unavailable: %s" % exc)
                subsystem = None
            if subsystem and hasattr(subsystem, "create_landscape"):
                try:
                    landscape = subsystem.create_landscape(
                        location,
                        rotation,
                        scale,
                        unreal.IntPoint(8, 8),
                        1,
                        63,
                        material,
                        2,
                    )
                    if landscape:
                        log("Created landscape through LandscapeEditorSubsystem.create_landscape")
                        return landscape
                except Exception as exc:
                    warn("create_landscape failed: %s" % exc)
        warn("Could not create a Landscape actor automatically")
        return None

    def import_heightmap(self, landscape, paths):
        unreal = self.unreal
        subsystem_cls = getattr(unreal, "LandscapeEditorSubsystem", None)
        if subsystem_cls:
            try:
                subsystem = unreal.get_editor_subsystem(subsystem_cls)
            except Exception:
                subsystem = None
            if subsystem and hasattr(subsystem, "import_heightmap_from_file"):
                for path in (paths["png"], paths["r16"]):
                    try:
                        subsystem.import_heightmap_from_file(landscape, "Layer", path, False, False)
                        log("Imported heightmap via LandscapeEditorSubsystem: " + path)
                        return True
                    except Exception as exc:
                        warn("import_heightmap_from_file failed for %s: %s" % (path, exc))
            if subsystem and hasattr(subsystem, "set_heightmap_data") and self.heights_cm:
                try:
                    subsystem.set_heightmap_data(landscape, "Layer", [float(h) for h in self.heights_cm])
                    log("Wrote landscape heights through set_heightmap_data")
                    return True
                except Exception as exc:
                    warn("set_heightmap_data failed: %s" % exc)
        if hasattr(landscape, "landscape_import_heightmap_from_render_target"):
            rt = self.heightmap_to_render_target()
            if rt:
                try:
                    ok = landscape.landscape_import_heightmap_from_render_target(rt, False)
                    if ok:
                        log("Imported heightmap through LandscapeProxy render target")
                        return True
                except Exception as exc:
                    warn("landscape_import_heightmap_from_render_target failed: %s" % exc)
        return False

    def heightmap_to_render_target(self):
        if not self.heights_cm:
            return None
        unreal = self.unreal
        world = self.editor_world()
        if not world:
            return None
        try:
            rt = unreal.RenderingLibrary.create_render_target2d(
                world,
                HEIGHTMAP_SIZE,
                HEIGHTMAP_SIZE,
                unreal.TextureRenderTargetFormat.RTF_RGBA16F,
            )
        except Exception as exc:
            warn("Could not create height render target: %s" % exc)
            return None
        # Drawing thousands of pixels from Python is slow; skip unless we have a canvas helper.
        canvas_lib = getattr(unreal, "Canvas", None)
        if not canvas_lib:
            return None
        return rt

    def editor_world(self):
        try:
            return self.unreal.get_editor_subsystem(self.unreal.UnrealEditorSubsystem).get_editor_world()
        except Exception:
            try:
                return self.unreal.EditorLevelLibrary.get_editor_world()
            except Exception:
                return None

    def build_fallback_terrain(self):
        self.used_fallback_terrain = True
        warn("Building height-sampled greybox island tiles as a Landscape fallback")
        tiles = 36
        half = landscape_half_extent()
        tile = (half * 2.0) / tiles
        cube = "/Engine/BasicShapes/Cube.Cube"
        for iy in range(tiles):
            for ix in range(tiles):
                x = -half + (ix + 0.5) * tile
                y = -half + (iy + 0.5) * tile
                z = self.ground_z(x, y)
                if z < SEA_LEVEL_CM - 250.0:
                    continue
                color = self.unreal.LinearColor(0.42, 0.40, 0.34, 1.0)
                if z < 140.0:
                    color = self.unreal.LinearColor(0.62, 0.56, 0.40, 1.0)
                thickness = max(2.0, (z - OCEAN_FLOOR_CM) / 100.0)
                self.spawn_mesh(
                    self.unreal.Vector(x, y, z - thickness * 50.0),
                    self.unreal.Vector(tile / 100.0, tile / 100.0, thickness),
                    "TerrainFallback_HavenIsland_%02d_%02d" % (ix, iy),
                    cube,
                    color=color,
                    shadows=False,
                )
        log("Fallback island tiles placed")

    def build_water(self):
        ocean_cls = getattr(self.unreal, "WaterBodyOcean", None)
        if ocean_cls:
            existing = self.find_label(LABEL_PREFIX + "Ocean")
            ocean = existing if existing else self.spawn(
                ocean_cls, self.unreal.Vector(0.0, 0.0, SEA_LEVEL_CM), label=LABEL_PREFIX + "Ocean"
            )
            if ocean:
                try:
                    ocean.set_actor_location(self.unreal.Vector(0.0, 0.0, SEA_LEVEL_CM), False, False)
                except Exception:
                    pass
                self.fit_ocean_spline(ocean)
                zone_cls = getattr(self.unreal, "WaterZone", None)
                if zone_cls and not self.find_label(LABEL_PREFIX + "WaterZone"):
                    zone = self.spawn(zone_cls, self.unreal.Vector(0.0, 0.0, SEA_LEVEL_CM), label=LABEL_PREFIX + "WaterZone")
                    if zone:
                        try:
                            zone.set_actor_scale3d(self.unreal.Vector(80.0, 80.0, 1.0))
                        except Exception:
                            pass
                log("WaterBodyOcean placed")
                return
        warn("Water plugin ocean unavailable; placing a large sea plane")
        half = landscape_half_extent()
        self.spawn_mesh(
            self.unreal.Vector(0.0, 0.0, SEA_LEVEL_CM - 8.0),
            self.unreal.Vector((half * 2.2) / 100.0, (half * 2.2) / 100.0, 0.08),
            LABEL_PREFIX + "SeaPlane",
            "/Engine/BasicShapes/Plane.Plane",
            color=self.unreal.LinearColor(0.05, 0.16, 0.28, 1.0),
            collision=False,
            shadows=False,
        )

    def fit_ocean_spline(self, ocean):
        spline = None
        for cls_name in ("WaterSplineComponent", "SplineComponent"):
            cls = getattr(self.unreal, cls_name, None)
            if not cls:
                continue
            try:
                spline = ocean.get_component_by_class(cls)
            except Exception:
                spline = None
            if spline:
                break
        if not spline:
            warn("Ocean spline missing; default ocean extent will be used")
            return
        extent = landscape_half_extent() * 0.92
        points = (
            self.unreal.Vector(-extent, -extent, SEA_LEVEL_CM),
            self.unreal.Vector(extent, -extent, SEA_LEVEL_CM),
            self.unreal.Vector(extent, extent, SEA_LEVEL_CM),
            self.unreal.Vector(-extent, extent, SEA_LEVEL_CM),
        )
        try:
            spline.clear_spline_points(False)
            for point in points:
                spline.add_spline_point(point, self.unreal.SplineCoordinateSpace.WORLD, False)
            spline.set_closed_loop(True, True)
            spline.update_spline()
        except Exception as exc:
            warn("Could not author ocean spline: %s" % exc)

    def build_lighting(self):
        unreal = self.unreal
        # Dusk sun: low, warm, cheaper shadows.
        sun = None
        for actor in self.all_actors():
            if actor and isinstance(actor, unreal.DirectionalLight):
                sun = actor
                break
        if not sun:
            sun = self.spawn(unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 800.0), self.rotator(-12.0, 215.0, 0.0), LABEL_PREFIX + "Sun")
        if sun:
            try:
                sun.set_actor_label(LABEL_PREFIX + "Sun")
                sun.set_actor_rotation(self.rotator(-12.0, 215.0, 0.0), False)
            except Exception:
                pass
            light = None
            try:
                light = sun.get_component_by_class(unreal.DirectionalLightComponent)
            except Exception:
                try:
                    light = sun.light_component
                except Exception:
                    light = None
            self.set_prop(light, ("atmosphere_sun_light", "b_atmosphere_sun_light", "used_as_atmosphere_sun_light"), True)
            self.set_prop(light, ("intensity",), 6.5)
            self.set_prop(light, ("light_color",), unreal.LinearColor(1.0, 0.62, 0.38, 1.0))
            self.set_prop(light, ("cast_shadows",), True)
            self.set_prop(light, ("dynamic_shadow_distance_movable_light", "dynamic_shadow_distance_stationary_light"), 12000.0)
            self.set_prop(light, ("cascade_distribution_exponent",), 2.0)
            self.set_prop(light, ("shadow_amount",), 0.72)
            self.set_prop(light, ("contact_shadow_length",), 0.0)
            try:
                if light:
                    light.set_mobility(unreal.ComponentMobility.MOVABLE)
            except Exception:
                pass

        sky = None
        for actor in self.all_actors():
            if actor and isinstance(actor, unreal.SkyLight):
                sky = actor
                break
        if not sky:
            sky = self.spawn(unreal.SkyLight, unreal.Vector(0.0, 0.0, 600.0), label=LABEL_PREFIX + "SkyLight")
        if sky:
            try:
                sky.set_actor_label(LABEL_PREFIX + "SkyLight")
            except Exception:
                pass
            comp = None
            try:
                comp = sky.get_component_by_class(unreal.SkyLightComponent)
            except Exception:
                try:
                    comp = sky.light_component
                except Exception:
                    comp = None
            self.set_prop(comp, ("real_time_capture", "b_real_time_capture"), True)
            self.set_prop(comp, ("intensity",), 0.85)
            self.set_prop(comp, ("cast_shadows",), False)

        atmos_cls = getattr(unreal, "SkyAtmosphere", None)
        if atmos_cls:
            found = [a for a in self.all_actors() if a and isinstance(a, atmos_cls)]
            atmos = found[0] if found else self.spawn(atmos_cls, unreal.Vector(0.0, 0.0, 0.0), label=LABEL_PREFIX + "SkyAtmosphere")
            if atmos:
                try:
                    atmos.set_actor_label(LABEL_PREFIX + "SkyAtmosphere")
                except Exception:
                    pass

        fog = None
        for actor in self.all_actors():
            if actor and isinstance(actor, unreal.ExponentialHeightFog):
                fog = actor
                break
        if not fog:
            fog = self.spawn(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), label=LABEL_PREFIX + "HeightFog")
        if fog:
            try:
                fog.set_actor_label(LABEL_PREFIX + "HeightFog")
            except Exception:
                pass
            fog_comp = None
            try:
                fog_comp = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
            except Exception:
                fog_comp = None
            self.set_prop(fog_comp, ("fog_density",), 0.018)
            self.set_prop(fog_comp, ("fog_height_falloff",), 0.18)
            self.set_prop(fog_comp, ("fog_inscattering_color", "fog_in_scattering_color"), unreal.LinearColor(0.72, 0.42, 0.28, 1.0))
            self.set_prop(fog_comp, ("directional_inscattering_color",), unreal.LinearColor(1.0, 0.55, 0.28, 1.0))

        # No volumetric clouds: cheaper dusk sky, lighter shadows.
        cloud_cls = getattr(unreal, "VolumetricCloud", None)
        if cloud_cls:
            for actor in list(self.all_actors()):
                if actor and isinstance(actor, cloud_cls) and actor.get_actor_label().startswith(LABEL_PREFIX):
                    self.destroy(actor)

        pp = None
        for actor in self.all_actors():
            if actor and isinstance(actor, unreal.PostProcessVolume):
                pp = actor
                break
        if not pp:
            pp = self.spawn(unreal.PostProcessVolume, unreal.Vector(0.0, 0.0, 0.0), label=LABEL_PREFIX + "PostProcess")
        if pp:
            self.set_prop(pp, ("unbound", "b_unbound"), True)
            try:
                settings = pp.get_editor_property("settings")
                for name, value in (
                    ("override_auto_exposure_bias", True),
                    ("auto_exposure_bias", 0.05),
                    ("override_bloom_intensity", True),
                    ("bloom_intensity", 0.32),
                ):
                    try:
                        settings.set_editor_property(name, value)
                    except Exception:
                        continue
                pp.set_editor_property("settings", settings)
            except Exception:
                pass
        log("Dusk lighting placed: Sky Atmosphere, Directional Light, Sky Light, Height Fog")

    def road_point(self, x, y, z_lift=12.0):
        return self.unreal.Vector(x, y, self.ground_z(x, y) + z_lift)

    def build_roads(self):
        ring = []
        steps = 36
        for i in range(steps):
            ang = (2.0 * math.pi * i) / steps
            ring.append((PLAZA[0] + math.cos(ang) * RING_RADIUS, PLAZA[1] + math.sin(ang) * RING_RADIUS))
        self.place_road("RingRoad", ring, closed=True, width=RING_WIDTH)
        connectors = {
            "ToNeonWake": self.line_points(self.ring_exit(NEON_WAKE), NEON_WAKE, 10),
            "ToCosmetics": self.line_points(self.ring_exit(COSMETICS), COSMETICS, 10),
            "ToQuestBoard": self.line_points(self.ring_exit(QUEST_BOARD), QUEST_BOARD, 10),
            "ToIndoorHangars": self.line_points(self.ring_exit(INDOOR_HANGAR), (INDOOR_HANGAR[0] - INDOOR_HALF_X, INDOOR_HANGAR[1]), 10),
            "ToOutdoorHangars": self.line_points(self.ring_exit(OUTDOOR_HANGARS), OUTDOOR_HANGARS, 14),
        }
        for name, pts in connectors.items():
            self.place_road(name, pts, closed=False, width=PATH_WIDTH)
        self.build_approach_lanes()
        log("Ring road, district connectors, and ship approach lanes placed")

    def build_approach_lanes(self):
        # East-west taxi lanes between hangar rows, plus a water approach for outdoor pads.
        lanes = (
            ("IndoorTaxi_South", ((-2000.0, -2200.0), (20000.0, -2200.0))),
            ("IndoorTaxi_North", ((-2000.0, 16000.0), (20000.0, 16000.0))),
            ("IndoorTaxi_Cross", ((8200.0, -12000.0), (8200.0, 24000.0))),
            ("OutdoorApproach_SE", ((18000.0, -20000.0), (29000.0, -30000.0))),
            ("OutdoorTaxi_Mid", ((7800.0, -20000.0), (28200.0, -20000.0))),
        )
        for name, (a, b) in lanes:
            self.place_road(name, self.line_points(a, b, 10), closed=False, width=APPROACH_LANE_CM)

    def ring_exit(self, target):
        ang = math.atan2(target[1] - PLAZA[1], target[0] - PLAZA[0])
        return (PLAZA[0] + math.cos(ang) * RING_RADIUS, PLAZA[1] + math.sin(ang) * RING_RADIUS)

    def line_points(self, a, b, steps):
        pts = []
        for i in range(steps + 1):
            t = i / float(steps)
            pts.append((lerp(a[0], b[0], t), lerp(a[1], b[1], t)))
        return pts

    def place_road(self, name, points, closed, width):
        if self.try_spline_road(name, points, closed, width):
            return
        self.segment_road(name, points, closed, width)

    def try_spline_road(self, name, points, closed, width):
        # Prefer a Landscape spline if the landscape exists; otherwise a spline actor of road slabs.
        if self.landscape and hasattr(self.landscape, "create_landscape_spline"):
            try:
                spline = self.landscape.create_landscape_spline()
                if spline:
                    log("Landscape spline created for " + name)
                    return False  # still place visible greybox; landscape splines need a mesh asset
            except Exception:
                pass
        actor_cls = getattr(self.unreal, "Actor", None)
        spline_cls = getattr(self.unreal, "SplineComponent", None)
        mesh_cls = getattr(self.unreal, "SplineMeshComponent", None)
        if not actor_cls or not spline_cls:
            return False
        label = LABEL_PREFIX + "RoadSpline_" + name
        actor = self.spawn(actor_cls, self.road_point(points[0][0], points[0][1]), label=label)
        if not actor:
            return False
        spline = None
        try:
            spline = actor.add_component_by_class(spline_cls, False, self.unreal.Transform(), False)
        except Exception:
            try:
                spline = actor.get_component_by_class(spline_cls)
            except Exception:
                spline = None
        if not spline:
            self.destroy(actor)
            return False
        try:
            spline.clear_spline_points(False)
            for x, y in points:
                spline.add_spline_point(self.road_point(x, y), self.unreal.SplineCoordinateSpace.WORLD, False)
            spline.set_closed_loop(bool(closed), True)
            spline.update_spline()
        except Exception as exc:
            warn("Road spline points failed for %s: %s" % (name, exc))
            self.destroy(actor)
            return False
        if not mesh_cls:
            return False
        mesh = self.load_mesh("/Engine/BasicShapes/Cube.Cube")
        count = len(points) if closed else max(0, len(points) - 1)
        built = 0
        for i in range(count):
            try:
                start = spline.get_location_at_spline_point(i, self.unreal.SplineCoordinateSpace.WORLD)
                end_index = (i + 1) % len(points)
                end = spline.get_location_at_spline_point(end_index, self.unreal.SplineCoordinateSpace.WORLD)
                start_t = spline.get_tangent_at_spline_point(i, self.unreal.SplineCoordinateSpace.WORLD)
                end_t = spline.get_tangent_at_spline_point(end_index, self.unreal.SplineCoordinateSpace.WORLD)
                smc = actor.add_component_by_class(mesh_cls, False, self.unreal.Transform(), False)
                if not smc:
                    continue
                if mesh:
                    smc.set_static_mesh(mesh)
                smc.set_start_and_end(start, start_t, end, end_t, True)
                scale = self.unreal.Vector2D(width / 100.0, 0.12)
                self.set_prop(smc, ("start_scale",), scale)
                self.set_prop(smc, ("end_scale",), scale)
                built += 1
            except Exception:
                continue
        if built == 0:
            self.destroy(actor)
            return False
        log("Spline mesh road built: %s (%d segments)" % (name, built))
        return True

    def segment_road(self, name, points, closed, width):
        count = len(points) if closed else max(0, len(points) - 1)
        color = self.unreal.LinearColor(0.18, 0.18, 0.19, 1.0)
        for i in range(count):
            x0, y0 = points[i]
            x1, y1 = points[(i + 1) % len(points)]
            mx = 0.5 * (x0 + x1)
            my = 0.5 * (y0 + y1)
            dx = x1 - x0
            dy = y1 - y0
            length = max(80.0, math.hypot(dx, dy))
            yaw = math.degrees(math.atan2(dy, dx))
            z = self.ground_z(mx, my) + 8.0
            self.spawn_mesh(
                self.unreal.Vector(mx, my, z),
                self.unreal.Vector(length / 100.0, width / 100.0, 0.12),
                LABEL_PREFIX + "Road_%s_%02d" % (name, i),
                yaw=yaw,
                color=color,
                shadows=False,
            )

    def cylinder(self, x, y, z, radius, height, label, color, yaw=0.0):
        return self.spawn_mesh(
            self.unreal.Vector(x, y, z + height * 0.5),
            self.unreal.Vector(radius / 50.0, radius / 50.0, height / 100.0),
            label,
            "/Engine/BasicShapes/Cylinder.Cylinder",
            yaw=yaw,
            color=color,
        )

    def build_plaza(self):
        z = self.ground_z(PLAZA[0], PLAZA[1])
        self.cylinder(
            PLAZA[0], PLAZA[1], z, PLAZA_RADIUS, 28.0,
            LABEL_PREFIX + "PlazaDeck",
            self.unreal.LinearColor(0.55, 0.52, 0.46, 1.0),
        )
        self.cylinder(
            PLAZA[0], PLAZA[1], z + 28.0, 420.0, 80.0,
            LABEL_PREFIX + "PlazaHoloBase",
            self.unreal.LinearColor(0.25, 0.28, 0.32, 1.0),
        )
        # Cosmetic-only stalls. No loot, no selling. Two rings so 50 players can browse.
        stall_i = 0
        for radius, count, phase in ((3800.0, 8, 12.0), (5600.0, 10, 0.0)):
            for i in range(count):
                ang = math.radians(phase + (360.0 * i) / count)
                x = PLAZA[0] + math.cos(ang) * radius
                y = PLAZA[1] + math.sin(ang) * radius
                self.spawn_mesh(
                    self.unreal.Vector(x, y, self.ground_z(x, y) + 90.0),
                    self.unreal.Vector(2.6, 1.8, 1.8),
                    LABEL_PREFIX + "PlazaStall_%02d" % stall_i,
                    color=self.unreal.LinearColor(0.62, 0.48, 0.32, 1.0),
                )
                stall_i += 1
        self.spawn_label("PLAZA MARKET", self.unreal.Vector(PLAZA[0], PLAZA[1], z + 520.0), yaw=0.0, size=220.0)
        log("Plaza Market placed")

    def build_neon_wake(self):
        cx, cy = NEON_WAKE
        z = self.ground_z(cx, cy)
        colors = (
            self.unreal.LinearColor(0.12, 0.14, 0.18, 1.0),
            self.unreal.LinearColor(0.16, 0.10, 0.20, 1.0),
            self.unreal.LinearColor(0.10, 0.16, 0.20, 1.0),
        )
        towers = (
            (0.0, 0.0, 1600.0, 3200.0),
            (2800.0, 1200.0, 1300.0, 2600.0),
            (-2400.0, 1600.0, 1200.0, 2400.0),
            (1400.0, -2400.0, 1100.0, 2200.0),
            (-1600.0, -2200.0, 1000.0, 2000.0),
        )
        for i, (ox, oy, radius, height) in enumerate(towers):
            self.cylinder(cx + ox, cy + oy, z, radius, height, LABEL_PREFIX + "NeonTower_%02d" % i, colors[i % 3])
            # Neon ring near the top.
            self.cylinder(
                cx + ox, cy + oy, z + height - 180.0, radius + 40.0, 60.0,
                LABEL_PREFIX + "NeonRing_%02d" % i,
                self.unreal.LinearColor(0.15, 0.85, 0.95, 1.0) if i % 2 == 0 else self.unreal.LinearColor(0.92, 0.18, 0.72, 1.0),
            )
        # Walk-in hall facing the plaza. Floor is 42 m x 30 m for a 50-player crowd.
        hall_z = z
        hx, hy = cx, cy - 4200.0
        self.spawn_mesh(
            self.unreal.Vector(hx, hy, hall_z + 20.0),
            self.unreal.Vector(42.0, 30.0, 0.2),
            LABEL_PREFIX + "NeonHallFloor",
            color=self.unreal.LinearColor(0.20, 0.18, 0.22, 1.0),
        )
        self.spawn_mesh(self.unreal.Vector(hx, hy + 1500.0, hall_z + 320.0), self.unreal.Vector(42.0, 0.4, 6.0), LABEL_PREFIX + "NeonHallWall_N", color=colors[0])
        self.spawn_mesh(self.unreal.Vector(hx, hy - 1500.0, hall_z + 320.0), self.unreal.Vector(42.0, 0.4, 6.0), LABEL_PREFIX + "NeonHallWall_S", color=colors[0])
        self.spawn_mesh(self.unreal.Vector(hx - 2100.0, hy, hall_z + 320.0), self.unreal.Vector(0.4, 30.0, 6.0), LABEL_PREFIX + "NeonHallWall_W", color=colors[0])
        self.spawn_mesh(self.unreal.Vector(hx + 2100.0, hy - 900.0, hall_z + 320.0), self.unreal.Vector(0.4, 12.0, 6.0), LABEL_PREFIX + "NeonHallWall_EL", color=colors[0])
        self.spawn_mesh(self.unreal.Vector(hx + 2100.0, hy + 900.0, hall_z + 320.0), self.unreal.Vector(0.4, 12.0, 6.0), LABEL_PREFIX + "NeonHallWall_ER", color=colors[0])
        self.spawn_mesh(self.unreal.Vector(hx, hy, hall_z + 640.0), self.unreal.Vector(42.0, 30.0, 0.28), LABEL_PREFIX + "NeonHallRoof", color=colors[1])
        self.place_casino_tables(hx, hy, hall_z + 50.0)
        self.spawn_point_light(hx + 2100.0, hy, hall_z + 460.0, LABEL_PREFIX + "NeonDoorLight", self.unreal.LinearColor(0.2, 0.9, 1.0, 1.0), 18000.0)
        neon_color = None
        try:
            neon_color = self.unreal.Color(80, 230, 255, 255)
        except Exception:
            neon_color = None
        self.spawn_label("NEON WAKE", self.unreal.Vector(cx, cy, z + 3100.0), yaw=-40.0, size=240.0, color=neon_color)
        log("Neon Wake casino district placed")

    def place_casino_tables(self, cx, cy, z):
        casino_cls = None
        try:
            casino_cls = self.unreal.load_class(None, "/Script/SkyburnProtocol.HavenCasinoActor")
        except Exception:
            casino_cls = None
        meshes = {
            "Roulette": "/Game/Models/Props/SM_CasinoRoulette.SM_CasinoRoulette",
            "Slots": "/Game/Models/Props/SM_CasinoSlots.SM_CasinoSlots",
            "Blackjack": "/Game/Models/Props/SM_CasinoBlackjack.SM_CasinoBlackjack",
            "Dice": "/Game/Models/Props/SM_CasinoDice.SM_CasinoDice",
        }
        # 3 roulette, 3 blackjack, 8 slots, 2 dice. Scrip only.
        tables = []
        for i, ox in enumerate((-1200.0, 0.0, 1200.0)):
            tables.append(("Roulette_%d" % (i + 1), ox, 900.0, 0, "Roulette"))
            tables.append(("Blackjack_%d" % (i + 1), ox, -200.0, 2, "Blackjack"))
        for i in range(8):
            tables.append(("Slots_%d" % (i + 1), -1400.0 + i * 400.0, -1000.0, 1, "Slots"))
        tables.append(("Dice_1", -400.0, 200.0, 3, "Dice"))
        tables.append(("Dice_2", 400.0, 200.0, 3, "Dice"))
        for name, ox, oy, game, mesh_key in tables:
            loc = self.unreal.Vector(cx + ox, cy + oy, z)
            label = LABEL_PREFIX + "Casino_" + name
            if casino_cls and not self.find_label(label):
                table = self.spawn(casino_cls, loc, label=label)
                if table:
                    self.set_prop(table, ("game",), game)
                    continue
            self.spawn_mesh(loc, self.unreal.Vector(1.0, 1.0, 1.0), label, meshes[mesh_key], color=self.unreal.LinearColor(0.3, 0.3, 0.32, 1.0))

    def spawn_point_light(self, x, y, z, label, color, intensity):
        cls = getattr(self.unreal, "PointLight", None)
        if not cls:
            return None
        actor = self.find_label(label) or self.spawn(cls, self.unreal.Vector(x, y, z), label=label)
        if not actor:
            return None
        try:
            actor.set_actor_location(self.unreal.Vector(x, y, z), False, False)
        except Exception:
            pass
        comp = None
        try:
            comp = actor.get_component_by_class(self.unreal.PointLightComponent)
        except Exception:
            try:
                comp = actor.light_component
            except Exception:
                comp = None
        self.set_prop(comp, ("intensity",), float(intensity))
        self.set_prop(comp, ("light_color",), color)
        self.set_prop(comp, ("attenuation_radius",), 1600.0)
        self.set_prop(comp, ("cast_shadows",), False)
        return actor

    def build_cosmetics(self):
        cx, cy = COSMETICS
        z = self.ground_z(cx, cy)
        boutiques = (
            (0.0, 0.0, 1400.0, (480.0, 460.0, 420.0)),
            (2400.0, 1400.0, 1100.0, (420.0, 400.0, 360.0)),
            (-2200.0, 1200.0, 1000.0, (400.0, 380.0, 340.0)),
            (800.0, -2200.0, 960.0, (380.0, 340.0, 300.0)),
            (-1800.0, -1800.0, 900.0, (360.0, 320.0)),
            (2600.0, -800.0, 860.0, (340.0, 300.0)),
        )
        color = self.unreal.LinearColor(0.72, 0.62, 0.52, 1.0)
        trim = self.unreal.LinearColor(0.86, 0.78, 0.70, 1.0)
        for i, (ox, oy, radius, levels) in enumerate(boutiques):
            height_cursor = 0.0
            for li, level_h in enumerate(levels):
                self.cylinder(
                    cx + ox, cy + oy, z + height_cursor, radius - li * 40.0, level_h,
                    LABEL_PREFIX + "Cosmetic_%02d_L%d" % (i, li),
                    color if li % 2 == 0 else trim,
                )
                height_cursor += level_h
        # Fitting floor facing the ring road. Wide enough for a 50-player browse.
        self.spawn_mesh(
            self.unreal.Vector(cx + 2200.0, cy, z + 16.0),
            self.unreal.Vector(18.0, 14.0, 0.16),
            LABEL_PREFIX + "CosmeticFloor",
            color=trim,
        )
        for i, oy in enumerate((-600.0, -200.0, 200.0, 600.0)):
            self.spawn_mesh(
                self.unreal.Vector(cx + 2200.0, cy + oy, z + 90.0),
                self.unreal.Vector(1.0, 1.0, 1.0),
                LABEL_PREFIX + "CosmeticCase_%02d" % i,
                "/Game/Models/Props/SM_DisplayCase.SM_DisplayCase",
                color=trim,
            )
        self.spawn_label("COSMETICS", self.unreal.Vector(cx, cy, z + 1500.0), yaw=90.0, size=200.0)
        log("Cosmetics district placed")

    def build_quest_board(self):
        cx, cy = QUEST_BOARD
        z = self.ground_z(cx, cy)
        self.cylinder(cx, cy, z, 4200.0, 22.0, LABEL_PREFIX + "QuestPlaza", self.unreal.LinearColor(0.50, 0.48, 0.42, 1.0))
        # Large holographic board plus several Relay terminals so 50 players do not queue on one kiosk.
        self.spawn_mesh(
            self.unreal.Vector(cx, cy, z + 280.0),
            self.unreal.Vector(0.22, 12.0, 6.4),
            LABEL_PREFIX + "QuestHoloBoard",
            color=self.unreal.LinearColor(0.25, 0.75, 0.95, 1.0),
            shadows=False,
        )
        self.spawn_mesh(
            self.unreal.Vector(cx, cy, z + 40.0),
            self.unreal.Vector(2.6, 12.5, 0.4),
            LABEL_PREFIX + "QuestHoloBase",
            color=self.unreal.LinearColor(0.22, 0.24, 0.28, 1.0),
        )
        self.spawn_point_light(cx + 180.0, cy, z + 320.0, LABEL_PREFIX + "QuestHoloLight", self.unreal.LinearColor(0.35, 0.85, 1.0, 1.0), 12000.0)
        for i in range(6):
            ang = math.radians(-60.0 + i * 24.0)
            tx = cx + math.cos(ang) * 2200.0
            ty = cy + math.sin(ang) * 2200.0
            self.spawn_mesh(
                self.unreal.Vector(tx, ty, self.ground_z(tx, ty) + 110.0),
                self.unreal.Vector(0.7, 0.7, 2.2),
                LABEL_PREFIX + "RelayTerminal_%02d" % (i + 1),
                color=self.unreal.LinearColor(0.28, 0.62, 0.78, 1.0),
            )
            self.spawn_label("RELAY %d" % (i + 1), self.unreal.Vector(tx, ty, self.ground_z(tx, ty) + 260.0), yaw=180.0, size=70.0)
        self.spawn_mesh(self.unreal.Vector(cx - 480.0, cy - 360.0, z + 90.0), self.unreal.Vector(0.5, 0.5, 1.8), LABEL_PREFIX + "NPC_MiraQuill", color=self.unreal.LinearColor(0.72, 0.55, 0.38, 1.0))
        self.spawn_mesh(self.unreal.Vector(cx - 480.0, cy + 360.0, z + 90.0), self.unreal.Vector(0.5, 0.5, 1.8), LABEL_PREFIX + "NPC_OrrinBell", color=self.unreal.LinearColor(0.42, 0.50, 0.62, 1.0))
        self.spawn_label("RELAY QUEST", self.unreal.Vector(cx, cy, z + 820.0), yaw=180.0, size=200.0)
        log("Relay quest terminal plaza placed")

    def build_indoor_hangars(self):
        wall = self.unreal.LinearColor(0.38, 0.40, 0.43, 1.0)
        floor_c = self.unreal.LinearColor(0.28, 0.29, 0.30, 1.0)
        roof_c = self.unreal.LinearColor(0.32, 0.33, 0.35, 1.0)
        hx, hy, hz = INDOOR_HALF_X, INDOOR_HALF_Y, INDOOR_HEIGHT
        indoor = indoor_pads()
        roofs = rooftop_pads()
        for hall, cx, cy in indoor_halls():
            z = self.ground_z(cx, cy)
            prefix = LABEL_PREFIX + "Hall" + hall
            self.spawn_mesh(self.unreal.Vector(cx, cy, z + 12.0), self.unreal.Vector((hx * 2.0) / 100.0, (hy * 2.0) / 100.0, 0.24), prefix + "_Floor", color=floor_c)
            self.spawn_mesh(self.unreal.Vector(cx, cy + hy, z + hz * 0.5), self.unreal.Vector((hx * 2.0) / 100.0, 0.4, hz / 100.0), prefix + "_Wall_N", color=wall)
            self.spawn_mesh(self.unreal.Vector(cx, cy - hy, z + hz * 0.5), self.unreal.Vector((hx * 2.0) / 100.0, 0.4, hz / 100.0), prefix + "_Wall_S", color=wall)
            self.place_hangar_door_wall(cx - hx, cy, z, hy, prefix + "_Door_W", facing="west")
            self.place_hangar_door_wall(cx + hx, cy, z, hy, prefix + "_Door_E", facing="east")
            self.spawn_mesh(self.unreal.Vector(cx, cy, z + hz), self.unreal.Vector((hx * 2.0) / 100.0, (hy * 2.0) / 100.0, 0.28), prefix + "_Roof", color=roof_c)
            self.place_stairs(cx - hx + 400.0, cy - hy + 600.0, z, hz, prefix + "_Stairs")
            self.place_lift(cx + hx - 500.0, cy + hy - 700.0, z, hz, prefix + "_Lift")
            self.spawn_point_light(cx, cy, z + 1100.0, prefix + "_Light", self.unreal.LinearColor(1.0, 0.86, 0.62, 1.0), 22000.0)
            self.spawn_label("HANGAR " + hall, self.unreal.Vector(cx, cy, z + hz + 280.0), yaw=180.0, size=160.0)
        for pad in indoor:
            z = self.ground_z(pad["x"], pad["y"])
            color = self.unreal.LinearColor(0.75, 0.55, 0.18, 1.0) if pad["loan_skiff"] else self.unreal.LinearColor(0.55, 0.58, 0.62, 1.0)
            self.place_numbered_pad(pad["x"], pad["y"], z + 18.0, pad["id"], color)
        for pad in roofs:
            hall_z = self.ground_z(pad["x"], pad["y"])
            roof_z = hall_z + INDOOR_HEIGHT + 20.0
            self.place_numbered_pad(pad["x"], pad["y"], roof_z, pad["id"], self.unreal.LinearColor(0.42, 0.55, 0.48, 1.0))
        self.spawn_label("INDOOR HANGARS", self.unreal.Vector(INDOOR_HANGAR[0], INDOOR_HANGAR[1], self.ground_z(*INDOOR_HANGAR) + INDOOR_HEIGHT + 520.0), yaw=180.0, size=200.0)
        self.spawn_label("LOAN SKIFF I-01", self.unreal.Vector(INDOOR_HANGAR[0], INDOOR_HANGAR[1], self.ground_z(*INDOOR_HANGAR) + 260.0), yaw=180.0, size=90.0)
        counts = pad_counts()
        log("Indoor hangars: %d fly-in bays, %d rooftop pads. Loan Skiff I-01 at (%.0f, %.0f)" % (
            counts["indoor"], counts["rooftop"], INDOOR_HANGAR[0], INDOOR_HANGAR[1]
        ))

    def place_numbered_pad(self, x, y, z, pad_id, color):
        self.place_pad(x, y, z, PAD_RADIUS_CM, LABEL_PREFIX + "Pad_" + pad_id, color)
        self.spawn_label(pad_id, self.unreal.Vector(x, y, z + 80.0), yaw=0.0, size=80.0)

    def place_stairs(self, x, y, z, height, prefix):
        steps = 10
        rise = height / float(steps)
        tread = 80.0
        color = self.unreal.LinearColor(0.45, 0.46, 0.48, 1.0)
        for i in range(steps):
            self.spawn_mesh(
                self.unreal.Vector(x + i * tread, y, z + rise * (i + 0.5)),
                self.unreal.Vector(0.9, 2.2, rise / 100.0),
                prefix + "_%02d" % i,
                color=color,
            )

    def place_lift(self, x, y, z, height, prefix):
        self.cylinder(x, y, z, 180.0, height, prefix + "_Shaft", self.unreal.LinearColor(0.25, 0.28, 0.32, 1.0))
        self.spawn_mesh(
            self.unreal.Vector(x, y, z + 40.0),
            self.unreal.Vector(2.4, 2.4, 0.2),
            prefix + "_Cab",
            color=self.unreal.LinearColor(0.55, 0.58, 0.62, 1.0),
        )
        self.spawn_label("LIFT", self.unreal.Vector(x, y, z + height + 80.0), yaw=0.0, size=70.0)

    def place_hangar_door_wall(self, x, cy, z, half_y, prefix, facing):
        wall = self.unreal.LinearColor(0.38, 0.40, 0.43, 1.0)
        door_half = DOOR_WIDTH * 0.5
        side = max(200.0, half_y - door_half)
        # Side jambs.
        self.spawn_mesh(
            self.unreal.Vector(x, cy + door_half + side * 0.5, z + INDOOR_HEIGHT * 0.5),
            self.unreal.Vector(0.4, side / 100.0, INDOOR_HEIGHT / 100.0),
            prefix + "_JambL",
            color=wall,
        )
        self.spawn_mesh(
            self.unreal.Vector(x, cy - door_half - side * 0.5, z + INDOOR_HEIGHT * 0.5),
            self.unreal.Vector(0.4, side / 100.0, INDOOR_HEIGHT / 100.0),
            prefix + "_JambR",
            color=wall,
        )
        # Header above the big door.
        header_h = max(120.0, INDOOR_HEIGHT - DOOR_HEIGHT)
        self.spawn_mesh(
            self.unreal.Vector(x, cy, z + DOOR_HEIGHT + header_h * 0.5),
            self.unreal.Vector(0.4, DOOR_WIDTH / 100.0, header_h / 100.0),
            prefix + "_Header",
            color=wall,
        )
        # Door leaves parked open beside the mouth so ships can fly in.
        leaf_y = door_half + 80.0
        self.spawn_mesh(
            self.unreal.Vector(x + (-80.0 if facing == "west" else 80.0), cy + leaf_y, z + DOOR_HEIGHT * 0.5),
            self.unreal.Vector(0.18, 1.2, DOOR_HEIGHT / 100.0),
            prefix + "_LeafL",
            color=self.unreal.LinearColor(0.55, 0.42, 0.22, 1.0),
        )
        self.spawn_mesh(
            self.unreal.Vector(x + (-80.0 if facing == "west" else 80.0), cy - leaf_y, z + DOOR_HEIGHT * 0.5),
            self.unreal.Vector(0.18, 1.2, DOOR_HEIGHT / 100.0),
            prefix + "_LeafR",
            color=self.unreal.LinearColor(0.55, 0.42, 0.22, 1.0),
        )

    def place_pad(self, x, y, z, radius, label, color):
        self.cylinder(x, y, z, radius, 16.0, label, color)
        self.cylinder(x, y, z + 16.0, radius * 0.18, 8.0, label + "_Mark", self.unreal.LinearColor(0.9, 0.9, 0.85, 1.0))

    def build_outdoor_hangars(self):
        cx, cy = OUTDOOR_HANGARS
        z = self.ground_z(cx, cy)
        apron = self.unreal.LinearColor(0.34, 0.35, 0.36, 1.0)
        self.spawn_mesh(
            self.unreal.Vector(cx, cy, z + 10.0),
            self.unreal.Vector(240.0, 160.0, 0.18),
            LABEL_PREFIX + "OutdoorApron",
            color=apron,
        )
        for pad in outdoor_pads():
            pz = self.ground_z(pad["x"], pad["y"])
            self.place_numbered_pad(pad["x"], pad["y"], pz + 16.0, pad["id"], self.unreal.LinearColor(0.48, 0.50, 0.54, 1.0))
            self.place_open_bay(pad["x"], pad["y"], pz, pad["id"])
            self.spawn_point_light(pad["x"], pad["y"], pz + 80.0, LABEL_PREFIX + "OutdoorPadLight_" + pad["id"], self.unreal.LinearColor(0.55, 0.85, 1.0, 1.0), 6000.0)
        self.spawn_label("OUTDOOR HANGARS", self.unreal.Vector(cx, cy, z + 640.0), yaw=140.0, size=200.0)
        log("Outdoor hangars: %d open pads on the south-east waterfront" % len(outdoor_pads()))

    def place_open_bay(self, x, y, z, name):
        # Open-air bay: four posts and a light canopy. No walls, no doors.
        # Posts sit outside the 20 m Holdfast pad so the hull stays clear.
        post = self.unreal.LinearColor(0.40, 0.41, 0.43, 1.0)
        canopy = self.unreal.LinearColor(0.30, 0.32, 0.34, 1.0)
        offsets = ((-1200.0, -1200.0), (1200.0, -1200.0), (-1200.0, 1200.0), (1200.0, 1200.0))
        for i, (ox, oy) in enumerate(offsets):
            self.spawn_mesh(
                self.unreal.Vector(x + ox, y + oy, z + 280.0),
                self.unreal.Vector(0.35, 0.35, 5.6),
                LABEL_PREFIX + "OutdoorBay_%s_Post%d" % (name, i),
                color=post,
            )
        self.spawn_mesh(
            self.unreal.Vector(x, y, z + 580.0),
            self.unreal.Vector(26.0, 26.0, 0.16),
            LABEL_PREFIX + "OutdoorBay_%s_Canopy" % name,
            color=canopy,
            shadows=True,
        )

    def build_paths_and_greenery(self):
        # Shore path linking indoor hangars, outdoor hangars, and the plaza ring.
        shore = []
        for i in range(16):
            t = i / 15.0
            ang = lerp(-0.15, -1.15, t)
            r = island_radius_at(ang) - 2800.0
            shore.append((math.cos(ang) * r, math.sin(ang) * r))
        self.segment_road("ShorePath", shore, False, PATH_WIDTH)
        grass = self.unreal.LinearColor(0.28, 0.42, 0.22, 1.0)
        patches = (
            (-20000.0, 2000.0, 1100.0),
            (-8000.0, 4000.0, 1000.0),
            (-20000.0, -8000.0, 1000.0),
            (-6000.0, 2000.0, 900.0),
            (-14000.0, 8000.0, 900.0),
            (8000.0, -10000.0, 900.0),
        )
        for i, (x, y, radius) in enumerate(patches):
            self.cylinder(x, y, self.ground_z(x, y), radius, 10.0, LABEL_PREFIX + "Grass_%02d" % i, grass)
        log("Paths and greenery placed")

    def scatter_rocks_and_trees(self):
        if self.try_pcg_volumes():
            log("PCG volumes placed; also scattering instanced greybox rocks and trees")
        self.scatter_instances()

    def try_pcg_volumes(self):
        pcg_cls = getattr(self.unreal, "PCGVolume", None)
        if not pcg_cls:
            warn("PCGVolume class missing. Enable the PCG plugin for later graph assignment.")
            return False
        volumes = (
            (LABEL_PREFIX + "PCG_CoastRocks", self.unreal.Vector(0.0, 0.0, 200.0), self.unreal.Vector(70.0, 70.0, 12.0)),
            (LABEL_PREFIX + "PCG_IslandTrees", self.unreal.Vector(-2000.0, 2000.0, 300.0), self.unreal.Vector(40.0, 40.0, 14.0)),
        )
        placed = False
        for label, loc, scale in volumes:
            volume = self.find_label(label) or self.spawn(pcg_cls, loc, label=label)
            if volume:
                try:
                    volume.set_actor_scale3d(scale)
                except Exception:
                    pass
                placed = True
        if placed:
            log("PCG volumes placed. Assign graphs in the editor if they are empty.")
        return placed

    def scatter_instances(self):
        rock_mesh = "/Engine/BasicShapes/Sphere.Sphere"
        tree_mesh = "/Engine/BasicShapes/Cone.Cone"
        trunk_mesh = "/Engine/BasicShapes/Cylinder.Cylinder"
        rock_color = self.unreal.LinearColor(0.38, 0.36, 0.34, 1.0)
        leaf_color = self.unreal.LinearColor(0.18, 0.36, 0.16, 1.0)
        trunk_color = self.unreal.LinearColor(0.28, 0.20, 0.12, 1.0)
        rocks = 0
        trees = 0
        for i in range(70):
            ang = (i * 2.399) + 0.3
            coast = island_radius_at(ang)
            r = coast - 600.0 - (i % 5) * 280.0
            x = math.cos(ang) * r
            y = math.sin(ang) * r
            if self.near_built(x, y):
                continue
            z = self.ground_z(x, y)
            if z < 20.0:
                continue
            s = 1.4 + (i % 4) * 0.45
            self.spawn_mesh(
                self.unreal.Vector(x, y, z + s * 40.0),
                self.unreal.Vector(s, s * 0.8, s * 0.7),
                LABEL_PREFIX + "Rock_%02d" % i,
                rock_mesh,
                color=rock_color,
                shadows=False,
            )
            rocks += 1
        for i in range(48):
            ang = i * 2.513 + 1.1
            r = 9000.0 + (i % 7) * 2200.0
            x = math.cos(ang) * r
            y = math.sin(ang) * r
            if math.hypot(x, y) > island_radius_at(ang) - 3500.0:
                continue
            if self.near_built(x, y):
                continue
            z = self.ground_z(x, y)
            self.spawn_mesh(
                self.unreal.Vector(x, y, z + 140.0),
                self.unreal.Vector(0.35, 0.35, 2.8),
                LABEL_PREFIX + "TreeTrunk_%02d" % i,
                trunk_mesh,
                color=trunk_color,
                shadows=False,
            )
            self.spawn_mesh(
                self.unreal.Vector(x, y, z + 420.0),
                self.unreal.Vector(2.2, 2.2, 3.4),
                LABEL_PREFIX + "TreeCrown_%02d" % i,
                tree_mesh,
                color=leaf_color,
                shadows=False,
            )
            trees += 1
        log("Scattered %d rocks and %d trees" % (rocks, trees))

    def near_built(self, x, y):
        sites = (
            (PLAZA, PLAZA_RADIUS + RING_RADIUS + RING_WIDTH),
            (NEON_WAKE, 7000.0),
            (COSMETICS, 6400.0),
            (QUEST_BOARD, 5000.0),
            (INDOOR_HANGAR, 14000.0),
            ((14000.0, -2200.0), 14000.0),
            ((2400.0, 16000.0), 14000.0),
            ((14000.0, 16000.0), 14000.0),
            (OUTDOOR_HANGARS, 15000.0),
        )
        for (sx, sy), radius in sites:
            if math.hypot(x - sx, y - sy) < radius:
                return True
        return False

    def place_markers(self):
        marker_cls = None
        try:
            marker_cls = self.unreal.load_class(None, "/Script/SkyburnProtocol.WorldSiteMarker")
        except Exception:
            marker_cls = None
        sites = (
            ("Haven_PlazaMarket", PLAZA, "Generic"),
            ("Haven_Casino", NEON_WAKE, "Casino"),
            ("Haven_CosmeticsShop", COSMETICS, "CosmeticsShop"),
            ("Haven_QuestBoard", QUEST_BOARD, "QuestNpc"),
            ("Haven_Quest_MiraQuill", (QUEST_BOARD[0] - 280.0, QUEST_BOARD[1] - 220.0), "QuestNpc"),
            ("Haven_Quest_OrrinBell", (QUEST_BOARD[0] - 280.0, QUEST_BOARD[1] + 220.0), "QuestNpc"),
            ("Haven_Hangar", INDOOR_HANGAR, "Hangar"),
            ("Haven_IndoorHangars", INDOOR_HANGAR, "Hangar"),
            ("Haven_LoanSkiffPad", INDOOR_HANGAR, "LandingPad"),
            ("Haven_OutdoorHangars", OUTDOOR_HANGARS, "Hangar"),
        )
        extra = []
        for pad in all_landing_pads():
            extra.append(("Haven_Pad_" + pad["id"], (pad["x"], pad["y"]), "LandingPad"))
        sites = sites + tuple(extra)
        for marker_id, (x, y), _kind in sites:
            z = self.ground_z(x, y) + 40.0
            loc = self.unreal.Vector(x, y, z)
            label = LABEL_PREFIX + "Marker_" + marker_id
            if marker_cls:
                actor = self.find_label(label) or self.spawn(marker_cls, loc, label=label)
                if actor:
                    try:
                        actor.set_actor_location(loc, False, False)
                        actor.set_actor_scale3d(self.unreal.Vector(0.35, 0.35, 0.2))
                    except Exception:
                        pass
                    self.set_prop(actor, ("marker_id",), marker_id)
                    try:
                        actor.set_actor_hidden_in_game(True)
                        actor.set_actor_enable_collision(False)
                    except Exception:
                        pass
                    continue
            self.spawn_mesh(loc, self.unreal.Vector(0.3, 0.3, 0.2), label, collision=False, shadows=False)
        log("World site markers placed")

    def place_player_start(self):
        starts = [a for a in self.all_actors() if a and isinstance(a, self.unreal.PlayerStart)]
        x, y = PLAYER_START
        z = self.ground_z(x, y) + 110.0
        loc = self.unreal.Vector(x, y, z)
        # Face the Loan Skiff pad to the east.
        rot = self.rotator(0.0, 0.0, 0.0)
        keep = starts[0] if starts else self.spawn(self.unreal.PlayerStart, loc, rot, LABEL_PREFIX + "PlayerStart")
        for extra in starts[1:]:
            self.destroy(extra)
        if not keep:
            warn("Could not place PlayerStart")
            return
        try:
            keep.set_actor_label(LABEL_PREFIX + "PlayerStart")
            keep.set_actor_location(loc, False, False)
            keep.set_actor_rotation(rot, False)
        except Exception:
            pass
        log("PlayerStart in the indoor hangar at (%.0f, %.0f, %.0f)" % (x, y, z))

    def place_world_layout(self):
        layout_cls = None
        atmos_cls = None
        try:
            layout_cls = self.unreal.load_class(None, "/Script/SkyburnProtocol.WorldLayoutActor")
        except Exception:
            layout_cls = None
        try:
            atmos_cls = self.unreal.load_class(None, "/Script/SkyburnProtocol.AtmosphereBoundaryVolume")
        except Exception:
            atmos_cls = None
        if layout_cls:
            actor = None
            for existing in self.all_actors():
                try:
                    if existing and isinstance(existing, layout_cls):
                        actor = existing
                        break
                except Exception:
                    continue
            if not actor:
                actor = self.spawn(layout_cls, self.unreal.Vector(0.0, 0.0, 0.0), label=LABEL_PREFIX + "WorldLayout")
            if actor:
                self.set_prop(actor, ("planet",), 0)
                self.set_prop(actor, ("authored_map", "b_authored_map"), True)
                log("WorldLayoutActor marked authored so runtime greybox does not rebuild old Haven")
        else:
            warn("WorldLayoutActor class not loaded. Compile SkyburnProtocolEditor, then rerun.")
        if atmos_cls:
            actor = None
            for existing in self.all_actors():
                try:
                    if existing and isinstance(existing, atmos_cls):
                        actor = existing
                        break
                except Exception:
                    continue
            if not actor:
                actor = self.spawn(atmos_cls, self.unreal.Vector(0.0, 0.0, 0.0), label=LABEL_PREFIX + "Atmosphere")
            if actor:
                self.set_prop(actor, ("planet",), 0)
                self.set_prop(actor, ("atmosphere_radius_cm",), 42000.0)
                self.set_prop(actor, ("atmosphere_ceiling_cm",), 12400.0)
                self.set_prop(actor, ("leave_margin_cm",), 5700.0)
        # GameMode override if the class is loaded.
        try:
            world = self.editor_world()
            settings = world.get_world_settings() if world else None
            gm = self.unreal.load_class(None, "/Script/SkyburnProtocol.HavenGameMode")
            if settings and gm:
                self.set_prop(settings, ("default_game_mode",), gm)
        except Exception as exc:
            warn("Could not set HavenGameMode on the new map: %s" % exc)

    def capture_satellite_map(self, paths):
        unreal = self.unreal
        world = self.editor_world()
        export_dir = os.path.dirname(paths["preview"])
        os.makedirs(export_dir, exist_ok=True)
        capture_cls = getattr(unreal, "SceneCapture2D", None)
        if not world or not capture_cls:
            warn("SceneCapture2D unavailable; keeping the height preview as the satellite map")
            return
        rt = None
        try:
            rt = unreal.RenderingLibrary.create_render_target2d(
                world, CAPTURE_SIZE, CAPTURE_SIZE, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB
            )
        except Exception:
            try:
                rt = unreal.RenderingLibrary.create_render_target2d(
                    world, CAPTURE_SIZE, CAPTURE_SIZE, unreal.TextureRenderTargetFormat.RTF_RGBA8
                )
            except Exception as exc:
                warn("Could not create capture render target: %s" % exc)
                return
        cam_loc = unreal.Vector(0.0, 0.0, 48000.0)
        cam_rot = self.rotator(-90.0, -90.0, 0.0)  # look down, north up
        cap = self.find_label(LABEL_PREFIX + "MapCapture") or self.spawn(capture_cls, cam_loc, cam_rot, LABEL_PREFIX + "MapCapture")
        if not cap:
            warn("Could not spawn SceneCapture2D")
            return
        try:
            cap.set_actor_location(cam_loc, False, False)
            cap.set_actor_rotation(cam_rot, False)
        except Exception:
            pass
        comp = None
        try:
            comp = cap.capture_component2d
        except Exception:
            try:
                comp = cap.get_component_by_class(unreal.SceneCaptureComponent2D)
            except Exception:
                comp = None
        if not comp:
            warn("SceneCaptureComponent2D missing")
            return
        self.set_prop(comp, ("texture_target",), rt)
        self.set_prop(comp, ("projection_type",), unreal.CameraProjectionMode.ORTHOGRAPHIC)
        self.set_prop(comp, ("ortho_width",), CAPTURE_ORTHO_WIDTH)
        self.set_prop(comp, ("capture_every_frame", "b_capture_every_frame"), False)
        self.set_prop(comp, ("capture_on_movement", "b_capture_on_movement"), False)
        try:
            comp.capture_source = unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR
        except Exception:
            self.set_prop(comp, ("capture_source",), getattr(unreal.SceneCaptureSource, "SCS_FINAL_COLOR_LDR", None))
        try:
            comp.capture_scene()
        except Exception as exc:
            warn("capture_scene failed: %s" % exc)
        exported = False
        try:
            unreal.RenderingLibrary.export_render_target(world, rt, export_dir, "T_HavenIsland_Map.png")
            exported = os.path.isfile(paths["preview"])
        except Exception as exc:
            warn("export_render_target failed: %s" % exc)
        if exported:
            log("Wrote satellite map " + paths["preview"])
            self.import_map_texture(paths["preview"])
        else:
            warn("SceneCapture export did not write a file; height preview remains at " + paths["preview"])
        # Keep the capture actor in the level so the map can be recaptured later.
        try:
            cap.set_actor_hidden_in_game(True)
        except Exception:
            pass

    def import_map_texture(self, png_path):
        if not os.path.isfile(png_path):
            return
        try:
            task = self.unreal.AssetImportTask()
            task.filename = png_path
            task.destination_path = "/Game/Planets/HavenIsland"
            task.destination_name = "T_HavenIsland_Map"
            task.automated = True
            task.save = True
            task.replace_existing = True
            self.unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            log("Imported /Game/Planets/HavenIsland/T_HavenIsland_Map")
        except Exception as exc:
            warn("Map texture import skipped: %s" % exc)

    def save_all(self):
        try:
            self.level_sub().save_current_level()
        except Exception:
            try:
                self.unreal.EditorLevelLibrary.save_current_level()
            except Exception as exc:
                warn("Could not save level: %s" % exc)
        try:
            self.unreal.EditorAssetLibrary.save_directory("/Game/Maps")
        except Exception:
            pass
        log("Saved " + MAP_ASSET)


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if "--layout-only" in argv or "--heightmap-only" in argv:
        counts = pad_counts()
        log("Pads indoor=%d outdoor=%d rooftop=%d total=%d" % (
            counts["indoor"], counts["outdoor"], counts["rooftop"], counts["total"]
        ))
        log("Loan Skiff I-01 at (%.0f, %.0f)" % INDOOR_HANGAR)
        log("Island diameter %.0f m" % (ISLAND_RADIUS_CM * 2.0 / 100.0))
        if "--heightmap-only" in argv:
            generate_heightmaps()
        return 0
    try:
        import unreal  # noqa: F401
    except ImportError:
        log("unreal module not found; writing heightmaps only")
        generate_heightmaps()
        return 0
    run_unreal()
    return 0


if __name__ == "__main__":
    main()
