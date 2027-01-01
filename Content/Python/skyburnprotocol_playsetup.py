# Shared playable-map setup for Skyburn Protocol.
# Bootstrap and world both call ensure_playable_map so reruns stay safe.

import unreal

STARTS = {
    "Haven": unreal.Vector(0.0, -2200.0, 220.0),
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

    if not actors_of(unreal.SkyAtmosphere):
        spawn(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), label="SkyAtmosphere_" + planet)
    if not actors_of(unreal.ExponentialHeightFog):
        spawn(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 0.0), label="HeightFog_" + planet)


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
    for volume in volumes:
        apply_exposure(volume)


def spawn_mesh(location, scale, label):
    existing = find_label(label)
    if existing:
        return existing
    actor = spawn(unreal.StaticMeshActor, location, label=label)
    if not actor:
        return None
    mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube.Cube")
    comp = actor.static_mesh_component
    if mesh and comp:
        comp.set_static_mesh(mesh)
        actor.set_actor_scale3d(scale)
        try:
            comp.set_mobility(unreal.ComponentMobility.STATIC)
            comp.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
            comp.set_collision_profile_name("BlockAll")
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
    spawn_mesh(unreal.Vector(start.x, start.y, -50.0), unreal.Vector(90.0, 90.0, 1.0), planet + "_PlayGround")
    if planet == "Haven":
        spawn_mesh(unreal.Vector(0.0, -3600.0, -40.0), unreal.Vector(36.0, 22.0, 0.4), "Haven_HangarFloor")
        spawn_mesh(unreal.Vector(-1500.0, -3600.0, 220.0), unreal.Vector(2.0, 16.0, 5.0), "Haven_HangarWall_L")
        spawn_mesh(unreal.Vector(1500.0, -3600.0, 220.0), unreal.Vector(2.0, 16.0, 5.0), "Haven_HangarWall_R")
        spawn_mesh(unreal.Vector(0.0, -4400.0, 220.0), unreal.Vector(32.0, 1.2, 5.0), "Haven_HangarWall_Back")
        spawn_mesh(unreal.Vector(0.0, -3600.0, 500.0), unreal.Vector(32.0, 18.0, 0.35), "Haven_HangarRoof")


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
