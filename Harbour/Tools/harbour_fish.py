"""Author a small school of low-poly, vertex-animated harbour fish."""
import math
from pathlib import Path
import unreal as u

E = u.EditorAssetLibrary
M = u.MaterialEditingLibrary
root = '/Game/Study/'
code = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'

def props(obj, **values):
    for key,value in values.items():
        obj.set_editor_property(key,value)
    return obj

def create(name, cls, factory):
    return u.AssetToolsHelpers.get_asset_tools().create_asset(name,root[:-1],cls,factory())

def sea_state():
    name = 'MPC_HarbourTide'
    if E.does_asset_exist(root+name):
        return E.load_asset(root+name)
    state = create(name,u.MaterialParameterCollection,u.MaterialParameterCollectionFactoryNew)
    scalars = [props(u.CollectionScalarParameter(),parameter_name=k,default_value=v)
               for k,v in [('Current speed',.54),('Swell height',.58),('Long swell cm',0.),('Water density',.82)]]
    props(state,scalar_parameters=scalars)
    assert E.save_loaded_asset(state,False)
    return state

def controls(mat,state):
    inputs = {}
    for i,(arg,name) in enumerate([('Speed','Current speed'),('Height','Swell height'),('Roll','Long swell cm')]):
        inputs[arg] = props(M.create_material_expression(mat,u.MaterialExpressionCollectionParameter,-1230,-135+i*130),
                            collection=state,parameter_name=name)
    return inputs

def fish_mesh():
    name = 'SM_HarbourDace'
    if E.does_asset_exist(root+name):
        return E.load_asset(root+name)
    pts,uv,tri = [],[],[]
    def point(x,y,z,s,v):
        pts.append(u.Vector(x,y,z))
        uv.append(u.Vector2D(s,v))
        return len(pts)-1
    def face(a,b,c):
        tri.append(u.IntVector(a,b,c))
    def fin(points,kind):
        ids = [point(x,y,z,(24-y)/49,kind+.15*i) for i,(x,y,z) in enumerate(points)]
        for i in range(1,len(ids)-1):
            face(ids[0],ids[i],ids[i+1])
    # Elliptical cross-sections from snout to caudal peduncle, measured in cm.
    rings=[(24,.35,.42,-.15),(22,2.35,2.3,.15),(18,3.9,4.25,.45),
           (12,4.7,5.35,.5),(5,4.85,5.65,.25),(-2,4.1,4.95,.05),
           (-8,2.68,3.5,-.1),(-13,1.56,2.05,0),(-16,.95,1.75,.12)]
    sides=12
    for j,(y,w,h,z) in enumerate(rings):
        for i in range(sides):
            a=math.tau*i/sides
            point(w*math.cos(a),y,z+h*math.sin(a),(24-y)/49,.5+.49*math.sin(a))
            if j:
                a0=j*sides+i
                b0=j*sides+(i+1)%sides
                face(a0-sides,b0-sides,a0)
                face(a0,b0-sides,b0)
    for i in range(1,sides-1):
        face(0,i+1,i)
        last=(len(rings)-1)*sides
        face(last,last+i,last+i+1)
    # Forked caudal fin, dorsal and anal fins and paired pectorals.
    for sign in [-1,1]:
        fin([(0,-14,0),(0,-15,1.9*sign),(0,-21,5.7*sign),(0,-25,6.8*sign),(0,-21,0)],1.2)
        fin([(sign*3.6,13,0),(sign*6.5,10,-.9),(sign*10,3,-2.5),(sign*7,2,-2.9),(sign*3.7,7,-2)],1.2)
        fin([(sign*2,1,-3),(sign*4,-5,-5.9),(sign*1.2,-4,-3)],1.2)
    fin([(0,9,5),(0,3,9),(0,-4,6),(0,-7,3)],1.2)
    fin([(0,-4,-4),(0,-11,-5.5),(0,-10,-2)],1.2)
    buffers=props(u.GeometryScriptSimpleMeshBuffers(),vertices=pts,uv0=uv,triangles=tri)
    dyn,_=u.GeometryScript_MeshEdits.append_buffers_to_mesh(u.DynamicMesh(),buffers)
    mesh,result=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(
        dyn,root+name,u.GeometryScriptCreateNewStaticMeshAssetOptions())
    assert mesh, str(result)
    E.save_loaded_asset(mesh,False)
    u.log(f'SHOAL built {len(tri)} triangles')
    return mesh

def fish_material(state):
    name='M_HarbourDace'
    if E.does_asset_exist(root+name):
        mat=E.load_asset(root+name)
        M.delete_all_material_expressions(mat)
    else:
        mat=create(name,u.Material,u.MaterialFactoryNew)
    props(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,two_sided=True)
    def node(kind,x,y,**kw):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kw)
    def program(src,y,inputs,slot):
        n=node('Custom',-570,y,code=src,description=slot,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3,
               inputs=[props(u.CustomInput(),input_name=k) for k in inputs])
        for key,out in inputs.items():
            assert M.connect_material_expressions(out,'',n,key),key
        assert M.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+slot))
    uv=node('TextureCoordinate',-1470,-405)
    args=controls(mat,state)
    args.update(Vertex=node('WorldPosition',-1510,-665,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),
                Centre=node('ObjectPositionWS',-1200,-660),Clock=node('Time',-1200,-370),UV=uv)
    for i,k in enumerate(['Start','Pace','Seed','RestDepth','Size','Copper','FollowSwell']):
        args[k]=node('ScalarParameter',-1510,145+i*133,parameter_name=k,default_value=1.,
                     use_custom_primitive_data=True,primitive_data_index=i)
    copper=args.pop('Copper')
    src=(code/'Swim.hlsl').read_text().replace('// SAMPLE_SURFACE',(code/'Swell.hlsl').read_text())
    program(src,-500,args,'WORLD_POSITION_OFFSET')
    program((code/'Scales.hlsl').read_text(),410,dict(UV=uv,Copper=copper,
            Brightness=node('ScalarParameter',-895,715,parameter_name='Fish brightness',default_value=.62)),'EMISSIVE_COLOR')
    assert E.save_loaded_asset(mat,False)
    return mat

def spawn_school(actors,state,plugin=False):
    old=[a for a in actors.get_all_level_actors() if a.get_actor_label().startswith('Shoal_Dace_')]
    if old:
        actors.destroy_actors(old)
    mesh=fish_mesh()
    mat=fish_material(state)
    # X lane, distance along route, speed, swim phase, depth, length scale, copper tint.
    # Stagger the shoals so the harbour stays populated as they return behind the camera.
    fish=[(-545,-176,48,.11,17,1.03,.91),(-493,-254,48,.69,19,.80,.39),
          (-580,-301,48,1.18,21,.71,.17),(-765,-515,-41,4.24,16,.94,.12),
          (-710,-590,-41,5.12,21,.82,.03)]
    for lane,at,pace,seed,depth,size,copper in list(fish):
        for j in (1,2):
            fish.append((lane,at+2290*j,pace,seed+j*2.17,depth,size,copper))
    for i,(lane,at,pace,seed,depth,size,copper) in enumerate(fish):
        obj=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(lane,0,-100))
        obj.set_actor_label(f'Shoal_Dace_{i:02d}')
        obj.set_actor_scale3d(u.Vector(size,size,size))
        c=obj.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_material(0,mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(False)
        props(c,bounds_scale=132.,affect_distance_field_lighting=False,visible_in_ray_tracing=False)
        for n,value in enumerate([at,pace,seed,depth+5 if plugin else depth,size,copper,0. if plugin else 1.]):
            c.set_default_custom_primitive_data_float(n,float(value))
    u.log(f'SHOAL {len(fish)} swimmers')
