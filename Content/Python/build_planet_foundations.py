
import math, unreal

les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
ls_sub = unreal.get_editor_subsystem(unreal.LandscapeEditorSubsystem)

sm_cube = unreal.load_asset('/Engine/BasicShapes/Cube')
sm_cyl = unreal.load_asset('/Engine/BasicShapes/Cylinder')
sm_sphere = unreal.load_asset('/Engine/BasicShapes/Sphere')
mat_land = unreal.load_asset('/Game/Materials/M_SkyburnProtocolLandscape')
mat_pbr = unreal.load_asset('/Game/Materials/M_SkyburnProtocolPBR')
mat_deck = unreal.load_asset('/Game/Materials/MI_StationDeck')
mat_wall = unreal.load_asset('/Game/Materials/MI_StationWall')
mat_hangar = unreal.load_asset('/Game/Materials/MI_HangarMetal')
mat_crate = unreal.load_asset('/Game/Materials/MI_LootCrateNeutral')
bp_player = unreal.load_asset('/Game/Characters/BP_SkyburnPlayer')
lut_homestead = unreal.load_asset('/Game/Art/LUTs/T_LUT_Homestead')
lut_ashwake = unreal.load_asset('/Game/Art/LUTs/T_LUT_Ashwake')

def clear_level():
    for a in list(eas.get_all_level_actors()):
        try:
            eas.destroy_actor(a)
        except Exception:
            pass

def spawn_mesh(label, folder, sm, loc, scale, rot=None, mat=None):
    a = eas.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot or unreal.Rotator(0, 0, 0))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    mc = a.static_mesh_component
    mc.set_mobility(unreal.ComponentMobility.MOVABLE)
    mc.set_static_mesh(sm)
    a.set_actor_scale3d(scale)
    if mat:
        mc.set_material(0, mat)
    return a

def spawn_label(text, label, folder, loc, yaw=0.0, size=110.0, color=None):
    a = eas.spawn_actor_from_class(unreal.TextRenderActor, loc, unreal.Rotator(0, 0, yaw))
    a.set_actor_label(label)
    a.set_folder_path(folder)
    tr = a.text_render
    tr.set_text(text)
    tr.set_world_size(size)
    tr.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
    if color:
        tr.set_text_render_color(color)
    return a

def spawn_light_rig(prefix, sun_rot, sun_color, sun_int, fog_color, fog_density, lut_tex):
    # Directional Light (Sun)
    sun = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 5000), sun_rot)
    sun.set_actor_label(prefix + '_Sun')
    sun.set_folder_path('Lighting')
    sc = sun.light_component
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_intensity(sun_int)
    sc.set_light_color(sun_color)
    sc.set_editor_property('atmosphere_sun_light', True)

    # Sky Atmosphere
    atmo = eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
    atmo.set_actor_label(prefix + '_SkyAtmosphere')
    atmo.set_folder_path('Lighting')

    # Sky Light
    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 4000))
    sky.set_actor_label(prefix + '_SkyLight')
    sky.set_folder_path('Lighting')
    sky.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    sky.light_component.set_editor_property('real_time_capture', True)
    sky.light_component.set_intensity(1.15)

    # Exponential Height Fog
    fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 500))
    fog.set_actor_label(prefix + '_Fog')
    fog.set_folder_path('Lighting')
    fc = fog.component
    fc.set_fog_density(fog_density)
    fc.set_fog_inscattering_color(fog_color)

    # Unbound PostProcessVolume with planet LUT + Lumen GI/Reflections
    pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    pp.set_actor_label(prefix + '_PostProcess')
    pp.set_folder_path('Lighting')
    pp.set_editor_property('unbound', True)
    settings = pp.get_editor_property('settings')
    if lut_tex:
        settings.set_editor_property('override_color_grading_lut', True)
        settings.set_editor_property('color_grading_lut', lut_tex)
        settings.set_editor_property('override_color_grading_intensity', True)
        settings.set_editor_property('color_grading_intensity', 0.65)
    pp.set_editor_property('settings', settings)

def build_landscape(prefix, png_path, base_z):
    # 505x505 landscape, scale 200cm per quad -> ~1008m x 1008m planet basin
    loc = unreal.Vector(-50400.0, -50400.0, base_z)
    scale = unreal.Vector(200.0, 200.0, 45.0)
    ls = ls_sub.create_landscape(loc, unreal.Rotator(0, 0, 0), scale, unreal.IntPoint(8, 8), 1, 63, mat_land, 2)
    if ls:
        ls.set_actor_label(prefix + '_Landscape')
        ls.set_folder_path('Terrain')
        ls_sub.import_heightmap_from_file(ls, 'Layer', png_path, False, False)
    return ls

def spawn_player_and_world(prefix, start_loc, game_mode_path):
    # WorldLayoutActor marked authored so runtime skips old greybox
    wla_cls = unreal.load_class(None, '/Script/SkyburnProtocol.WorldLayoutActor')
    if wla_cls:
        wla = eas.spawn_actor_from_class(wla_cls, unreal.Vector(0, 0, 0))
        wla.set_actor_label(prefix + '_WorldLayout')
        wla.set_folder_path('Gameplay')
        try:
            wla.set_editor_property('b_authored_map', True)
        except Exception:
            try:
                wla.set_editor_property('authored_map', True)
            except Exception:
                pass
    ps = eas.spawn_actor_from_class(unreal.PlayerStart, start_loc, unreal.Rotator(0, 0, 0))
    ps.set_actor_label(prefix + '_PlayerStart')
    ps.set_folder_path('Gameplay')
    if bp_player:
        p = eas.spawn_actor_from_class(bp_player.generated_class(), start_loc, unreal.Rotator(0, 0, 0))
        p.set_actor_label('BP_SkyburnPlayer')
        p.set_folder_path('Player')
        p.set_editor_property('auto_possess_player', unreal.AutoReceiveInput.PLAYER0)
    # Set world GameMode
    w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, game_mode_path)
    if w and gm_cls:
        w.get_world_settings().set_editor_property('default_game_mode', gm_cls)

# ============================================================
# 1. BUILD /Game/Maps/L_Homestead
# ============================================================
ok1 = les.new_level('/Game/Maps/L_Homestead')
assert ok1, 'new_level L_Homestead failed'
assert unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_name() == 'L_Homestead', 'Wrong world!'
clear_level()

# Valley floor in HM_Homestead is at 0.38 of 65535 -> Z offset = (0.38 - 0.5) * 512 * 45 = -2764.8; set base_z so valley floor is Z ~ 0!
build_landscape('HS', r'D:\Projects\Driftwake\Content\Planets\Homestead\HM_Homestead.png', 2765.0)
spawn_light_rig(
    'HS',
    unreal.Rotator(0, -30, -45),
    unreal.LinearColor(1.0, 0.84, 0.62, 1.0),
    7.5,
    unreal.LinearColor(0.76, 0.60, 0.40, 1.0),
    0.014,
    lut_homestead
)

# Skiff Landing Pad at (0, 0, 0)
spawn_mesh('HS_LandingPad_Deck', 'Pads', sm_cube, unreal.Vector(0, 0, 10), unreal.Vector(22.0, 22.0, 0.25), mat=mat_deck)
spawn_mesh('HS_LandingPad_Trim', 'Pads', sm_cube, unreal.Vector(0, 0, 4), unreal.Vector(23.5, 23.5, 0.16), mat=mat_hangar)
spawn_label('HOMESTEAD LANDING PAD', 'HS_PadLabel', 'Pads', unreal.Vector(0, -1250, 140), yaw=90, size=75)

# Frontier Settlement Hub (North-West of pad, inspired by planet_homestead.jpg)
spawn_mesh('HS_Settlement_Dome', 'Settlement', sm_sphere, unreal.Vector(-3200, 2400, 0), unreal.Vector(14.0, 14.0, 7.5), mat=mat_hangar)
spawn_mesh('HS_Settlement_Hall', 'Settlement', sm_cube, unreal.Vector(-1800, 2400, 240), unreal.Vector(16.0, 10.0, 4.8), mat=mat_wall)
spawn_mesh('HS_Solar_Habitat_A', 'Settlement', sm_cube, unreal.Vector(-4600, 1200, 180), unreal.Vector(10.0, 7.0, 3.6), mat=mat_wall)
spawn_mesh('HS_Solar_Habitat_B', 'Settlement', sm_cube, unreal.Vector(-4600, 3200, 180), unreal.Vector(10.0, 7.0, 3.6), mat=mat_wall)
spawn_label('FRONTIER HUB', 'HS_HubLabel', 'Settlement', unreal.Vector(-2500, 2400, 720), yaw=180, size=140)

# Orbital Ring Station high in the Homestead sky (from concept art!)
spawn_mesh('HS_OrbitalRing_Core', 'Settlement', sm_cyl, unreal.Vector(8000, 16000, 16500), unreal.Vector(12.0, 12.0, 65.0), unreal.Rotator(15, 10, 0), mat=mat_hangar)
spawn_mesh('HS_OrbitalRing_Halo', 'Settlement', sm_cyl, unreal.Vector(8000, 16000, 16500), unreal.Vector(85.0, 85.0, 1.8), unreal.Rotator(15, 10, 0), mat=mat_deck)

# Homestead Economy Stations in Hub
econ_stations = [
    ('/Script/SkyburnProtocol.HomesteadStashActor', 'HS_Stash', unreal.Vector(-1400, 1600, 40)),
    ('/Script/SkyburnProtocol.HomesteadVendorActor', 'HS_Vendor', unreal.Vector(-1000, 1600, 40)),
    ('/Script/SkyburnProtocol.HomesteadShipShopActor', 'HS_ShipShop', unreal.Vector(-600, 1600, 40)),
    ('/Script/SkyburnProtocol.HomesteadHomeUpgradeActor', 'HS_HomeUpgrade', unreal.Vector(-1400, 1200, 40)),
    ('/Script/SkyburnProtocol.HomesteadResearchActor', 'HS_Research', unreal.Vector(-1000, 1200, 40)),
    ('/Script/SkyburnProtocol.HomesteadBusinessActor', 'HS_Business', unreal.Vector(-600, 1200, 40)),
]
for cls_path, lbl, loc in econ_stations:
    c = unreal.load_class(None, cls_path)
    if c:
        a = eas.spawn_actor_from_class(c, loc, unreal.Rotator(0, 0, 0))
        a.set_actor_label(lbl)
        a.set_folder_path('Settlement')

# Grid of 5 Buyable Land Plots matching DT_HomesteadPlots.csv (walk up & press E for instant ownership!)
plot_cls = unreal.load_class(None, '/Script/SkyburnProtocol.HomesteadPlot')
plots_data = [
    ('plot-local-1', 'Amber Meadow', 90, 2600, 1800),
    ('plot-shore',   'Glass Shore',  75, 5200, 1800),
    ('plot-ridge',   'Wind Ridge',  125, 7800, 1800),
    ('plot-cross',   'Crosswind Flat', 110, 2600, -1800),
    ('plot-cove',    'Quiet Cove',   80, 5200, -1800),
]
for pid, pname, cost, px, py in plots_data:
    if plot_cls:
        pl = eas.spawn_actor_from_class(plot_cls, unreal.Vector(px, py, 20), unreal.Rotator(0, 0, 0))
        pl.set_actor_label(f'HS_Plot_{pid}')
        pl.set_folder_path('Plots')
        pl.set_editor_property('plot_id', pid)
        pl.set_editor_property('claim_cost', cost)
    # Visible plot pad + 4 corner marker posts + signpost
    spawn_mesh(f'HS_PlotPad_{pid}', 'Plots', sm_cube, unreal.Vector(px, py, 5), unreal.Vector(18.0, 18.0, 0.12), mat=mat_deck)
    for ci, (dx, dy) in enumerate(((-900,-900),(900,-900),(-900,900),(900,900))):
        spawn_mesh(f'HS_PlotPost_{pid}_{ci}', 'Plots', sm_cyl, unreal.Vector(px+dx, py+dy, 90), unreal.Vector(0.35, 0.35, 1.8), mat=mat_hangar)
    spawn_label(f'{pname}\n{cost} SCRIP [E] CLAIM', f'HS_PlotSign_{pid}', 'Plots', unreal.Vector(px, py - 950, 180), yaw=90, size=65)

spawn_player_and_world('HS', unreal.Vector(-750, 0, 110), '/Script/SkyburnProtocol.SkyburnProtocolGameMode')
les.save_current_level()
hs_count = len(eas.get_all_level_actors())

# ============================================================
# 2. BUILD /Game/Maps/L_Ashwake
# ============================================================
ok2 = les.new_level('/Game/Maps/L_Ashwake')
assert ok2, 'new_level L_Ashwake failed'
assert unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world().get_name() == 'L_Ashwake', 'Wrong world!'
clear_level()

# Basin floor in HM_Ashwake is 0.34 -> offset = (0.34 - 0.5) * 512 * 45 = -3686.4 -> base_z = 3686.0
build_landscape('AW', r'D:\Projects\Driftwake\Content\Planets\Ashwake\HM_Ashwake.png', 3686.0)
spawn_light_rig(
    'AW',
    unreal.Rotator(0, -26, 135),
    unreal.LinearColor(0.82, 0.88, 0.96, 1.0),
    5.5,
    unreal.LinearColor(0.56, 0.60, 0.64, 1.0),
    0.018,
    lut_ashwake
)

# Skiff Landing Pad at (0, -3200, 10)
spawn_mesh('AW_LandingPad_Deck', 'Pads', sm_cube, unreal.Vector(0, -3200, 10), unreal.Vector(22.0, 22.0, 0.25), mat=mat_deck)
spawn_mesh('AW_LandingPad_Trim', 'Pads', sm_cube, unreal.Vector(0, -3200, 4), unreal.Vector(23.5, 23.5, 0.16), mat=mat_hangar)
spawn_label('ASHWAKE DROP PAD', 'AW_PadLabel', 'Pads', unreal.Vector(0, -4450, 140), yaw=90, size=75)

# POI 1: Brutalist Concrete Bunker Hangar (West, warm interior amber glow from planet_ashwake.jpg!)
spawn_mesh('AW_Bunker_Roof', 'POIs', sm_cube, unreal.Vector(-4800, 1600, 920), unreal.Vector(28.0, 22.0, 1.6), mat=mat_wall)
spawn_mesh('AW_Bunker_WallL', 'POIs', sm_cube, unreal.Vector(-4800, 500, 460), unreal.Vector(28.0, 1.8, 9.2), mat=mat_wall)
spawn_mesh('AW_Bunker_WallR', 'POIs', sm_cube, unreal.Vector(-4800, 2700, 460), unreal.Vector(28.0, 1.8, 9.2), mat=mat_wall)
spawn_mesh('AW_Bunker_WallBack', 'POIs', sm_cube, unreal.Vector(-6200, 1600, 460), unreal.Vector(1.8, 22.0, 9.2), mat=mat_wall)
spawn_mesh('AW_Bunker_Floor', 'POIs', sm_cube, unreal.Vector(-4800, 1600, 12), unreal.Vector(28.0, 22.0, 0.24), mat=mat_deck)
blight = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(-4800, 1600, 650))
blight.set_actor_label('AW_Bunker_InteriorLight')
blight.set_folder_path('Lighting')
blight.light_component.set_light_color(unreal.LinearColor(1.0, 0.68, 0.30, 1.0))
blight.light_component.set_intensity(45000.0)
blight.light_component.set_attenuation_radius(3200.0)
spawn_label('BUNKER RAID ZONE', 'AW_BunkerLabel', 'POIs', unreal.Vector(-3350, 1600, 1080), yaw=0, size=130)

# POI 2: Relay Spire Tower (North)
spawn_mesh('AW_Spire_Base', 'POIs', sm_cube, unreal.Vector(0, 5200, 500), unreal.Vector(14.0, 14.0, 10.0), mat=mat_wall)
spawn_mesh('AW_Spire_Shaft', 'POIs', sm_cube, unreal.Vector(0, 5200, 1600), unreal.Vector(7.0, 7.0, 18.0), mat=mat_hangar)
spawn_mesh('AW_Spire_Antenna', 'POIs', sm_cyl, unreal.Vector(0, 5200, 2900), unreal.Vector(0.8, 0.8, 12.0), mat=mat_hangar)
spawn_label('ASHWAKE SPIRE', 'AW_SpireLabel', 'POIs', unreal.Vector(0, 4400, 1200), yaw=-90, size=130)

# POI 3: Derelict Shipwreck (East, twin vertical tail fins from concept art!)
spawn_mesh('AW_Derelict_Hull', 'POIs', sm_cube, unreal.Vector(5200, 1800, 240), unreal.Vector(24.0, 10.0, 4.2), unreal.Rotator(6, -4, -35), mat=mat_hangar)
spawn_mesh('AW_Derelict_FinL', 'POIs', sm_cube, unreal.Vector(5900, 1200, 820), unreal.Vector(4.0, 1.2, 13.0), unreal.Rotator(12, 0, -35), mat=mat_wall)
spawn_mesh('AW_Derelict_FinR', 'POIs', sm_cube, unreal.Vector(5500, 2600, 820), unreal.Vector(4.0, 1.2, 13.0), unreal.Rotator(-12, 0, -35), mat=mat_wall)
spawn_label('DERELICT WRECK', 'AW_DerelictLabel', 'POIs', unreal.Vector(4200, 1800, 950), yaw=180, size=120)

# Tactical Concrete Cover Walls across the raid basin
for ci, (cx, cy, yaw) in enumerate([(-1200, -800, 15), (1400, -600, -20), (-2200, 800, 40), (2200, 1200, -35), (0, 1800, 0), (-600, 3200, 12)]):
    spawn_mesh(f'AW_CoverWall_{ci+1:02d}', 'POIs', sm_cube, unreal.Vector(cx, cy, 85), unreal.Vector(4.2, 0.7, 1.7), unreal.Rotator(0, 0, yaw), mat=mat_wall)

# 12 Neutral Loot Crates (ALootContainer with MI_LootCrateNeutral) across all POIs
loot_cls = unreal.load_class(None, '/Script/SkyburnProtocol.LootContainer')
crate_coords = [
    (-4500, 1200, 45), (-4500, 2000, 45), (-5200, 1600, 45), (-3800, 1600, 45),
    (-600, 4600, 45), (600, 4600, 45), (0, 3900, 45),
    (4600, 1400, 45), (5000, 2300, 45), (4200, 1900, 45),
    (-1100, -500, 45), (1300, -300, 45),
]
for idx, (lx, ly, lz) in enumerate(crate_coords):
    if loot_cls:
        lc = eas.spawn_actor_from_class(loot_cls, unreal.Vector(lx, ly, lz), unreal.Rotator(0, 0, (idx * 37) % 360))
        lc.set_actor_label(f'AW_LootCrate_{idx+1:02d}')
        lc.set_folder_path('Loot')
        mc = lc.get_component_by_class(unreal.StaticMeshComponent)
        if mc and mat_crate:
            mc.set_material(0, mat_crate)

# Extraction Point (North-East)
ext_cls = unreal.load_class(None, '/Script/SkyburnProtocol.ExtractionPoint')
if ext_cls:
    ex = eas.spawn_actor_from_class(ext_cls, unreal.Vector(3800, 4600, 20), unreal.Rotator(0, 0, 0))
    ex.set_actor_label('AW_ExtractionPoint')
    ex.set_folder_path('Extraction')
spawn_mesh('AW_Extract_Pad', 'Extraction', sm_cyl, unreal.Vector(3800, 4600, 10), unreal.Vector(16.0, 16.0, 0.2), mat=mat_deck)
elight = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(3800, 4600, 450))
elight.set_actor_label('AW_Extract_BeaconLight')
elight.set_folder_path('Extraction')
elight.light_component.set_light_color(unreal.LinearColor(0.25, 0.95, 0.55, 1.0))
elight.light_component.set_intensity(35000.0)
spawn_label('EXTRACTION ZONE', 'AW_ExtractLabel', 'Extraction', unreal.Vector(3800, 4600, 620), yaw=-135, size=130)

# Trader Spot (Fortified alcove west of landing pad)
trader_cls = unreal.load_class(None, '/Script/SkyburnProtocol.HomesteadVendorActor')
if trader_cls:
    tr = eas.spawn_actor_from_class(trader_cls, unreal.Vector(-1800, -2800, 40), unreal.Rotator(0, 0, 30))
    tr.set_actor_label('AW_FieldTrader')
    tr.set_folder_path('Trader')
spawn_mesh('AW_Trader_Shelter', 'Trader', sm_cube, unreal.Vector(-1950, -2800, 180), unreal.Vector(4.5, 6.0, 3.6), mat=mat_hangar)
spawn_label('FIELD TRADER', 'AW_TraderLabel', 'Trader', unreal.Vector(-1800, -2800, 420), yaw=90, size=80)

spawn_player_and_world('AW', unreal.Vector(-750, -3200, 110), '/Script/SkyburnProtocol.AshwakeGameMode')
les.save_current_level()
aw_count = len(eas.get_all_level_actors())

f"Built L_Homestead ({hs_count} actors) and L_Ashwake ({aw_count} actors) with heightmap landscapes, lighting, LUTs, plots, POIs, loot crates, extraction & trader!"
