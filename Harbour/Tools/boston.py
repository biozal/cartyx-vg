"""Build a separate Boston waterfront preview from the approved custom water study."""
import sys
from pathlib import Path
import unreal as u

tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent/'Tools'
sys.path.insert(0,str(tools))
from dock import root, props, E, M
import boston_mesh, counting_house

def import_doors():
    path=root+'/T_BostonDoors'
    src=str(tools.parent/'SourceArt/T_BostonDoors.png')
    task=props(u.AssetImportTask(),filename=src,destination_path=root,destination_name='T_BostonDoors',
               automated=True,replace_existing=True,replace_existing_settings=False,save=True,factory=u.TextureFactory())
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex=E.load_asset(path)
    assert tex, 'Failed to import '+src
    props(tex,srgb=True,compression_settings=u.TextureCompressionSettings.TC_DEFAULT)
    E.save_loaded_asset(tex,False)
    return tex

def material(name,source,lit=False,glass=False,street=False,sky_mpc=None):
    if E.does_asset_exist(root+'/'+name):
        m=E.load_asset(root+'/'+name)
        M.delete_all_material_expressions(m)
    else:
        m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    props(m,two_sided=True)
    if not lit:
        props(m,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    if glass:
        props(m,blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
    def node(kind,x,y,**args):
        return props(M.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**args)
    args=dict(Pos=node('WorldPosition',-1020,450),Clock=node('Time',-1020,620))
    if source!='BostonSky':
        args.update({k:node('TextureCoordinate',-1020,i*145,coordinate_index=i)
                     for i,k in enumerate(['Tile','Dimensions','Finish'])})
    if lit: args['Viewer']=node('CameraPositionWS',-1020,817)
    if source=='Room':
        args['Surface']=node('PixelNormalWS',-1020,780)
    if lit:
        args.update(Stone=node('TextureObject',-1020,-240,texture=E.load_asset(root+'/T_Greystone')),
                    Oak=node('TextureObject',-1020,-490,texture=E.load_asset(root+'/T_SaltOak')),
                    Doors=node('TextureObject',-1020,-740,texture=import_doors()))
    prefix=''
    if sky_mpc is not None:
        import sky
        if lit:
            args['SurfNorm']=node('VertexNormalWS',-1020,970)
            args.update(sky.bind_mpc(m,node,sky_mpc,[
                ('AmbientTint','AmbientTint'),
                ('FogTint','FogTint'),
                ('HorizonCol','HorizonColor'),
                ('LampAmt','LampFactor'),
                ('RainAmt','RainAmount'),
                ('SnowAmt','SnowAmount'),
            ],x=-1380,y=420,dy=105))
        elif source in ('Smoke','Window'):
            args.update(sky.bind_mpc(m,node,sky_mpc,[
                ('HorizonCol','HorizonColor'),
                ('FogTint','FogTint'),
                ('LampAmt','LampFactor'),
            ],x=-1380,y=420,dy=105))
    else:
        if lit:
            prefix=('float3 SurfNorm=float3(-1.,0.,0.);'
                    'float4 AmbientTint=float4(.038,.052,.082,1.);'
                    'float4 FogTint=float4(.043,.057,.135,1.);'
                    'float4 HorizonCol=float4(.148,.204,.305,1.);'
                    'float LampAmt=1.,RainAmt=0.,SnowAmt=0.;\n')
        elif source in ('Smoke','Window'):
            prefix=('float4 HorizonCol=float4(.148,.204,.305,1.);'
                    'float4 FogTint=float4(.043,.057,.135,1.);'
                    'float LampAmt=1.;\n')
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    outputs=[('Light',vec,'EMISSIVE_COLOR'),('Relief',vec,'NORMAL'),('FinishRoughness',one,'ROUGHNESS')] if lit else []
    if glass:
        outputs.append(('Veil',one,'OPACITY'))
    code=prefix+(tools/(source+'.hlsl')).read_text()
    if street:
        start=code.index('// A tiny room')
        end=code.index('} else if(id==8.)',start)
        code=code[:start]+(tools/'Shops.hlsl').read_text()+code[end:]
        code=code.replace('// The sky has', (tools/'Street.hlsl').read_text()+'\n// The sky has')
    n=node('Custom',-550,0,code=code,description=source,output_type=vec,
           inputs=[props(u.CustomInput(),input_name=k) for k in args],
           additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=t) for k,t,_ in outputs])
    for key,value in args.items():
        assert M.connect_material_expressions(value,'',n,key)
    for pin,_,dest in [('',vec,'BASE_COLOR' if lit else 'EMISSIVE_COLOR'),*outputs]:
        assert M.connect_material_property(n,pin,getattr(u.MaterialProperty,'MP_'+dest))
    if lit:
        assert M.connect_material_property(node('Constant',-250,640,r=.24),'',u.MaterialProperty.MP_SPECULAR)
    assert E.save_loaded_asset(m,False)
    return m

if __name__=='__main__':
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    dest=root+'/BostonWharf'
    if not E.does_asset_exist(dest):
        assert E.duplicate_asset(root+'/HarbourWater',dest)
    assert levels.load_level(dest)
    scene=actors.get_all_level_actors()
    def old(a):
        label=a.get_actor_label()
        if label.startswith(('SeaGate_','Boston_')):
            return True
        # Only the generated backdrop and Greystone city run in build.py.
        number=label.rsplit('_',1)[-1]
        return label.startswith('Dock_') and number.isdigit() and 2300<a.get_actor_location().x<4000 and 394<=int(number)<=764
    old_set=[a for a in scene if old(a)]
    assert old_set and actors.destroy_actors(old_set)
    for a in actors.get_all_level_actors():
        label=a.get_actor_label()
        if label.startswith('Dock_View_'):
            a.set_actor_location_and_rotation(u.Vector(-2940,0,1230),u.Rotator(0,-13.48,0),False,True)
            props(a.camera_component,field_of_view=47.5)
            levels.set_level_viewport_camera_info(a.get_actor_location(),a.get_actor_rotation(),'None')
        elif label.startswith('Dock_SeaMist_'):
            c=a.get_component_by_class(u.ExponentialHeightFogComponent)
            c.set_start_distance(4000)
            c.set_fog_density(.046)
            c.set_fog_inscattering_color(u.LinearColor(.067,.102,.225,1))
        elif label.startswith('Fleet_'):
            y={'Fleet_Customs':-1460,'Fleet_Cutter':1850,'Fleet_Trader':-2650}[label]
            p=a.get_actor_location()
            p.y=y
            a.set_actor_location(p,False,True)
            a.static_mesh_component.set_default_custom_primitive_data_float(1,float(y))
    def place(name,geometry,mat,shadows=True):
        mesh=geometry.build('SM_Boston'+name)
        actor=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,0))
        actor.set_actor_label('Boston_'+name)
        c=actor.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_material(0,mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(shadows)
        if not shadows:
            return
        # The grazing key is isolated from the party, water and ships.
        props(c,lighting_channels=u.LightingChannels(False,True,False),cast_shadow_as_two_sided=True)
    mat=material('M_Boston','Boston',lit=True)
    for name,fn in [('Customs',counting_house.office),('LongWharf',boston_mesh.wharf),('Town',boston_mesh.town)]:
        place(name,fn(),mat)
    place('Rooms',counting_house.rooms(),material('M_BostonRooms','Room'),False)
    place('Glass',counting_house.panes(),material('M_BostonPanes','Window',glass=True),False)
    place('Evening',boston_mesh.sky(),material('M_BostonEvening','BostonSky'),False)
    key=actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,1180),u.Rotator(0,-33,61))
    key.set_actor_label('Boston_Moon')
    sun=key.light_component
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    props(sun,lighting_channels=u.LightingChannels(False,True,False),
          dynamic_shadow_distance_movable_light=11200.,dynamic_shadow_cascades=4,
          cascade_distribution_exponent=1.28,shadow_bias=.26,shadow_slope_bias=.35)
    sun.set_light_color(u.LinearColor(.57,.69,1,1))
    sun.set_intensity(3.55)
    sun.set_cast_shadows(True)
    for i,(x,y,z,power,r) in enumerate(boston_mesh.lights):
        a=actors.spawn_actor_from_class(u.PointLight,u.Vector(x,y,z))
        a.set_actor_label('Boston_Lamp'+str(i))
        c=a.light_component
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_intensity_units(u.LightUnits.CANDELAS)
        c.set_intensity(power*.52 if i<2 else power*1.25)
        c.set_light_color(u.LinearColor(1,.46,.158,1))
        c.set_attenuation_radius(r)
        c.set_source_radius(12)
        # Position the local key just behind the lamp casing to keep its own
        # opaque lantern mesh from blocking all illumination toward the wall.
        if i<2:
            a.set_actor_location(u.Vector(171,y,z),False,True)
        props(c,lighting_channels=u.LightingChannels(True,True,False),shadow_bias=.32)
        c.set_cast_shadows(i<2)
    assert levels.save_current_level()
    u.log('BOSTON ready '+dest)
