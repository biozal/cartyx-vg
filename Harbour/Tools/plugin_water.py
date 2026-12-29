"""Build a separate harbour with the Water plugin's native tiled surface and waves."""
from pathlib import Path
import sys
import unreal as u
sys.path.insert(0,str(Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'))
from framing import frame_harbour
from footing import ground_cast
from harbour_fish import spawn_school, sea_state

E = u.EditorAssetLibrary
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
root = '/Game/Study/'
level = root + 'HarbourPlugin'
center = u.Vector(1150,0,-100)

def configure(obj, **values):
    for k,v in values.items():
        obj.set_editor_property(k,v)
    return obj

if not E.does_asset_exist(level):
    assert E.duplicate_asset(root+'HarbourWater',level)
assert levels.load_level(level)
scene = actors.get_all_level_actors()
# Preserve the set and camera. Replace only our water actors on each rebuild.
remove = [a for a in scene if a.get_actor_label().startswith(('Dock_TidalWater_', 'Tide_Plugin_', 'Harbour_WaveControl'))]
assert remove
actors.destroy_actors(remove)
zone = actors.spawn_actor_from_class(u.WaterZone,center)
zone.set_actor_label('Tide_Plugin_Zone')
configure(zone,zone_extent=u.Vector2D(12288,12288),render_target_resolution=u.IntPoint(1024,1024))
configure(zone.water_mesh,tile_size=1024.,tessellation_factor=6,lod_scale=2.)
lake = actors.spawn_actor_from_class(u.WaterBodyLake,center)
lake.set_actor_label('Tide_Plugin_Basin')
comp = lake.get_water_body_component()
configure(comp,affects_landscape=False,target_wave_mask_depth=55.)
comp.set_water_zone_override(zone)
spline = lake.get_water_spline()
spline.set_spline_points([u.Vector(x,y,0) for x,y in [(-3400,-3600),(3400,-3600),(3400,3600),(-3400,3600)]],u.SplineCoordinateSpace.LOCAL,True)
spline.set_closed_loop(True,True)
waves = u.GerstnerWaterWaves(outer=lake)
gen = u.GerstnerWaterWaveGeneratorSimple(outer=waves)
configure(gen,num_waves=10,seed=151,randomness=.72,min_wavelength=82.,max_wavelength=460.,
          min_amplitude=.10,max_amplitude=1.55,wind_angle_deg=18.,direction_angular_spread_deg=78.,
          large_wave_steepness=.065,small_wave_steepness=.14)
configure(waves,gerstner_wave_generator=gen)
lake.set_water_waves(waves)
# Keep the plugin's shader graph and textures. Only override exposed instance parameters.
M = u.MaterialEditingLibrary
mat_name = 'MI_HarbourLake'
if E.does_asset_exist(root+mat_name):
    mat = E.load_asset(root+mat_name)
else:
    mat = u.AssetToolsHelpers.get_asset_tools().create_asset(mat_name,root[:-1],
          u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
parent = u.load_asset('/Water/Materials/WaterSurface/Water_Material_Lake')
assert parent
M.set_material_instance_parent(mat,parent)
for param,value in {
    'Default Near Water Scale': 235.,
    'Default Near Normal Strength': .16,
    'Water Roughness': .115,
    'Water Fresnel Roughness': .16,
    'Water Specular': .205,
    'Water Fresnel Specular': .205,
}.items():
    assert M.set_material_instance_scalar_parameter_value(mat,param,value),param
for param,value in {
    'Absorption': (19.,215.,280.,7.5),
    'Scattering': (.58,1.3,1.,.62),
}.items():
    assert M.set_material_instance_vector_parameter_value(mat,param,u.LinearColor(*value)),param
M.update_material_instance(mat)
assert E.save_loaded_asset(mat,False)
comp.set_water_material(mat)
assert any(c.static_mesh for c in lake.get_components_by_class(u.StaticMeshComponent)
           if c.get_name() == 'WaterInfoMeshComponent'), 'No water info mesh, build with rendering enabled' 
u.log(f'BASIN {comp.get_water_material()} {len(waves.gerstner_waves)} waves, max height {waves.max_wave_height}')
assert len(waves.gerstner_waves)==10
ground_cast(actors,frame_harbour(actors,levels))
spawn_school(actors,sea_state(),plugin=True)
from dock import install_dock
install_dock(actors)
from gate import install_gate
install_gate(actors)
from fleet import install_fleet
install_fleet(actors)
from glazing import install_windows
install_windows(actors)
assert levels.save_current_level()
u.log('BASIN ready '+level)
