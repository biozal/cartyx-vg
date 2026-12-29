"""Build the three ships independently of the dock and water materials."""
import os, sys
from math import degrees
from pathlib import Path
import unreal as u

tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0,str(tools))
from dock import E,M,props,root
import harbour_fish,shipyard

# Hull pivots are on the mean waterline. Angles in radians.
berths=[('Customs',1420,-873,-.704,2.46),('Cutter',1190,1205,-2.98,2.13),
        ('Trader',1180,-2050,-1.570796,2.32)]

def ship_material(name='M_MooredVessel',landing=False):
    path=root+'/'+name
    if E.does_asset_exist(path):
        mat=E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    props(mat,two_sided=True)
    def node(kind,x,y,**kwargs):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    common=dict(Tile=node('TextureCoordinate',-1620,-300,coordinate_index=0),
                Finish=node('TextureCoordinate',-1620,-140,coordinate_index=2),
                Vertex=node('WorldPosition',-1620,-540,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS))
    for i,key in enumerate(['BaseX','BaseY','Heading','Size']):
        common[key]=node('ScalarParameter',-1660,15+i*143,parameter_name=key,default_value=1.,
                         use_custom_primitive_data=True,primitive_data_index=i)
    def program(src,name,y,args,slot,outputs=()):
        shader=node('Custom',-660,y,code=src,description=name,output_type=vec,
                    inputs=[props(u.CustomInput(),input_name=k) for k in args],
                    additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=v) for k,v,_ in outputs])
        for key,val in args.items():
            assert M.connect_material_expressions(val,'',shader,key),key
        for pin,_,dest in [('',vec,slot),*outputs]:
            assert M.connect_material_property(shader,pin,getattr(u.MaterialProperty,'MP_'+dest)),dest
    src=(tools/'Mooring.hlsl').read_text().replace('// SAMPLE_SURFACE',(tools/'Swell.hlsl').read_text())
    if landing:
        # Dedicated bridge mesh uses Finish.y for how far it has to follow the tide.
        src=src.replace('return rotated+float3(0.,0.,heave)-(Vertex-Pos);',
                        'return (rotated+float3(0.,0.,heave)-(Vertex-Pos))*saturate(Finish.y);')
    motion=harbour_fish.controls(mat,harbour_fish.sea_state())
    program(src,'Swell and sail motion',-690,dict(common,**motion,Clock=node('Time',-1200,-375)),'WORLD_POSITION_OFFSET')
    surface=(tools/'Ship.hlsl').read_text().replace('// SAMPLE_SURFACE',(tools/'Swell.hlsl').read_text())
    program(surface,'Ship fittings',225,
            dict(common,**motion,Clock=node('Time',-1100,894),Pos=node('WorldPosition',-1080,1080),
                 Dimensions=node('TextureCoordinate',-1120,370,coordinate_index=1),
                 Oak=node('TextureObject',-1150,577,texture=E.load_asset(root+'/T_SaltOak'))),
            'BASE_COLOR',[('Bounce',vec,'EMISSIVE_COLOR'),('Metal',one,'METALLIC'),('Rough',one,'ROUGHNESS')])
    assert E.save_loaded_asset(mat,False)
    return mat

def install_fleet(actors):
    mat=ship_material()
    hulls=[shipyard.ship(i,size).build('SM_Vessel'+name) for i,(name,x,y,angle,size) in enumerate(berths)]
    scene=actors.get_all_level_actors()
    labels={'Fleet_'+v[0] for v in berths}
    old=[a for a in scene if a.get_actor_label() in labels]
    if not old:
        # Each original hull and its fittings were generated as a group in build.py.
        for x,y in [(1260,-960),(1930,672),(2450,-1950)]:
            first,=[a for a in scene if a.get_actor_label().startswith('Dock_Oak0_')
                    and a.get_actor_location().equals(u.Vector(x,y,-39))]
            index=int(first.get_actor_label().rsplit('_',1)[1])
            for a in scene:
                label=a.get_actor_label()
                num=label.rsplit('_',1)[-1]
                if label.startswith('Dock_') and num.isdigit() and index<=int(num)<index+29:
                    p=a.get_actor_location()
                    assert abs(p.x-x)<130 and abs(p.y-y)<350,label
                    old.append(a)
        assert len(old)==87,len(old)
    assert actors.destroy_actors(old)
    for mesh,(name,x,y,angle,size) in zip(hulls,berths):
        obj=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(x,y,-100),u.Rotator(0,0,degrees(angle)))
        obj.set_actor_label('Fleet_'+name)
        obj.set_actor_scale3d(u.Vector(size,size,size))
        c=obj.static_mesh_component
        c.set_static_mesh(mesh)
        c.set_material(0,mat)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        props(c,bounds_scale=1.8)
        for i,v in enumerate([x,y,angle,size]):
            c.set_default_custom_primitive_data_float(i,float(v))
    u.log(f'FLEET replaced {len(old)} actors with {len(hulls)} ships')

if __name__=='__main__':
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    level='/HarbourPlugin' if os.getenv('CARTYX_GATE_PLUGIN')=='1' else '/HarbourWater'
    assert levels.load_level(root+level)
    install_fleet(u.get_editor_subsystem(u.EditorActorSubsystem))
    assert levels.save_current_level()
    u.log('FLEET ready '+level)
