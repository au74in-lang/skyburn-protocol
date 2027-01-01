# Shared playable-map setup for Skyburn Protocol.
# Bootstrap and world both call ensure_playable_map so reruns stay safe.

import unreal

STARTS = {
    "Haven": unreal.Vector(0.0, -2200.0, 140.0),
    "Homestead": unreal.Vector(0.0, -6200.0, 240.0),
    "Ashwake": unreal.Vector(0.0, 4200.0, 260.0),
}

SUN = {
    "Haven": (unreal.Rotator(-42.0, 35.0, 0.0), 10.0, unreal.LinearColor(1.0, 0.93, 0.82, 1.0)),
    "Homestead": (unreal.Rotator(-48.0, 20.0, 0.0), 9.0, unreal.LinearColor(1.0, 0.95, 0.86, 1.0)),
    "Ashwake": (unreal.Rotator(-28.0, 55.0, 0.0), 8.0, unreal.LinearColor(1.0, 0.82, 0.68, 1.0)),
}


def log(msg):
    unreal.log("[Skyburn Protocol Play] " + msg)


def warn(msg):
    unreal.log_warning("[Skyburn Protocol Play] " + msg)


def actor_sub():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def all_actors():
    return actor_sub().get_all_level_actors()


def actors_of(cls):
    found = []
    if not cls:
        return found
    for actor in all_actors():
        if actor and isinstance(actor, cls):
            found.append(actor)
    return found


def find_label(label):
    for actor in all_actors():
        if actor and actor.get_actor_label() == label:
            return actor
    return None


def set_prop(obj, names, value):
    if not obj:
        return False
    for name in names:
        try:
            obj.set_editor_property(name, value)
            return True
        except Exception:
            continue
    return False


def spawn(cls, location, rotation=None, label=None):
    if rotation is None:
        rotation = unreal.Rotator(0.0, 0.0, 0.0)
    actor = actor_sub().spawn_actor_from_class(cls, location, rotation)
    if actor and label:
        actor.set_actor_label(label)
    return actor


def destroy_actor(actor):
    try:
        actor_sub().destroy_actor(actor)
    except Exception:
        try:
            actor.destroy_actor()
        except Exception:
            pass


def component(actor, cls):
    if not actor or not cls:
        return None
    try:
        return actor.get_component_by_class(cls)
    except Exception:
        return None


def configure_sun(sun, planet):
    if not sun:
        return
    rot, intensity, color = SUN.get(planet, SUN["Haven"])
    sun.set_actor_rotation(rot, False)
    light = component(sun, getattr(unreal, "DirectionalLightComponent", None))
    if not light:
        try:
            light = sun.light_component
        except Exception:
            light = None
    if not light:
        return
    set_prop(light, ("forward_shading_priority",), 1)
    set_prop(light, ("atmosphere_sun_light", "b_atmosphere_sun_light", "used_as_atmosphere_sun_light"), True)
    set_prop(light, ("atmosphere_sun_light_index",), 0)
    set_prop(light, ("intensity",), intensity)
    set_prop(light, ("light_color",), color)
    set_prop(light, ("cast_shadows",), True)
    try:
        light.set_mobility(unreal.ComponentMobility.MOVABLE)
    except Exception:
        pass


def ensure_single_sun(planet):
    suns = actors_of(unreal.DirectionalLight)
    if not suns:
        suns = [spawn(unreal.DirectionalLight, unreal.Vector(0.0, 0.0, 800.0), SUN[planet][0], "Sun_" + planet)]
    keep = suns[0]
    for extra in suns[1:]:
        log("Removing extra directional light " + extra.get_actor_label())
        destroy_actor(extra)
    if keep:
        keep.set_actor_label("Sun_" + planet)
        configure_sun(keep, planet)
    return keep


def ensure_sky(planet):
    skies = actors_of(unreal.SkyLight)
    sky = skies[0] if skies else spawn(unreal.SkyLight, unreal.Vector(0.0, 0.0, 600.0), label="SkyLight_" + planet)
    for extra in skies[1:]:
        destroy_actor(extra)
    if sky:
        comp = component(sky, getattr(unreal, "SkyLightComponent", None))
        if not comp:
            try:
                comp = sky.light_component
            except Exception:
                comp = None
        set_prop(comp, ("real_time_capture", "b_real_time_capture"), True)
        set_prop(comp, ("intensity",), 1.0)
        try:
            if comp:
                comp.set_mobility(unreal.ComponentMobility.MOVABLE)
        except Exception:
            pass

    atmospheres = actors_of(unreal.SkyAtmosphere)
    if not atmospheres:
        atmospheres = [spawn(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), label="SkyAtmosphere_" + planet)]
    for extra in atmospheres[1:]:
        destroy_actor(extra)
    cloud_cls = getattr(unreal, "VolumetricCloud", None)
    if cloud_cls:
        clouds = actors_of(cloud_cls)
        if not clouds:
            clouds = [spawn(cloud_cls, unreal.Vector(0.0, 0.0, 0.0), label="VolumetricCloud_" + planet)]
        for extra in clouds[1:]:
            destroy_actor(extra)
    fogs = actors_of(unreal.ExponentialHeightFog)
    fog = fogs[0] if fogs else spawn(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), label="HeightFog_" + planet)
    for extra in fogs[1:]:
        destroy_actor(extra)
    fog_comp = component(fog, getattr(unreal, "ExponentialHeightFogComponent", None))
    fog_colors = {
        "Haven": unreal.LinearColor(0.62, 0.70, 0.78, 1.0),
        "Homestead": unreal.LinearColor(0.70, 0.78, 0.72, 1.0),
        "Ashwake": unreal.LinearColor(0.55, 0.42, 0.32, 1.0),
    }
    set_prop(fog_comp, ("fog_inscattering_color", "fog_in_scattering_color"), fog_colors.get(planet, fog_colors["Haven"]))
    set_prop(fog_comp, ("fog_density",), 0.016)


def apply_exposure(volume):
    if not volume:
        return
    set_prop(volume, ("unbound", "b_unbound"), True)
    set_prop(volume, ("blend_weight",), 1.0)
    try:
        settings = volume.get_editor_property("settings")
    except Exception:
        return
    pairs = (
        ("override_auto_exposure_method", True),
        ("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM),
        ("override_auto_exposure_bias", True),
        ("auto_exposure_bias", 0.15),
        ("override_auto_exposure_min_brightness", True),
        ("auto_exposure_min_brightness", -2.0),
        ("override_auto_exposure_max_brightness", True),
        ("auto_exposure_max_brightness", 14.0),
        ("override_auto_exposure_low_percent", True),
        ("auto_exposure_low_percent", 70.0),
        ("override_auto_exposure_high_percent", True),
        ("auto_exposure_high_percent", 90.0),
    )
    for name, value in pairs:
        try:
            settings.set_editor_property(name, value)
        except Exception:
            continue
    try:
        volume.set_editor_property("settings", settings)
    except Exception:
        pass


def ensure_post_process(planet):
    volumes = actors_of(unreal.PostProcessVolume)
    if not volumes:
        volumes = [spawn(unreal.PostProcessVolume, unreal.Vector(0.0, 0.0, 0.0), label="PostProcess_" + planet)]
    keep = volumes[0]
    for extra in volumes[1:]:
        log("Removing extra post process " + extra.get_actor_label())
        destroy_actor(extra)
    apply_exposure(keep)


def apply_surface(comp, texture_name, tint):
    if not comp:
        return
    parent_path = "/Game/Materials/M_SkyburnProtocolPBR"
    parent = unreal.EditorAssetLibrary.load_asset(parent_path) if unreal.EditorAssetLibrary.does_asset_exist(parent_path) else None
    if not parent:
        return
    try:
        mid = comp.create_dynamic_material_instance(0, parent)
    except Exception:
        mid = None
    if not mid:
        return
    tex_path = "/Game/Models/Textures/" + texture_name
    if unreal.EditorAssetLibrary.does_asset_exist(tex_path):
        try:
            mid.set_texture_parameter_value("BaseColor", unreal.EditorAssetLibrary.load_asset(tex_path))
        except Exception:
            pass
    try:
        mid.set_vector_parameter_value("BaseColorTint", tint)
        mid.set_scalar_parameter_value("Roughness", 0.78)
    except Exception:
        pass


def spawn_mesh(location, scale, label, mesh_path="/Engine/BasicShapes/Cube.Cube", texture_name="T_StationFloor_BC", yaw=0.0):
    existing = find_label(label)
    actor = existing if existing else spawn(unreal.StaticMeshActor, location, unreal.Rotator(0.0, yaw, 0.0), label)
    if not actor:
        return None
    actor.set_actor_location(location, False, False)
    actor.set_actor_rotation(unreal.Rotator(0.0, yaw, 0.0), False)
    mesh = None
    if unreal.EditorAssetLibrary.does_asset_exist(mesh_path):
        mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    if not mesh:
        mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    comp = actor.static_mesh_component
    if mesh and comp:
        comp.set_static_mesh(mesh)
        actor.set_actor_scale3d(scale)
        apply_surface(comp, texture_name, unreal.LinearColor(0.72, 0.68, 0.60, 1.0))
        try:
            comp.set_mobility(unreal.ComponentMobility.STATIC)
            comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
            comp.set_collision_profile_name("BlockAll")
            comp.set_editor_property("cast_shadow", True)
        except Exception:
            pass
    return actor


def landscape_has_components(actor):
    try:
        comps = actor.get_components_by_class(unreal.LandscapeComponent)
        return bool(comps)
    except Exception:
        return False


def remove_empty_landscapes():
    landscape_cls = getattr(unreal, "Landscape", None)
    if not landscape_cls:
        return
    for actor in actors_of(landscape_cls):
        if not landscape_has_components(actor):
            log("Removing empty landscape " + actor.get_actor_label())
            destroy_actor(actor)


def ensure_ground(planet):
    start = STARTS[planet]
    # One flat plaza, 120 m across, top at Z=0. Terrain tiles stay outside this deck.
    spawn_mesh(unreal.Vector(start.x + 2000.0, start.y, -20.0), unreal.Vector(120.0, 120.0, 0.4), planet + "_PlayGround", texture_name="T_StationFloor_BC")
    remove_hub_terrain(start)
    if planet == "Haven":
        # Spawn faces +X (yaw 0). Hub sits 18-36 m ahead, clear of the PlayerStart capsule.
        spawn_mesh(unreal.Vector(2200.0, -2200.0, 8.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarFloor", "/Game/Models/Props/SM_StationFloor.SM_StationFloor", "T_StationFloor_BC")
        spawn_mesh(unreal.Vector(2200.0, -2800.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarWall_L", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC")
        spawn_mesh(unreal.Vector(2200.0, -1600.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarWall_R", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC")
        spawn_mesh(unreal.Vector(2800.0, -2200.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarWall_Back", "/Game/Models/Props/SM_StationWallDoor.SM_StationWallDoor", "T_StationWallDoor_BC", 90.0)
        spawn_mesh(unreal.Vector(2200.0, -2200.0, 420.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarRoof", "/Game/Models/Props/SM_StationCeiling.SM_StationCeiling", "T_StationCeiling_BC")
        spawn_mesh(unreal.Vector(1800.0, -2800.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarPillar_L", "/Game/Models/Props/SM_StationPillar.SM_StationPillar", "T_StationPillar_BC")
        spawn_mesh(unreal.Vector(1800.0, -1600.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_HangarPillar_R", "/Game/Models/Props/SM_StationPillar.SM_StationPillar", "T_StationPillar_BC")
        spawn_mesh(unreal.Vector(2500.0, -2200.0, 40.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_ParkedLoanSkiff", "/Game/Models/Ships/SM_LoanSkiff.SM_LoanSkiff", "T_LoanSkiff_BC", 180.0)
        spawn_mesh(unreal.Vector(3400.0, -2200.0, 8.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoFloor", "/Game/Models/Props/SM_StationFloor.SM_StationFloor", "T_StationFloor_BC")
        spawn_mesh(unreal.Vector(3400.0, -2800.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoWall_L", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC")
        spawn_mesh(unreal.Vector(3400.0, -1600.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoWall_R", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC")
        spawn_mesh(unreal.Vector(4000.0, -2200.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoWall_Back", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC", 90.0)
        spawn_mesh(unreal.Vector(3000.0, -2600.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoWall_FrontL", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC", 90.0)
        spawn_mesh(unreal.Vector(3000.0, -1800.0, 180.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoWall_FrontR", "/Game/Models/Props/SM_StationWall.SM_StationWall", "T_StationWall_BC", 90.0)
        spawn_mesh(unreal.Vector(3400.0, -2200.0, 420.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoRoof", "/Game/Models/Props/SM_StationCeiling.SM_StationCeiling", "T_StationCeiling_BC")
        spawn_mesh(unreal.Vector(3300.0, -2500.0, 40.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoProp_Roulette", "/Game/Models/Props/SM_CasinoRoulette.SM_CasinoRoulette", "T_CasinoRoulette_BC")
        spawn_mesh(unreal.Vector(3300.0, -2300.0, 40.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoProp_Slots", "/Game/Models/Props/SM_CasinoSlots.SM_CasinoSlots", "T_CasinoSlots_BC")
        spawn_mesh(unreal.Vector(3500.0, -2100.0, 40.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoProp_Blackjack", "/Game/Models/Props/SM_CasinoBlackjack.SM_CasinoBlackjack", "T_CasinoBlackjack_BC")
        spawn_mesh(unreal.Vector(3500.0, -1900.0, 40.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_CasinoProp_Dice", "/Game/Models/Props/SM_CasinoDice.SM_CasinoDice", "T_CasinoDice_BC")
        spawn_mesh(unreal.Vector(2000.0, -1200.0, 8.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_ShopFloor", "/Game/Models/Props/SM_StationFloor.SM_StationFloor", "T_StationFloor_BC")
        spawn_mesh(unreal.Vector(2000.0, -1200.0, 80.0), unreal.Vector(1.0, 1.0, 1.0), "Haven_ShopCase", "/Game/Models/Props/SM_DisplayCase.SM_DisplayCase", "T_DisplayCase_BC", 180.0)
        clear_spawn_overlaps(start)


def remove_hub_terrain(start):
    plaza = 6000.0
    for actor in list(all_actors()):
        if not actor:
            continue
        label = actor.get_actor_label()
        if not label.startswith("TerrainFallback_"):
            continue
        loc = actor.get_actor_location()
        if abs(loc.x - (start.x + 2000.0)) < plaza and abs(loc.y - start.y) < plaza:
            destroy_actor(actor)


def trace_floor_z(x, y):
    world = None
    try:
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    except Exception:
        world = None
    if not world:
        return 0.0
    start = unreal.Vector(x, y, 4000.0)
    end = unreal.Vector(x, y, -4000.0)
    try:
        hit = unreal.SystemLibrary.line_trace_single(
            world, start, end, unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True
        )
        if hit and hit[0]:
            return hit[1].location.z
    except Exception:
        pass
    return 0.0


def clear_spawn_overlaps(start):
    for actor in list(all_actors()):
        if not actor or isinstance(actor, unreal.PlayerStart):
            continue
        label = actor.get_actor_label()
        if label.endswith("_PlayGround") or label.startswith("Sun_") or label.startswith("Sky"):
            continue
        loc = actor.get_actor_location()
        dx = loc.x - start.x
        dy = loc.y - start.y
        if (dx * dx + dy * dy) < (800.0 * 800.0) and loc.z > -20.0:
            log("Moving " + label + " off the PlayerStart")
            actor.set_actor_location(unreal.Vector(start.x + 2200.0, start.y + dy, loc.z), False, False)


def ensure_player_start(planet):
    start = STARTS[planet]
    starts = actors_of(unreal.PlayerStart)
    keep = starts[0] if starts else spawn(unreal.PlayerStart, start, label="PlayerStart_" + planet)
    for extra in starts[1:]:
        destroy_actor(extra)
    if not keep:
        warn("Could not place PlayerStart on " + planet)
        return None
    keep.set_actor_label("PlayerStart_" + planet)
    loc = keep.get_actor_location()
    # Keep authored XY if it is already away from the origin, but never leave the capsule underground.
    x = loc.x if abs(loc.x) + abs(loc.y) > 50.0 else start.x
    y = loc.y if abs(loc.x) + abs(loc.y) > 50.0 else start.y
    z = max(loc.z, start.z)
    # Always park Haven on the authored clear plaza. Other planets keep a sane height.
    if planet == "Haven":
        floor_z = trace_floor_z(start.x, start.y)
        placed = unreal.Vector(start.x, start.y, floor_z + 89.0 + 5.0)
        keep.set_actor_location(placed, False, False)
        # Face the hub, which sits ahead along +X.
        keep.set_actor_rotation(unreal.Rotator(0.0, 0.0, 0.0), False)
        log("PlayerStart traced to Z %.1f" % placed.z)
    else:
        keep.set_actor_location(unreal.Vector(x, y, z), False, False)
    return keep


def ensure_playable_map(planet):
    remove_empty_landscapes()
    ensure_single_sun(planet)
    ensure_sky(planet)
    ensure_post_process(planet)
    ensure_ground(planet)
    ensure_player_start(planet)
    log(planet + " play setup ready: one sun, sky, fog, exposure, ground, PlayerStart")
