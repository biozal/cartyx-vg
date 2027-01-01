"""Author the water study in Unreal. The original Harbour level stays available."""
from pathlib import Path
import unreal as u

E = u.EditorAssetLibrary
M = u.MaterialEditingLibrary
root = '/Game/Study/'
level = root+'HarbourWater'
source = root+'Harbour'
code_dir = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'

def props(obj, **args):
    for key, value in args.items():
        obj.set_editor_property(key,value)
    return obj

def build_mesh():
    path = root+'SM_TidalGrid'
    if E.does_asset_exist(path):
        return E.load_asset(path)
    grid = u.GeometryScript_Primitives.append_rectangle_xy(
        u.DynamicMesh(),u.GeometryScriptPrimitiveOptions(),u.Transform(),4100,4800,288,254)
    m,status = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        grid,path,u.GeometryScriptCreateNewStaticMeshAssetOptions())
    assert m, str(status)
    E.save_loaded_asset(m,False)
    u.log('TIDE grid '+str(status))
    return m

def material(state):
    path=root+'M_HarbourTide'
    if E.does_asset_exist(path):
        mat = E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_HarbourTide',root[:-1],u.Material,u.MaterialFactoryNew())
    mode=next(getattr(u.RefractionMode,x) for x in dir(u.RefractionMode) if x.startswith('RM_') and 'OFFSET' in x and 'PIXEL' not in x)
    props(mat, tangent_space_normal=False,refraction_method=mode,shading_model=u.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    def node(kind,x,y,**args):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**args)
    def param(key,value,y):
        return node('ScalarParameter',-1250,y,parameter_name=key,default_value=value)
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    loc=node('WorldPosition',-1350,-470,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    time=node('Time',-1350,-260)
    shared=dict(Pos=loc,Clock=time,**harbour_fish.controls(mat,state))
    def shader(file,y,inputs,outputs):
        prefix=('float4 MidCol=float4(.036,.082,.184,1.);float4 HorizonCol=float4(.148,.204,.305,1.);'
                'float4 SunGlowCol=float4(.285,.175,.075,.85);float LampAmt=1.,RainAmt=0.,SnowAmt=0.;'
                'float FrontPostX=-202.,NearEdgeX=-228.,NearLampX=-192.;\n') if file=='Surface.hlsl' else ''
        src=(code_dir/'Swell.hlsl').read_text()+'\n'+prefix+(code_dir/file).read_text()
        shader=node('Custom',-720,y,description=file,code=src,output_type=vec,
                    inputs=[props(u.CustomInput(),input_name=k) for k in inputs],
                    additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=v) for k,v in outputs])
        for name,out in inputs.items():
            assert M.connect_material_expressions(out,'',shader,name),name
        return shader
    def connect(s,output,prop):
        assert M.connect_material_property(s,output,getattr(u.MaterialProperty,'MP_'+prop)),prop
    vertical=shader('Displace.hlsl',-450,shared,[])
    connect(vertical,'','WORLD_POSITION_OFFSET')
    surface=shader('Surface.hlsl',50,dict(shared,
        LampY=node('Constant2Vector',-1250,925,r=NEAR_LAMPS_Y[0],g=NEAR_LAMPS_Y[1]),
        Eye=node('CameraPositionWS',-1250,260), Chop=param('Short ripples',1,410),
        FoamStrength=param('Sea foam',1,575),Glints=param('Lamp shimmer',1,740)),
        [('WaveNormal',vec),('Radiance',vec),('Rough',one),('Bend',u.CustomMaterialOutputType.CMOT_FLOAT2)])
    for pin,slot in [('', 'BASE_COLOR'),('WaveNormal','NORMAL'),('Radiance','EMISSIVE_COLOR'),('Rough','ROUGHNESS'),('Bend','REFRACTION')]:
        connect(surface,pin,slot)
    connect(node('Constant',-240,410,r=.22),'','SPECULAR')
    connect(node('Constant',-240,500,r=.045),'','OPACITY')
    # Coefficients per centimetre. Red is absorbed most rapidly.
    volume=node('SingleLayerWaterMaterialOutput',-90,910)
    density=node('CollectionParameter',-1010,1250,collection=state,parameter_name='Water density')
    def coefficient(i,values):
        n=node('Constant3Vector',-585,915+155*i,constant=u.LinearColor(*values,1))
        if i<2:
            mul=node('Multiply',-325,930+155*i)
            assert M.connect_material_expressions(n,'',mul,'A')
            assert M.connect_material_expressions(density,'',mul,'B')
            n=mul
        name=M.get_material_expression_input_names(volume)[i]
        assert M.connect_material_expressions(n,'',volume,name)
    coefficient(0,(.00022,.0011,.00115))
    coefficient(1,(.013,.0048,.0041))
    coefficient(3,(.8,.96,1.0))
    assert E.save_loaded_asset(mat,False)
    u.log('TIDE saved material')
    return mat

import sys
sys.path.insert(0,str(code_dir))
import harbour_fish
from quay_layout import NEAR_LAMPS_Y

if __name__=='__main__':
    state=harbour_fish.sea_state()
    mesh = build_mesh()
    tide = material(state)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    if not E.does_asset_exist(level):
        assert E.duplicate_asset(source,level)
    assert levels.load_level(level)
    from framing import frame_harbour
    camera=frame_harbour(actors,levels)
    from footing import ground_cast
    ground_cast(actors,camera)
    oceans = [x for x in actors.get_all_level_actors() if x.get_actor_label().startswith('Dock_TidalWater_')]
    assert len(oceans)==1
    ocean=oceans[0]
    ocean.set_actor_scale3d(u.Vector(1,1,1))
    ocean.set_actor_location(u.Vector(735,0,-100),False,True)
    comp=ocean.static_mesh_component
    comp.set_static_mesh(mesh)
    comp.set_material(0,tide)
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    props(comp, bounds_scale=1.12)
    harbour_fish.spawn_school(actors,state)
    from wave_key import install
    install(actors)
    from dock import install_dock
    install_dock(actors)
    from gate import install_gate
    install_gate(actors)
    from fleet import install_fleet
    install_fleet(actors)
    from glazing import install_windows
    install_windows(actors)
    assert levels.save_current_level()
    u.log('TIDE ready '+level)
