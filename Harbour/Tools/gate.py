"""Install the sea gate in a water study without rebuilding the quay or the water."""
import os
import sys
from pathlib import Path
import unreal as u

tools=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools'
sys.path.insert(0,str(tools))
from dock import props, E, M, root
import gate_mesh as gate

parts={'Keep':gate.fort,'Passage':gate.passage,'Copper':gate.roof,
       'Fittings':gate.fittings,'Standard':gate.standard}
lights={'West':(-26,564,204,9,275),'East':(-26,866,204,11,280),'Hall':(470,682,122,28,332)}

def masonry():
    assets=u.AssetToolsHelpers.get_asset_tools()
    path=root+'/T_Greystone'
    if not E.does_asset_exist(path):
        task=props(u.AssetImportTask(),filename=str(tools.parent/'SourceArt/T_Greystone.png'),
                   destination_path=root,automated=True,save=True,factory=u.TextureFactory())
        assets.import_asset_tasks([task])
    tex=E.load_asset(path)
    assert tex
    props(tex,power_of_two_mode=u.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
    E.save_loaded_asset(tex,False)
    path=root+'/M_SeaGate'
    if E.does_asset_exist(path):
        mat=E.load_asset(path)
        M.delete_all_material_expressions(mat)
    else:
        mat=assets.create_asset('M_SeaGate',root,u.Material,u.MaterialFactoryNew())
    def node(kind,x,y,**kwargs):
        return props(M.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),x,y),**kwargs)
    inputs={k:node('TextureCoordinate',-960,150*i,coordinate_index=i)
            for i,k in enumerate(['Tile','Dimensions','Finish'])}
    inputs['Stone']=node('TextureObject',-960,-275,texture=tex)
    inputs['Pos']=node('WorldPosition',-960,510)
    vec=u.CustomMaterialOutputType.CMOT_FLOAT3
    one=u.CustomMaterialOutputType.CMOT_FLOAT1
    outputs=[('Relief',vec,'NORMAL'),('Rough',one,'ROUGHNESS'),('Metal',one,'METALLIC'),('Bounce',vec,'EMISSIVE_COLOR')]
    def shader(text,name,args,y,extra):
        code=node('Custom',-510,y,code=text,description=name,
                  inputs=[props(u.CustomInput(),input_name=k) for k in args],output_type=vec,
                  additional_outputs=[props(u.CustomOutput(),output_name=k,output_type=v) for k,v,_ in extra])
        for k,v in args.items():
            assert M.connect_material_expressions(v,'',code,k),k
        return code
    stone=shader((tools/'Gate.hlsl').read_text(),'Sea gate',inputs,0,outputs)
    for k,_,slot in [('',vec,'BASE_COLOR')]+outputs:
        assert M.connect_material_property(stone,k,getattr(u.MaterialProperty,'MP_'+slot)),slot
    wind=shader('''
        float2 p=Tile*256.;
        float w=(round(Finish.x)==7.) ? pow(saturate(p.y/295.),2.) : 0.;
        float phase=p.x*.048+p.y*.025-Clock*1.65;
        return w*float3(5.*sin(phase)+3.5*sin(phase*.43),3.*sin(Clock*1.1),1.6*cos(phase));
    ''','Sea breeze',dict(Tile=inputs['Tile'],Finish=inputs['Finish'],Clock=node('Time',-960,770)),710,[])
    assert M.connect_material_property(wind,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    assert E.save_loaded_asset(mat,False)
    return mat

def install_gate(actors):
    mat=masonry()
    meshes={key:fn().build('SM_SeaGate'+key) for key,fn in parts.items()}
    scene=actors.get_all_level_actors()
    labels={'SeaGate_'+key for key in (*lights,*parts)}
    old=[a for a in scene if a.get_actor_label() in labels]
    # In build.py the two towers through the last gate lamp form one contiguous run.
    if not old:
        start=next(a for a in scene if a.get_actor_label().startswith('Dock_Stone0_')
                   and a.get_actor_location().equals(u.Vector(253,494,218)))
        first=int(start.get_actor_label().rsplit('_',1)[1])
        for a in scene:
            name=a.get_actor_label()
            ident=name.rsplit('_',1)[-1]
            p=a.get_actor_location()
            if (name.startswith('Dock_') and ident.isdigit() and first<=int(ident)<first+155
                and 45<p.x<310 and 350<p.y<1080):
                old.append(a)
        assert len(old)==155,len(old)
    u.log(f'GATE replacing {len(old)} actors')
    assert actors.destroy_actors(old)
    for key,mesh in meshes.items():
        obj=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(0,0,0))
        obj.set_actor_label('SeaGate_'+key)
        comp=obj.static_mesh_component
        comp.set_static_mesh(mesh)
        comp.set_material(0,mat)
        comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        if key=='Standard':
            props(comp,bounds_scale=1.12)
    for key,(x,y,z,cd,radius) in lights.items():
        obj=actors.spawn_actor_from_class(u.PointLight,u.Vector(x,y,z))
        obj.set_actor_label('SeaGate_'+key)
        c=obj.light_component
        c.set_mobility(u.ComponentMobility.MOVABLE)
        c.set_intensity_units(u.LightUnits.CANDELAS)
        c.set_intensity(cd)
        c.set_light_color(u.LinearColor(1,.43,.132,1))
        c.set_attenuation_radius(radius)
        c.set_source_radius(14)
        c.set_cast_shadows(False)

if __name__=='__main__':
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    level='/HarbourPlugin' if os.getenv('CARTYX_GATE_PLUGIN')=='1' else '/HarbourWater'
    assert levels.load_level(root+level)
    install_gate(u.get_editor_subsystem(u.EditorActorSubsystem))
    assert levels.save_current_level()
    u.log('GATE ready '+level)
