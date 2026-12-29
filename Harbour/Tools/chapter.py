"""Build BostonChapter without changing the approved BostonWharf study."""
from pathlib import Path
import sys
import unreal as u
tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent/'Tools'
sys.path.insert(0,str(tools))
import boston, ward, workrooms, berth, signs, counting_house
from dock import root, props, E, M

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
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    leaf=node('Custom',-542,0,code=(tools/'Leaves.hlsl').read_text(),output_type=vec,
              inputs=[props(u.CustomInput(),input_name=k) for k in args],
              additional_outputs=[props(u.CustomOutput(),output_name='Cut',output_type=one),
                                  props(u.CustomOutput(),output_name='Glint',output_type=vec)])
    for k,v in args.items(): assert M.connect_material_expressions(v,'',leaf,k)
    for pin,slot in [('', 'BASE_COLOR'),('Cut','OPACITY_MASK'),('Glint','EMISSIVE_COLOR')]:
        assert M.connect_material_property(leaf,pin,getattr(u.MaterialProperty,'MP_'+slot))
    sway=node('Custom',-499,521,output_type=vec,inputs=[props(u.CustomInput(),input_name=k) for k in ['W','T']],
              code='float g=sin(.021*W.y+T*1.09)+.3*sin(.023*W.x+T*2.76); return float3(0.,3.2*g,1.8*g)*saturate(W.z/510.);')
    for arg,op,y in [('W','WorldPosition',521),('T','Time',692)]:
        assert M.connect_material_expressions(node(op,-960,y),'',sway,arg)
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
             Phase=node('ScalarParameter',-1220,580,parameter_name='Frame',default_value=0.))
    uv=node('Custom',-850,0,output_type=u.CustomMaterialOutputType.CMOT_FLOAT2,
        inputs=[props(u.CustomInput(),input_name=k) for k in inp],code='''
        float2 uv=clamp(float2(.5,.5)+(W.yz-Centre.yz)/float2(SpanY,-SpanZ),.002,.998);
        return (float2(fmod(Phase,Columns),floor(Phase/Columns))+uv)/float2(Columns,Rows);
        ''')
    for k,v in inp.items(): assert M.connect_material_expressions(v,'',uv,k)
    art=node('TextureSampleParameter2D',-510,40,parameter_name='Strip',texture=E.load_asset(root+'/knight'))
    assert M.connect_material_expressions(uv,'',art,'UVs')
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    args={'Paint':(art,''),'Code':(art,'A'),**{k:(inp[k],'') for k in ('W','Centre','SpanZ','SpanY')}}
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
mat=boston.material('M_ChapterStreet','Boston',lit=True,street=True)
customs_geom=counting_house.office(with_sign=False)
signs.mount_lintel(customs_geom,138,counting_house.Y0,264,186,70,'customs',core_h_frac=0.50,core_w_frac=0.88,corbels=False)
place('Customs',customs_geom,scene['Boston_LongWharf'].static_mesh_component.get_material(0))
for name,fn in [('Wharf',ward.harbour),('Streets',ward.street),('Market',ward.market),('Square',ward.square),
                ('Common',ward.common),('Hillside',ward.hillside)]:
    place(name,fn(),mat)
for i,name in enumerate(['Loft','Inn','Printer']):
    place(name,workrooms.interior(i),mat)
place('Signs',signs.faces,signs.material(tools))
place('Leaves',ward.leaves,foliage())
place('Chimneys',ward.smoke,boston.material('M_ChapterVapour','Smoke',glass=True),lit=False)
props(scene['Boston_Moon'].light_component,forward_shading_priority=1)
berth.install(actors,scene,place)
for side in (-1,1):
    for part in ('Deck','Piles'):
        base=scene['Timber_'+part].static_mesh_component
        c=place(part+str(side),base.static_mesh,base.get_material(0),(0,2920*side,0))
        props(c,lighting_channels=u.LightingChannels(True,False,False))
    # Match the original water grid. The tide displacement uses world coordinates.
    tide=next(v for k,v in scene.items() if k.startswith('Dock_TidalWater_')).static_mesh_component
    c=place('Tide'+str(side),tide.static_mesh,tide.get_material(0),(735,4800*side,-100),lit=False)
    props(c,bounds_scale=1.12)
    for part,delta in [('LongWharf',7400),('Town',9700)]:
        base=scene['Boston_'+part].static_mesh_component
        place(part+str(side),base.static_mesh,base.get_material(0),(berth.CHANNEL,side*delta,0))
base=scene['Boston_Evening'].static_mesh_component
for j in (-1,1): place('Evening'+str(j),base.static_mesh,base.get_material(0),(berth.CHANNEL,j*15295,0),lit=False)
base=scene['Boston_Town'].static_mesh_component
place('HighTown',base.static_mesh,base.get_material(0),(berth.CHANNEL,19400,0))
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

