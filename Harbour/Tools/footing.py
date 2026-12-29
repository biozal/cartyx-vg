"""Project each boot in the idle strips onto the deck for this fixed camera."""
import unreal as u

def ground_cast(actors, camera):
    E = u.EditorAssetLibrary
    M = u.MaterialEditingLibrary
    path = '/Game/Study/M_BootShadow'
    if E.does_asset_exist(path):
        m = E.load_asset(path)
        M.delete_all_material_expressions(m)
    else:
        m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_BootShadow','/Game/Study',u.Material,u.MaterialFactoryNew())
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    uv = M.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-720,0)
    opacity = M.create_material_expression(m,u.MaterialExpressionCustom,-430,0)
    opacity.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    arg = u.CustomInput()
    arg.set_editor_property('input_name','UV')
    opacity.set_editor_property('inputs',[arg])
    opacity.set_editor_property('code','''
        float2 off = (UV-.5)*2.;
        float d2 = dot(off,off);
        return saturate(.69*exp(-28.*d2)+.43*exp(-4.9*d2));
    ''')
    assert M.connect_material_expressions(uv,'',opacity,'UV')
    assert M.connect_material_property(opacity,'',u.MaterialProperty.MP_OPACITY)
    assert E.save_loaded_asset(m,False)

    # Frame width, near sole x and bottom boundary, far sole x and bottom boundary.
    # Both sole locations are constant across the eight idle cels. The guard faces left.
    boots = {'mage':(132,57.5,112,79.5,107), 'rogue':(132,59,112,75.5,107),
             'paladin':(132,54.5,113,82,105), 'knight':(128,57,109,76,105),
             'knight_west':(128,71,109,52,105)}
    scene = actors.get_all_level_actors()
    old = [a for a in scene if a.get_actor_label().startswith(('Dock_Contact_','BootShadow_'))]
    if old:
        actors.destroy_actors(old)
    plane = E.load_asset('/Engine/BasicShapes/Plane')
    view = camera.get_actor_location()
    for name,(width,x1,y1,x2,y2) in boots.items():
        sprite, = [a for a in scene if a.get_actor_label().startswith('Dock_'+name+'_')
                   and a.get_actor_label().rsplit('_',1)[0]=='Dock_'+name]
        k = sprite.get_actor_scale3d().x * 100. / width
        pos = sprite.get_actor_location()
        pos.z = (y1-width/2)*k + .5
        sprite.set_actor_location(pos,False,True)
        for i,(x,y) in enumerate([(x1,y1),(x2,y2)]):
            sole = u.Vector(pos.x,pos.y+(x-width/2)*k,pos.z+(width/2-y)*k)
            proj = view + (sole-view)*((view.z-.25)/(view.z-sole.z))
            shadow = actors.spawn_actor_from_class(u.StaticMeshActor,proj)
            shadow.set_actor_label('BootShadow_'+name+'_'+str(i))
            shadow.set_actor_scale3d(u.Vector(1.37,1.17,1))
            comp = shadow.static_mesh_component
            comp.set_static_mesh(plane)
            comp.set_material(0,m)
            comp.set_cast_shadow(False)
            comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    u.log('TIDE grounded five sprites')
