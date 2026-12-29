"""Rebuild just the window materials for Greystone, leaving the original blockout alone."""
from pathlib import Path
from random import Random
import sys
import unreal as u

tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0,str(tools))
from dock import E,M,props,root

def quay_material():
    name='M_QuaysideWindow'
    if E.does_asset_exist(root+'/'+name):
        mat=E.load_asset(root+'/'+name)
        M.delete_all_material_expressions(mat)
    else:
        mat=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
    props(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    def node(kind,x,y,**kwargs):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
    args=dict(Pos=node('WorldPosition',-1030,-370),Centre=node('ObjectPositionWS',-1030,-180))
    for i,key in enumerate(['HalfWidth','HalfHeight','Seed']):
        args[key]=node('ScalarParameter',-1030,150*i,parameter_name=key,default_value=1.,
                       use_custom_primitive_data=True,primitive_data_index=i)
    shader=node('Custom',-540,0,description='Quayside interiors',code=(tools/'Quayside.hlsl').read_text(),
                inputs=[props(u.CustomInput(),input_name=k) for k in args],
                output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for key,val in args.items():
        assert M.connect_material_expressions(val,'',shader,key),key
    assert M.connect_material_property(shader,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert E.save_loaded_asset(mat,False)
    return mat

def install_windows(actors,mat=None):
    mat=mat or quay_material()
    # Only change the Candle cubes on the city facades. The dock lamps and
    # channel markers have a different light source and keep their materials.
    panes=[a for a in actors.get_all_level_actors() if a.get_actor_label().startswith('Dock_Candle_')
           and a.get_actor_location().x>=2640]
    for actor in panes:
        scale=actor.get_actor_scale3d()
        c=actor.static_mesh_component
        c.set_material(0,mat)
        for i,v in enumerate([50*scale.y,50*scale.z,Random(actor.get_actor_label()).random()]):
            c.set_default_custom_primitive_data_float(i,v)
    u.log(f'GLAZING {len(panes)} city windows')

if __name__=='__main__':
    import gate
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    gate.masonry()
    mat=quay_material()
    for suffix in ['HarbourWater','HarbourPlugin']:
        if E.does_asset_exist(root+'/'+suffix):
            assert levels.load_level(root+'/'+suffix)
            install_windows(actors,mat)
            assert levels.save_current_level()
            u.log('GLAZING ready '+suffix)
