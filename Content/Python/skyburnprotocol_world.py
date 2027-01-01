# World team helper. Run after skyburnprotocol_bootstrap.py.
# Tools > Execute Python Script > Content/Python/skyburnprotocol_world.py
#
# Builds Haven, Homestead, and Ashwake:
#   landscape from Content/Planets/*/HM_*.r16 when the editor API allows it
#   otherwise a height-sampled greybox terrain
#   Water river on Ashwake, PCG scatter volumes, district blockout
#   Sky Atmosphere + Volumetric Clouds, atmosphere boundary volume
#
# Idempotent: existing World actors are left in place.

import os
import struct
import sys

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

import skyburnprotocol_playsetup


MAPS = (
    ("L_Haven", "Haven", False),
    ("L_Homestead", "Homestead", True),
    ("L_Ashwake", "Ashwake", True),
)

PLANET_ENUM = {
    "Haven": 0,
    "Homestead": 1,
    "Ashwake": 2,
}

SPECS = {
    "Haven": {
        "half_extent": 25200.0,
        "radius": 21000.0,
        "ceiling": 12400.0,
        "margin": 5700.0,
        "start": unreal.Vector(0.0, -2200.0, 220.0),
        "scale_xy": 100.0,
        "scale_z": 80.0,
    },
    "Homestead": {
        "half_extent": 50400.0,
        "radius": 42000.0,
        "ceiling": 24800.0,
        "margin": 11400.0,
        "start": unreal.Vector(0.0, -6200.0, 240.0),
        "scale_xy": 200.0,
        "scale_z": 120.0,
    },
    "Ashwake": {
        "half_extent": 100800.0,
        "radius": 86000.0,
        "ceiling": 50800.0,
        "margin": 23400.0,
        "start": unreal.Vector(0.0, 4200.0, 260.0),
        "scale_xy": 400.0,
        "scale_z": 180.0,
    },
}

HOMESTEAD_PLOTS = (
    ("plot-local-1", "Amber Meadow", 90, 1600.0, unreal.Vector(0.0, 0.0, 20.0), 18.0),
    ("plot-shore", "Glass Shore", 75, 1100.0, unreal.Vector(4200.0, 1800.0, 12.0), 10.0),
    ("plot-ridge", "Wind Ridge", 125, 2200.0, unreal.Vector(-4800.0, -2800.0, 420.0), 40.0),
    ("plot-cross", "Crosswind Flat", 110, 1600.0, unreal.Vector(3600.0, -3200.0, 40.0), 22.0),
    ("plot-cove", "Quiet Cove", 80, 1100.0, unreal.Vector(-3800.0, 3600.0, 8.0), 8.0),
)

ASHWAKE_RIVER = (
    unreal.Vector(0.0, 8600.0, 280.0),
    unreal.Vector(200.0, 5200.0, 80.0),
    unreal.Vector(400.0, 1800.0, 10.0),
    unreal.Vector(-200.0, -1800.0, -10.0),
    unreal.Vector(200.0, -5200.0, -20.0),
    unreal.Vector(0.0, -8200.0, -10.0),
)


def log(msg):
    unreal.log("[Skyburn Protocol World] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol World] " + msg)


def project_content_dir():
    return unreal.Paths.project_content_dir()


def actor_subsystem():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def level_subsystem():
    return unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def load_class(path):
    try:
        return unreal.load_class(None, path)
    except Exception:
        return None


def all_actors():
    return actor_subsystem().get_all_level_actors()


def find_actors_of_class(cls):
    if not cls:
        return []
    found = []
    for actor in all_actors():
        if not actor:
            continue
        try:
            if isinstance(actor, cls) or actor.get_class() == cls:
                found.append(actor)
        except Exception:
            if actor.get_class() == cls:
                found.append(actor)
    return found


def find_by_label(label):
    for actor in all_actors():
        if actor and actor.get_actor_label() == label:
            return actor
    return None


def set_prop(obj, names, value):
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return True
        except Exception:
            continue
    return False


def spawn_class(cls, location, rotation=None, label=None):
    if not cls:
        return None
    if rotation is None:
        rotation = unreal.Rotator(0.0, 0.0, 0.0)
    actor = actor_subsystem().spawn_actor_from_class(cls, location, rotation)
    if actor and label:
        actor.set_actor_label(label)
    return actor


def spawn_mesh(location, scale, label, mesh_path="/Engine/BasicShapes/Cube.Cube"):
    existing = find_by_label(label)
    if existing:
        existing.set_actor_location(location, False, False)
        return existing
    actor = spawn_class(unreal.StaticMeshActor, location, label=label)
    if not actor:
        return None
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    comp = actor.static_mesh_component
    if mesh and comp:
        comp.set_static_mesh(mesh)
        actor.set_actor_scale3d(scale)
        comp.set_mobility(unreal.ComponentMobility.STATIC)
    return actor


def ensure_maps():
    if not unreal.EditorAssetLibrary.does_directory_exist("/Game/Maps"):
        unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_editor = level_subsystem()
    for name, _planet, partitioned in MAPS:
        asset = "/Game/Maps/" + name
        if unreal.EditorAssetLibrary.does_asset_exist(asset):
            log(name + " already exists")
            continue
        ok = level_editor.new_level(asset, partitioned)
        log(("Created " if ok else "Failed to create ") + name)
        if ok:
            level_editor.save_current_level()


def open_map(name):
    asset = "/Game/Maps/" + name
    if not unreal.EditorAssetLibrary.does_asset_exist(asset):
        warn("Missing map " + asset)
        return False
    return level_subsystem().load_level(asset)


def read_r16(planet):
    path = os.path.join(project_content_dir(), "Planets", planet, "HM_" + planet + ".r16")
    if not os.path.isfile(path):
        warn("Heightmap missing: " + path + " — run Content/World/generate_heightmaps.py")
        return None
    with open(path, "rb") as handle:
        data = handle.read()
    count = len(data) // 2
    side = int(count ** 0.5)
    if side * side != count:
        warn("Heightmap is not square: " + path)
        return None
    samples = struct.unpack("<" + ("H" * count), data)
    return side, samples


def sample_height(height, u, v, scale_z):
    if not height:
        return 0.0
    side, samples = height
    x = max(0, min(side - 1, int(u * (side - 1))))
    y = max(0, min(side - 1, int(v * (side - 1))))
    value = samples[y * side + x]
    return ((value - 32768) / 512.0) * (scale_z / 100.0) * 100.0


def landscape_has_components(actor):
    try:
        comps = actor.get_components_by_class(unreal.LandscapeComponent)
        return bool(comps)
    except Exception:
        return False


def try_import_landscape(planet, spec, height):
    landscape_cls = getattr(unreal, "Landscape", None)
    existing = find_actors_of_class(landscape_cls)
    for actor in existing:
        if landscape_has_components(actor):
            log(planet + " landscape already present")
            return True
        warn("Ignoring empty landscape actor on " + planet)

    png = os.path.join(project_content_dir(), "Planets", planet, "HM_" + planet + ".png")
    r16 = os.path.join(project_content_dir(), "Planets", planet, "HM_" + planet + ".r16")
    import_path = r16 if os.path.isfile(r16) else png

    # Do not spawn an empty Landscape actor. An empty landscape hides the greybox
    # and can bury the PlayerStart. Import remains a manual Landscape Mode step.
    log("Landscape import file: " + import_path)
    log("Manual: Landscape Mode > Import from File > " + import_path + " (505x505, 16-bit)")
    return False


def build_fallback_terrain(planet, spec, height):
    # Replace the stepped tile grid with one outer ground mesh. The hub plaza is authored separately.
    for actor in list(all_actors()):
        if actor and actor.get_actor_label().startswith("TerrainFallback_"):
            actor_subsystem().destroy_actor(actor)
    if find_by_label("TerrainOuter_" + planet):
        return
    half = spec["half_extent"]
    spawn_mesh(unreal.Vector(0.0, 0.0, -80.0), unreal.Vector((half * 2.0) / 100.0, (half * 2.0) / 100.0, 0.4), "TerrainOuter_" + planet)
    log(planet + " outer ground placed as one mesh")
    return
    tiles = 12
    half = spec["half_extent"]
    tile = (half * 2.0) / tiles
    for iy in range(tiles):
        for ix in range(tiles):
            u = (ix + 0.5) / tiles
            v = (iy + 0.5) / tiles
            z = sample_height(height, u, v, spec["scale_z"])
            x = -half + (ix + 0.5) * tile
            y = -half + (iy + 0.5) * tile
            scale = unreal.Vector(tile / 100.0, tile / 100.0, 1.4)
            spawn_mesh(unreal.Vector(x, y, z - 70.0), scale, "TerrainFallback_%02d_%02d" % (ix, iy))
    log(planet + " fallback terrain tiles placed from heightmap")


def spawn_sky(planet):
    skyburnprotocol_playsetup.ensure_playable_map(planet)
    cloud_cls = getattr(unreal, "VolumetricCloud", None)
    if cloud_cls and not find_actors_of_class(cloud_cls):
        spawn_class(cloud_cls, unreal.Vector(0.0, 0.0, 0.0), label="VolumetricCloud_" + planet)
    elif not cloud_cls:
        warn("VolumetricCloud class missing. Place a Volumetric Cloud actor by hand.")


def spawn_atmosphere_volume(planet, spec):
    cls = load_class("/Script/SkyburnProtocol.AtmosphereBoundaryVolume")
    if not cls:
        warn("AtmosphereBoundaryVolume class not loaded. Compile SkyburnProtocolEditor, then rerun.")
        return
    existing = find_actors_of_class(cls)
    actor = existing[0] if existing else spawn_class(cls, unreal.Vector(0.0, 0.0, 0.0), label="Atmosphere_" + planet)
    if not actor:
        return
    set_prop(actor, ("planet",), PLANET_ENUM[planet])
    set_prop(actor, ("atmosphere_radius_cm",), spec["radius"])
    set_prop(actor, ("atmosphere_ceiling_cm",), spec["ceiling"])
    set_prop(actor, ("leave_margin_cm",), spec["margin"])


def spawn_layout_actor(planet):
    cls = load_class("/Script/SkyburnProtocol.WorldLayoutActor")
    if not cls:
        warn("WorldLayoutActor class not loaded. Compile SkyburnProtocolEditor, then rerun.")
        return None
    existing = find_actors_of_class(cls)
    actor = existing[0] if existing else spawn_class(cls, unreal.Vector(0.0, 0.0, 0.0), label="WorldLayout_" + planet)
    if actor:
        set_prop(actor, ("planet",), PLANET_ENUM[planet])
        set_prop(actor, ("authored_map", "b_authored_map"), True)
    return actor


def spawn_player_start(spec, planet):
    skyburnprotocol_playsetup.ensure_player_start(planet)


def spawn_pcg_volumes(planet, spec):
    pcg_cls = getattr(unreal, "PCGVolume", None)
    if not pcg_cls:
        warn("PCGVolume class missing. Enable the PCG plugin.")
        return
    labels = {
        "Ashwake": (
            ("PCG_Ashwake_Scrub", unreal.Vector(0.0, 2000.0, 200.0), unreal.Vector(80.0, 80.0, 20.0)),
            ("PCG_Ashwake_Rocks", unreal.Vector(-6000.0, 800.0, 300.0), unreal.Vector(40.0, 50.0, 20.0)),
            ("PCG_Ashwake_DockWeeds", unreal.Vector(0.0, -7800.0, 120.0), unreal.Vector(50.0, 24.0, 12.0)),
        ),
        "Homestead": (
            ("PCG_Homestead_Grass", unreal.Vector(0.0, 0.0, 80.0), unreal.Vector(90.0, 90.0, 16.0)),
        ),
        "Haven": (
            ("PCG_Haven_Planters", unreal.Vector(0.0, -400.0, 80.0), unreal.Vector(30.0, 30.0, 10.0)),
        ),
    }
    for label, loc, scale in labels.get(planet, ()):
        if find_by_label(label):
            continue
        volume = spawn_class(pcg_cls, loc, label=label)
        if volume:
            volume.set_actor_scale3d(scale)
    log(planet + " PCG volumes placed. Assign graphs in the editor if they are empty.")


def spawn_water_river():
    river_cls = getattr(unreal, "WaterBodyRiver", None)
    if not river_cls:
        warn("WaterBodyRiver missing. Enable the Water plugin, then add a river by hand.")
        for i, point in enumerate(ASHWAKE_RIVER):
            spawn_mesh(point, unreal.Vector(10.0, 18.0, 0.12), "RiverFallback_%02d" % i)
        return
    if find_by_label("Ashwake_River") or find_actors_of_class(river_cls):
        log("Ashwake river already present")
        return
    river = spawn_class(river_cls, ASHWAKE_RIVER[0], label="Ashwake_River")
    if not river:
        return
    spline = None
    try:
        spline = river.get_component_by_class(unreal.WaterSplineComponent)
    except Exception:
        spline = None
    if spline is None:
        try:
            spline = river.get_component_by_class(unreal.SplineComponent)
        except Exception:
            spline = None
    if spline:
        try:
            spline.clear_spline_points(False)
            for point in ASHWAKE_RIVER:
                spline.add_spline_point(point, unreal.SplineCoordinateSpace.WORLD, False)
            spline.update_spline()
        except Exception as exc:
            warn("Could not author river spline automatically: " + str(exc))
    log("Ashwake WaterBodyRiver placed. Tune width and carve the landscape banks.")


def spawn_marker(label, location, scale):
    cls = load_class("/Script/SkyburnProtocol.WorldSiteMarker")
    if cls:
        existing = find_by_label(label)
        if existing:
            existing.set_actor_location(location, False, False)
            existing.set_actor_scale3d(scale)
            return existing
        actor = spawn_class(cls, location, label=label)
        if actor:
            actor.set_actor_scale3d(scale)
            set_prop(actor, ("marker_id",), label)
        return actor
    return spawn_mesh(location, scale, label)


def build_haven_districts():
    spawn_marker("Haven_LandingPad_A", unreal.Vector(1600.0, -2800.0, 20.0), unreal.Vector(8.0, 8.0, 0.25))
    spawn_marker("Haven_LandingPad_B", unreal.Vector(1600.0, -1600.0, 20.0), unreal.Vector(8.0, 8.0, 0.25))
    spawn_marker("Haven_Hangar", unreal.Vector(2400.0, -2200.0, 20.0), unreal.Vector(12.0, 10.0, 0.2))
    spawn_mesh(unreal.Vector(2400.0, -2780.0, 218.0), unreal.Vector(16.0, 0.4, 4.36), "Haven_HangarWall_L")
    spawn_mesh(unreal.Vector(2400.0, -1620.0, 218.0), unreal.Vector(16.0, 0.4, 4.36), "Haven_HangarWall_R")
    spawn_marker("Haven_Casino", unreal.Vector(2800.0, -600.0, 40.0), unreal.Vector(12.0, 10.0, 0.2))
    spawn_mesh(unreal.Vector(2800.0, -600.0, 460.0), unreal.Vector(12.0, 10.0, 0.25), "Haven_CasinoRoof")
    spawn_mesh(unreal.Vector(2800.0, -100.0, 220.0), unreal.Vector(12.0, 0.4, 4.4), "Haven_CasinoWall_L")
    spawn_mesh(unreal.Vector(2800.0, -1100.0, 220.0), unreal.Vector(12.0, 0.4, 4.4), "Haven_CasinoWall_R")
    spawn_mesh(unreal.Vector(3400.0, -600.0, 220.0), unreal.Vector(0.4, 10.0, 4.4), "Haven_CasinoWall_Back")
    spawn_mesh(unreal.Vector(2200.0, -200.0, 220.0), unreal.Vector(0.4, 3.0, 4.4), "Haven_CasinoWall_FrontL")
    spawn_mesh(unreal.Vector(2200.0, -1000.0, 220.0), unreal.Vector(0.4, 3.0, 4.4), "Haven_CasinoWall_FrontR")
    spawn_marker("Haven_CosmeticsShop", unreal.Vector(2200.0, -3600.0, 90.0), unreal.Vector(6.0, 5.0, 3.0))
    spawn_marker("Haven_Quest_MiraQuill", unreal.Vector(1100.0, -1550.0, 20.0), unreal.Vector(0.4, 0.4, 0.1))
    spawn_marker("Haven_Quest_OrrinBell", unreal.Vector(1100.0, -2850.0, 20.0), unreal.Vector(0.4, 0.4, 0.1))

    casino_cls = load_class("/Script/SkyburnProtocol.HavenCasinoActor")
    if casino_cls:
        tables = (
            ("Roulette", unreal.Vector(2700.0, -400.0, 50.0), 0),
            ("Slots", unreal.Vector(2700.0, -600.0, 50.0), 1),
            ("Blackjack", unreal.Vector(2900.0, -500.0, 50.0), 2),
            ("Dice", unreal.Vector(2900.0, -750.0, 50.0), 3),
        )
        for name, loc, game in tables:
            table = find_by_label("Casino_" + name)
            if not table:
                table = spawn_class(casino_cls, loc, label="Casino_" + name)
            if table:
                table.set_actor_location(loc, False, False)
                set_prop(table, ("game",), game)


def build_homestead_districts():
    plot_cls = load_class("/Script/SkyburnProtocol.HomesteadPlot")
    pad_cls = load_class("/Script/SkyburnProtocol.WorldSiteMarker")
    anchor_cls = load_class("/Script/SkyburnProtocol.OrbitalStationAnchor")
    for plot_id, display, price, radius, loc, pad_h in HOMESTEAD_PLOTS:
        pad_label = "PlotPad_" + plot_id
        if pad_cls and not find_by_label(pad_label):
            pad = spawn_class(pad_cls, unreal.Vector(loc.x, loc.y, pad_h), label=pad_label)
            if pad:
                diameter = (radius * 2.0) / 100.0
                pad.set_actor_scale3d(unreal.Vector(diameter, diameter * 0.866, 0.18))
                set_prop(pad, ("marker_id",), pad_label)
                set_prop(pad, ("plot_id",), plot_id)
                set_prop(pad, ("plot_price",), price)
        elif not find_by_label(pad_label):
            spawn_mesh(unreal.Vector(loc.x, loc.y, pad_h), unreal.Vector(radius / 50.0, radius / 50.0, 0.18), pad_label)

        if plot_cls and not any(a.get_actor_label() == "Plot_" + plot_id for a in all_actors()):
            plot = spawn_class(plot_cls, unreal.Vector(loc.x, loc.y, loc.z + 20.0), label="Plot_" + plot_id)
            if plot:
                set_prop(plot, ("plot_id",), plot_id)
                set_prop(plot, ("claim_cost",), price)

        anchor_label = "Orbital_" + plot_id
        if anchor_cls and not find_by_label(anchor_label):
            z = 32000.0 if price >= 125 else 26000.0
            anchor = spawn_class(anchor_cls, unreal.Vector(loc.x, loc.y, z), label=anchor_label)
            if anchor:
                set_prop(anchor, ("plot_id",), plot_id)
                set_prop(anchor, ("min_home_tier",), 4 if price >= 125 else 3)
        log("%s pad %d scrip at (%.0f, %.0f)" % (display, price, loc.x, loc.y))


def build_ashwake_districts():
    spawn_marker("Ashwake_Docks", unreal.Vector(0.0, -8200.0, 90.0), unreal.Vector(36.0, 18.0, 0.3))
    spawn_marker("Ashwake_ExtractPad_West", unreal.Vector(-2800.0, -8000.0, 90.0), unreal.Vector(12.0, 12.0, 0.25))
    spawn_marker("Ashwake_ExtractPad_East", unreal.Vector(2800.0, -8000.0, 90.0), unreal.Vector(12.0, 12.0, 0.25))
    spawn_marker("Ashwake_Town", unreal.Vector(1800.0, -400.0, 40.0), unreal.Vector(28.0, 22.0, 0.2))
    spawn_marker("Ashwake_Vault_Town", unreal.Vector(1400.0, 0.0, 70.0), unreal.Vector(3.2, 3.2, 0.4))
    spawn_marker("Ashwake_Vault_Docks", unreal.Vector(-400.0, -8400.0, 100.0), unreal.Vector(3.2, 3.2, 0.4))
    spawn_marker("Ashwake_Vault_Ridge", unreal.Vector(200.0, 8600.0, 520.0), unreal.Vector(3.2, 3.2, 0.4))
    spawn_marker("Ashwake_CoverShelf_West", unreal.Vector(-6200.0, 800.0, 280.0), unreal.Vector(16.0, 22.0, 0.3))
    spawn_marker("Ashwake_CoverShelf_East", unreal.Vector(6400.0, 600.0, 240.0), unreal.Vector(14.0, 18.0, 0.3))

    alleys = (
        ("Ashwake_Alley_A", unreal.Vector(900.0, -200.0, 180.0), unreal.Vector(1.4, 16.0, 4.0)),
        ("Ashwake_Alley_B", unreal.Vector(1500.0, -200.0, 180.0), unreal.Vector(1.4, 16.0, 4.0)),
        ("Ashwake_Alley_C", unreal.Vector(2100.0, -200.0, 180.0), unreal.Vector(1.4, 16.0, 4.0)),
        ("Ashwake_Catwalk_A", unreal.Vector(1500.0, -200.0, 420.0), unreal.Vector(8.0, 6.0, 0.35)),
        ("Ashwake_Catwalk_B", unreal.Vector(2100.0, 400.0, 520.0), unreal.Vector(6.0, 6.0, 0.35)),
        ("Ashwake_DockCrane_L", unreal.Vector(-1800.0, -7600.0, 280.0), unreal.Vector(2.0, 2.0, 8.0)),
        ("Ashwake_DockCrane_R", unreal.Vector(1800.0, -7600.0, 280.0), unreal.Vector(2.0, 2.0, 8.0)),
    )
    for label, loc, scale in alleys:
        spawn_mesh(loc, scale, label)

    route_cls = load_class("/Script/SkyburnProtocol.SearchlightRoute")
    routes = (
        ("Ashwake_Searchlight_Alleys", (
            unreal.Vector(900.0, -900.0, 900.0),
            unreal.Vector(2700.0, -900.0, 900.0),
            unreal.Vector(2700.0, 900.0, 900.0),
            unreal.Vector(900.0, 900.0, 900.0),
        )),
        ("Ashwake_Searchlight_Docks", (
            unreal.Vector(-3000.0, -8600.0, 980.0),
            unreal.Vector(3000.0, -8600.0, 980.0),
            unreal.Vector(3000.0, -7400.0, 980.0),
            unreal.Vector(-3000.0, -7400.0, 980.0),
        )),
        ("Ashwake_Searchlight_River", (
            unreal.Vector(-800.0, 4000.0, 900.0),
            unreal.Vector(800.0, 1200.0, 900.0),
            unreal.Vector(600.0, -1800.0, 900.0),
            unreal.Vector(-600.0, -1800.0, 900.0),
        )),
    )
    if route_cls:
        for label, points in routes:
            if find_by_label(label):
                continue
            route = spawn_class(route_cls, points[0], label=label)
            if not route:
                continue
            set_prop(route, ("route_id",), label)
            spline = None
            try:
                spline = route.get_editor_property("spline")
            except Exception:
                spline = route.get_component_by_class(unreal.SplineComponent)
            if spline:
                spline.clear_spline_points(False)
                for point in points:
                    spline.add_spline_point(point, unreal.SplineCoordinateSpace.WORLD, False)
                spline.set_closed_loop(True, True)


def build_planet(map_name, planet, partitioned):
    if not open_map(map_name):
        return
    spec = SPECS[planet]
    height = read_r16(planet)
    spawn_sky(planet)
    spawn_player_start(spec, planet)
    imported = try_import_landscape(planet, spec, height)
    if not imported:
        build_fallback_terrain(planet, spec, height)
    spawn_atmosphere_volume(planet, spec)
    spawn_layout_actor(planet)
    spawn_pcg_volumes(planet, spec)
    if planet == "Haven":
        build_haven_districts()
    elif planet == "Homestead":
        build_homestead_districts()
    elif planet == "Ashwake":
        spawn_water_river()
        build_ashwake_districts()
    # Re-apply after districts so a later art pass cannot leave a second sun or a buried start.
    skyburnprotocol_playsetup.ensure_playable_map(planet)
    if partitioned:
        log(map_name + " should stay World Partition. Convert it if the map was created without WP.")
    level_subsystem().save_current_level()
    log("Saved " + map_name)


def run():
    log("World build start")
    ensure_maps()
    for map_name, planet, partitioned in MAPS:
        build_planet(map_name, planet, partitioned)
    log("World build done.")
    log("Manual leftovers: landscape material, PCG graph assignment, Water river carve, World Partition convert if needed.")
    log("See Docs/Teams/World.md.")


run()
