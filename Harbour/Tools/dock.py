"""Install the oak pier in the water studies, leaving the base study intact."""
import sys
from pathlib import Path
import unreal as u

tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0,str(tools))
import timber_mesh
from quay_layout import clear_approach

E=u.EditorAssetLibrary
M=u.MaterialEditingLibrary
root='/Game/Study'

def props(obj,**kwargs):
    for k,v in kwargs.items():
        obj.set_editor_property(k,v)
    return obj

def timber_material():
    assets=u.AssetToolsHelpers.get_asset_tools()
    path=root+'/T_SaltOak'
    if not E.does_asset_exist(path):
        task=props(u.AssetImportTask(),filename=str(tools.parent/'SourceArt/T_SaltOak.png'),
                   destination_path=root,automated=True,save=True,factory=u.TextureFactory())
        assets.import_asset_tasks([task])
    grain=E.load_asset(path)
    assert grain
    props(grain,power_of_two_mode=u.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
    E.save_loaded_asset(grain,False)
    path=root+'/M_SaltOak'
    if E.does_asset_exist(path):
        mat=E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat=assets.create_asset('M_SaltOak',root,u.Material,u.MaterialFactoryNew())
    def node(kind,x,y,**kwargs):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
    inputs={k:node('TextureCoordinate',-960,150*i,coordinate_index=i)
            for i,k in enumerate(['BoardUV','Dimensions','Finish'])}
    inputs['Grain']=node('TextureObject',-960,-275,texture=grain)
    inputs['Pos']=node('WorldPosition',-960,510)
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    outputs=[('Relief',vec,'NORMAL'),('Rough',one,'ROUGHNESS'),('Metal',one,'METALLIC'),('Bounce',vec,'EMISSIVE_COLOR')]
    code=node('Custom',-500,0,code=('float Clock=0.;float3 SurfNorm=float3(0.,0.,1.);'
              'float4 AmbientTint=float4(.038,.052,.082,1.);float4 HorizonCol=float4(.148,.204,.305,1.);'
              'float RainAmt=0.,SnowAmt=0.;\n')+(tools/'Timber.hlsl').read_text(),description='Salt oak & hardware',
              inputs=[props(u.CustomInput(),input_name=k) for k in inputs],output_type=vec,
              additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=v) for k,v,_ in outputs])
    for k,v in inputs.items():
        assert M.connect_material_expressions(v,'',code,k),k
    for k,_,slot in [('',vec,'BASE_COLOR')]+outputs:
        assert M.connect_material_property(code,k,getattr(u.MaterialProperty,'MP_'+slot)),slot
    assert E.save_loaded_asset(mat,False)
    return mat

def old_dock(a):
    label=a.get_actor_label()
    if label in ('Timber_Deck','Timber_Piles'):
        return True
    if not label.startswith(('Dock_Oak','Dock_Iron','Dock_Brass')):
        return False
    p=a.get_actor_location()
    # Keep the backing block, lamp shafts, cargo and ships that also use these materials.
    return abs(p.x)<300 and (round(p.z),round(100*a.get_actor_scale3d().x,1)) in {
        (-5,24.3),(-26,15),(-35,26),(-80,34),(-55,43),(35,36),(-46,45),(14,45),(25,45)}

def install_dock(actors):
    clear_approach(actors)
    mat=timber_material()
    parts={name:fn().build('SM_Timber'+name) for name,fn in
           [('Deck',timber_mesh.deck),('Piles',timber_mesh.supports)]}
    old=[a for a in actors.get_all_level_actors() if old_dock(a)]
    u.log(f'TIMBER replacing {len(old)} actors')
    if old:
        assert actors.destroy_actors(old)
    for name,mesh in parts.items():
        obj=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,0))
        obj.set_actor_label('Timber_'+name)
        comp=obj.static_mesh_component
        comp.set_static_mesh(mesh)
        comp.set_material(0,mat)
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)

if __name__=='__main__':
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level(root+'/HarbourWater')
    install_dock(u.get_editor_subsystem(u.EditorActorSubsystem))
    assert levels.save_current_level()
    u.log('TIMBER ready')
