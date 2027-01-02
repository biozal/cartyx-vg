"""Build BostonChapter without changing the approved BostonWharf study."""
from pathlib import Path
import sys
import unreal as u
tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent/'Tools'
sys.path.insert(0,str(tools))
import boston, ward, workrooms, berth, signs, counting_house, sky, timber_mesh
from dock import root, props, E, M
from quay_layout import NEAR_LAMPS_Y

# Widen Long Wharf by 340 cm toward the camera (-X) so players and NPCs pass cargo crates comfortably.
PIER_NEAR_X = -568.0
PIER_WIDEN = -228.0 - PIER_NEAR_X  # 340.0 cm
PIER_NEAR_LAMP_X = PIER_NEAR_X + 36.0  # -532.0 cm

actors=u.get_editor_subsystem(u.EditorActorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
dest=root+'/BostonChapter'
if not E.does_asset_exist(dest):
    assert E.duplicate_asset(root+'/BostonWharf',dest)
assert levels.load_level(dest)
old=('Chapter_','Boston_Customs','Fleet_','BootShadow_','Dock_knight_','Dock_paladin_','Dock_rogue_','Dock_mage_','Dock_Arcane_')
scene=actors.get_all_level_actors()
discard=[a for a in scene if a.get_actor_label().startswith(old) or
         a.get_actor_label().startswith('Dock_Lamp_') and abs(a.get_actor_location().x+107)<1]
if discard: assert actors.destroy_actors(discard)
scene={a.get_actor_label():a for a in actors.get_all_level_actors()}
sky_mpc=sky.sky_state()
def place(name,geom,mat,loc=(0,0,0),scale=(1,1,1),lit=True):
    mesh=geom.build('SM_Chapter'+name) if isinstance(geom,ward.Wharf) else geom
    actor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*loc))
    actor.set_actor_label('Chapter_'+name)
    actor.set_actor_scale3d(u.Vector(*scale))
    c=actor.static_mesh_component
    c.set_static_mesh(mesh)
    c.set_material(0,mat)
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_cast_shadow(lit)
    if lit:
        props(c,lighting_channels=u.LightingChannels(False,True,False),cast_shadow_as_two_sided=True)
    return c

def foliage():
    name='M_ChapterLeaves'
    m=E.load_asset(root+'/'+name) if E.does_asset_exist(root+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    props(m,two_sided=True,blend_mode=u.BlendMode.BLEND_MASKED)
    def node(kind,x,y,**values):
        return props(M.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**values)
    args={key:node('TextureCoordinate',-940,i*152,coordinate_index=i)
          for i,key in enumerate(('Tile','Dimensions','Finish'))}
    args.update(sky.bind_mpc(m,node,sky_mpc,[('AmbientTint','AmbientTint'),('SnowAmt','SnowAmount')],x=-1260,y=180,dy=110))
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    leaf=node('Custom',-542,0,code=(tools/'Leaves.hlsl').read_text(),output_type=vec,
              inputs=[props(u.CustomInput(),input_name=k) for k in args],
              additional_outputs=[props(u.CustomOutput(),output_name='Cut',output_type=one),
                                  props(u.CustomOutput(),output_name='Glint',output_type=vec)])
    for k,v in args.items(): assert M.connect_material_expressions(v,'',leaf,k)
    for pin,slot in [('', 'BASE_COLOR'),('Cut','OPACITY_MASK'),('Glint','EMISSIVE_COLOR')]:
        assert M.connect_material_property(leaf,pin,getattr(u.MaterialProperty,'MP_'+slot))
    sway=node('Custom',-499,521,output_type=vec,inputs=[props(u.CustomInput(),input_name=k) for k in ['W','T','Wind']],
              code='float w=.75+Wind*.85; float g=sin(.021*W.y+T*1.09*w)+.3*sin(.023*W.x+T*2.76*w); return float3(0.,3.2*g*w,1.8*g*w)*saturate(W.z/510.);')
    for arg,op,y in [('W','WorldPosition',521),('T','Time',692)]:
        assert M.connect_material_expressions(node(op,-960,y),'',sway,arg)
    assert M.connect_material_expressions(node('CollectionParameter',-960,840,collection=sky_mpc,parameter_name='WindStrength'),'',sway,'Wind')
    assert M.connect_material_property(sway,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    assert E.save_loaded_asset(m,False)
    return m

def traveler(deck=False):
    # One upright quad. Animated actors have three rows of eight poses.
    name='M_ChapterDeckhand' if deck else 'M_ChapterTraveler'
    m=E.load_asset(root+'/'+name) if E.does_asset_exist(root+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    props(m,two_sided=True,tangent_space_normal=False,blend_mode=u.BlendMode.BLEND_MASKED)
    def node(kind,x,y,**values):
        return props(M.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**values)
    inp=dict(W=node('WorldPosition',-1220,0,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),Centre=node('ObjectPositionWS',-1220,140),
             SpanY=node('ScalarParameter',-1220,290,parameter_name='Width',default_value=272.),
             SpanZ=node('ScalarParameter',-1220,425,parameter_name='Height',default_value=272.),
             Columns=node('ScalarParameter',-1220,716,parameter_name='Columns',default_value=8.),
             Rows=node('ScalarParameter',-1220,860,parameter_name='Rows',default_value=3.),
             Phase=node('ScalarParameter',-1220,580,parameter_name='Frame',default_value=0.),
             CamYaw=node('CollectionParameter',-1220,995,collection=sky_mpc,parameter_name='CameraYaw'))
    uv=node('Custom',-850,0,output_type=u.CustomMaterialOutputType.CMOT_FLOAT2,
        inputs=[props(u.CustomInput(),input_name=k) for k in inp],code='''
        float horiz=dot(W.xy-Centre.xy,float2(-sin(CamYaw),cos(CamYaw)));
        float2 uv=clamp(float2(.5,.5)+float2(horiz,W.z-Centre.z)/float2(SpanY,-SpanZ),.002,.998);
        return (float2(fmod(Phase,Columns),floor(Phase/Columns))+uv)/float2(Columns,Rows);
        ''')
    for k,v in inp.items(): assert M.connect_material_expressions(v,'',uv,k)
    art=node('TextureSampleParameter2D',-510,40,parameter_name='Strip',texture=E.load_asset(root+'/knight'))
    assert M.connect_material_expressions(uv,'',art,'UVs')
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    amb=node('CollectionParameter',-510,360,collection=sky_mpc,parameter_name='AmbientTint')
    args={'Paint':(art,''),'Code':(art,'A'),'AmbientTint':(amb,''),**{k:(inp[k],'') for k in ('W','Centre','SpanZ','SpanY')}}
    outputs=[('Cut',one,'OPACITY_MASK'),('Surface',vec,'NORMAL'),('Bounce',vec,'EMISSIVE_COLOR')]
    figure=node('Custom',-250,0,code=(tools/'Figure.hlsl').read_text(),output_type=vec,
        inputs=[props(u.CustomInput(),input_name=k) for k in args],
        additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=t) for k,t,_ in outputs])
    for k,(n,src) in args.items(): assert M.connect_material_expressions(n,src,figure,k)
    for src,_,target in [('',vec,'BASE_COLOR'),*outputs]:
        assert M.connect_material_property(figure,src,getattr(u.MaterialProperty,'MP_'+target))
    for y,v,k in [(480,.85,'ROUGHNESS'),(640,.13,'SPECULAR')]:
        assert M.connect_material_property(node('Constant',-224,y,r=v),'',getattr(u.MaterialProperty,'MP_'+k))
    if deck: berth.sailor_motion(m,node,inp['W'])
    assert E.save_loaded_asset(m,False)

traveler()
traveler(True)
signs.reset()
mat=boston.material('M_ChapterStreet','Boston',lit=True,street=True,sky_mpc=sky_mpc)
town_mat=boston.material('M_ChapterTown','Boston',lit=True,street=False,sky_mpc=sky_mpc)
panes_mat=boston.material('M_ChapterPanes','Window',glass=True,sky_mpc=sky_mpc)
deck_mat=sky.chapter_deck_material(sky_mpc)
water_mat=sky.chapter_water_material(sky_mpc, near_x=PIER_NEAR_X)
sky_dome_mat=sky.sky_dome_material(sky_mpc)
sun_mat=sky.sun_material(sky_mpc)
moon_mat=sky.moon_material(sky_mpc)
weather_mesh=sky.weather_mesh()
weather_mat=sky.weather_material(sky_mpc)

for name in ('Boston_LongWharf','Boston_Town'):
    scene[name].static_mesh_component.set_material(0,town_mat)
if 'Boston_Glass' in scene:
    scene['Boston_Glass'].static_mesh_component.set_material(0,panes_mat)
pier_meshes = {
    'Timber_Deck': timber_mesh.deck(PIER_NEAR_X).build('SM_ChapterPierDeck'),
    'Timber_Piles': timber_mesh.supports(PIER_NEAR_X).build('SM_ChapterPierPiles'),
}
for name, mesh in pier_meshes.items():
    if name in scene:
        comp = scene[name].static_mesh_component
        comp.set_static_mesh(mesh)
        comp.set_material(0, deck_mat)
# Widen the dark under-deck backing block to match the widened pier (idempotent).
if 'Dock_Oak0_0003' in scene:
    backing = scene['Dock_Oak0_0003']
    backing.set_actor_location(u.Vector(-PIER_WIDEN * 0.5, 0.0, -30.0), False, True)
    backing.set_actor_scale3d(u.Vector((438.0 + PIER_WIDEN) / 100.0, 29.20, 0.48))
# Shift the two foreground lantern assemblies onto the widened near-edge pedestals (idempotent).
for lamp_y in NEAR_LAMPS_Y:
    group = [
        a for a in actors.get_all_level_actors()
        if a.get_actor_label().startswith(('Dock_Iron_', 'Dock_Slate_', 'Dock_Brass_', 'Dock_Pane_', 'Dock_Lamp_'))
        and abs(a.get_actor_location().y - lamp_y) <= 20.0
        and a.get_actor_location().x < 0.0
        and 0.0 < a.get_actor_location().z < 260.0
    ]
    assert len(group) == 16, (lamp_y, [a.get_actor_label() for a in group])
    cur_x = next(a.get_actor_location().x for a in group if a.get_actor_label().startswith('Dock_Pane_'))
    dx = PIER_NEAR_LAMP_X - cur_x
    if abs(dx) > 0.1:
        for a in group:
            assert a.set_actor_location(a.get_actor_location() + u.Vector(dx, 0.0, 0.0), False, True)
# Keep foreground shoal fish swimming cleanly outside the widened pier edge (idempotent).
fish_lanes = (-545.0, -493.0, -580.0, -765.0, -710.0)
for idx in range(15):
    lbl = f'Shoal_Dace_{idx:02d}'
    if lbl in scene:
        base_lane = fish_lanes[idx] if idx < 5 else fish_lanes[(idx - 5) // 2]
        p = scene[lbl].get_actor_location()
        scene[lbl].set_actor_location(u.Vector(base_lane - PIER_WIDEN, p.y, p.z), False, True)
for label,a in scene.items():
    if label.startswith('Dock_TidalWater_'):
        a.static_mesh_component.set_material(0,water_mat)

customs_geom=counting_house.office(with_sign=False)
signs.mount_lintel(customs_geom,138,counting_house.Y0,264,186,70,'customs',core_h_frac=0.50,core_w_frac=0.88,corbels=False)
place('Customs',customs_geom,town_mat)
for name,fn in [('Wharf',ward.harbour),('Streets',ward.street),('Market',ward.market),('Square',ward.square),
                ('Common',ward.common),('Hillside',ward.hillside)]:
    place(name,fn(),mat)
for i,name in enumerate(['Loft','Inn','Printer','Church']):
    place(name,workrooms.interior(i),mat)
# Mount the imported Meshy Klosters Church Deep Relief on Boston Common (Y = 13747),
# replacing the procedural brick Meeting House so its twin spires face the Boston street (-X).
church_mesh_path='/Game/Study/Church/Meshy_AI_Klosters_Church_Deep_Relief_20261103_image-to-3d-texture/StaticMeshes/Meshy_AI_Klosters_Church_Deep_R_ef_20261103_image-to-3d-texture'
church_mesh=E.load_asset(church_mesh_path)
if church_mesh:
    # Disable Nanite on the imported GLB mesh so its standard PBR material renders cleanly without usage-flag warnings.
    try:
        ns=church_mesh.get_editor_property('nanite_settings')
        if ns.enabled:
            ns.enabled=False
            church_mesh.set_editor_property('nanite_settings',ns)
            church_mesh.build(False)
            E.save_loaded_asset(church_mesh,False)
    except Exception as exc:
        u.log_warning(f'Church nanite_settings note: {exc}')
    cs=10.4
    b=church_mesh.get_bounding_box()
    # Ground at Z=6 on the churchyard turf; Yaw=+90 puts the twin-spire grand front portal at X=940
    # facing -X down the flagstone walkway, with 300+ cm of open churchyard lawn, shrubs & trees on every side!
    church_actor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(940.+b.max.y*cs,13747.,(-b.min.z)*cs-4.))
    church_actor.set_actor_label('Chapter_KlostersChurch')
    church_actor.set_actor_rotation(u.Rotator(0.,0.,90.),False)
    church_actor.set_actor_scale3d(u.Vector(cs,cs,cs))
    cc=church_actor.static_mesh_component
    cc.set_static_mesh(church_mesh)
    cc.set_cast_shadow(True)
    cc.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    u.log(f'Mounted Klosters Church at X={church_actor.get_actor_location().x:.1f} Y=13747 Z={church_actor.get_actor_location().z:.1f} scale={cs}')
place('Signs',signs.faces,signs.material(tools))
place('Leaves',ward.leaves,foliage())
place('Chimneys',ward.smoke,boston.material('M_ChapterVapour','Smoke',glass=True,sky_mpc=sky_mpc),lit=False)
props(scene['Boston_Moon'].light_component,forward_shading_priority=1)
berth.install(actors,scene,place)
for side in (-1,1):
    for part in ('Deck','Piles'):
        base=scene['Timber_'+part].static_mesh_component
        c=place(part+str(side),base.static_mesh,deck_mat,(0,2920*side,0))
        props(c,lighting_channels=u.LightingChannels(True,False,False))
    # Match the original water grid. The tide displacement uses world coordinates.
    tide=next(v for k,v in scene.items() if k.startswith('Dock_TidalWater_')).static_mesh_component
    c=place('Tide'+str(side),tide.static_mesh,water_mat,(735,4800*side,-100),lit=False)
    props(c,bounds_scale=1.12)
    for part,delta in [('LongWharf',7400),('Town',9700)]:
        base=scene['Boston_'+part].static_mesh_component
        place(part+str(side),base.static_mesh,town_mat,(berth.CHANNEL,side*delta,0))
for label,a in scene.items():
    if label.startswith('Chapter_Channel'):
        a.static_mesh_component.set_material(0,water_mat)
# Replace the legacy flat sky panels & dark distance wall with the Title Screen's real 3D sky rig:
# SkyAtmosphere + VolumetricCloud + real-time SkyLight + 360-degree 3D Star/Sky Dome + real 3D Sun & 3D Moon spheres!
if 'Boston_Evening' in scene:
    be=scene['Boston_Evening']
    be.static_mesh_component.set_material(0,sky_dome_mat)
    be.set_actor_hidden_in_game(True)
    be.static_mesh_component.set_visibility(False)
for label,a in scene.items():
    if label.startswith('Dock_Distance_'):
        a.set_actor_hidden_in_game(True)
        a.static_mesh_component.set_visibility(False)
    if label.startswith('Dock_SeaMist_'):
        a.get_component_by_class(u.ExponentialHeightFogComponent).set_fog_cutoff_distance(13400.)
    if label.startswith('Dock_Moon'):
        props(a.light_component,forward_shading_priority=0)

atmo=actors.spawn_actor_from_class(u.SkyAtmosphere,u.Vector(0,0,0))
atmo.set_actor_label('Chapter_SkyAtmosphere')
ac=atmo.get_component_by_class(u.SkyAtmosphereComponent)
if ac:
    ac.set_rayleigh_scattering_scale(0.033)
    ac.set_mie_scattering_scale(0.0018)

vc=actors.spawn_actor_from_class(u.VolumetricCloud,u.Vector(0,0,0))
vc.set_actor_label('Chapter_VolumetricClouds')
vcc=vc.get_component_by_class(u.VolumetricCloudComponent)
if vcc:
    vcc.set_layer_bottom_altitude(4.5)
    vcc.set_layer_height(3.2)

sky_light=actors.spawn_actor_from_class(u.SkyLight,u.Vector(0,0,1600))
sky_light.set_actor_label('Chapter_SkyLight')
sky_light.tags=[u.Name('BostonSkyLight')]
slc=sky_light.light_component
slc.set_mobility(u.ComponentMobility.MOVABLE)
slc.set_intensity(0.45)
slc.set_light_color(u.LinearColor(0.48,0.62,0.92,1.0))
props(slc,real_time_capture=True,source_type=u.SkyLightSourceType.SLS_CAPTURED_SCENE)

sphere=E.load_asset('/Engine/BasicShapes/Sphere')
assert sphere,'Missing /Engine/BasicShapes/Sphere'

dome_c=place('SkyDome',sphere,sky_dome_mat,(0,0,0),scale=(1400,1400,1400),lit=False)
dome_c.set_mobility(u.ComponentMobility.MOVABLE)
props(dome_c,bounds_scale=4.0)
dome_c.get_owner().tags=[u.Name('BostonSkyDome')]

sun_c=place('Sun3D',sphere,sun_mat,(18760,0,900),scale=(5.6,5.6,5.6),lit=False)
sun_c.set_mobility(u.ComponentMobility.MOVABLE)
props(sun_c,bounds_scale=3.0)
sun_c.get_owner().tags=[u.Name('BostonSun3D')]

moon_c=place('Moon3D',sphere,moon_mat,(18760,-2000,900),scale=(7.2,7.2,7.2),lit=False)
moon_c.set_mobility(u.ComponentMobility.MOVABLE)
props(moon_c,bounds_scale=3.0)
moon_c.get_owner().tags=[u.Name('BostonMoon3D')]

# Real atmospheric celestial rim light aligned colinearly with the active 3D Sun / 3D Moon sphere:
# drives SkyAtmosphere scattering, VolumetricCloud silver-lining, and specular harbor water reflections!
rim=actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,1800),u.Rotator(-14.0,-165.0,0.0))
rim.set_actor_label('Chapter_CelestialRimLight')
rim.tags=[u.Name('BostonCelestialRim')]
rc=rim.light_component
rc.set_mobility(u.ComponentMobility.MOVABLE)
rc.set_intensity(0.75)
rc.set_light_color(u.LinearColor(0.66,0.80,1.0,1.0))
props(rc,cast_shadows=False,atmosphere_sun_light=True,forward_shading_priority=2,
      lighting_channels=u.LightingChannels(True,True,False))
w_comp=place('Weather',weather_mesh,weather_mat,(0,0,0),lit=False)
w_comp.set_mobility(u.ComponentMobility.MOVABLE)
props(w_comp,bounds_scale=1.6)
props(w_comp.get_owner(),tags=['BostonWeather'])
base=scene['Boston_Town'].static_mesh_component
place('HighTown',base.static_mesh,town_mat,(berth.CHANNEL,19400,0))
for i,(x,y,z,power,radius) in enumerate(ward.lamps):
    a=actors.spawn_actor_from_class(u.PointLight,u.Vector(x,y,z))
    a.set_actor_label('Chapter_Lamp_%02d'%i)
    c=a.light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity_units(u.LightUnits.CANDELAS)
    c.set_intensity(power)
    c.set_light_color(u.LinearColor(1,.455,.148,1))
    c.set_attenuation_radius(radius)
    c.set_source_radius(14)
    c.set_cast_shadows(False)
    props(c,lighting_channels=u.LightingChannels(True,True,False))
cam=next(a for label,a in scene.items() if label.startswith('Dock_View_'))
props(cam.camera_component,constrain_aspect_ratio=False)
levels.set_level_viewport_camera_info(cam.get_actor_location(),cam.get_actor_rotation(),'None')
actors.select_nothing()
assert levels.save_current_level()
u.log('CHAPTER ready '+dest)

