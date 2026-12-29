"""Create the runtime R key event in the custom water preview only."""
import unreal as u

E = u.EditorAssetLibrary
B = u.BlueprintEditorLibrary
path = '/Game/Study/BP_WaveControl'

def build_control():
    if E.does_asset_exist(path):
        return E.load_asset(path)
    factory = u.BlueprintFactory()
    factory.set_editor_property('parent_class',u.Actor)
    bp = u.AssetToolsHelpers.get_asset_tools().create_asset('BP_WaveControl','/Game/Study',u.Blueprint,factory)
    graph = B.find_event_graph(bp)
    def add(ref,x,y):
        make = B.create_entry_point if ref.startswith('entry ') else B.create_node_from_reference
        n = make(graph,ref,u.Vector2D(x,y))
        assert n,ref
        pins = {str(p.get_pin_name()):p for p in B.list_all_pins(n)}
        u.log(f'TIDEKEY {ref} {list(pins)}')
        return pins
    def set_value(pin,s):
        assert pin.set_pin_value(s),s
        u.log(f'TIDEKEY {pin.get_pin_name()} = {pin.get_pin_value()}')
    collection = E.load_asset('/Game/Study/MPC_HarbourTide')
    key = add('entry Key|R',-310,780)
    toggle = add('/Engine/EditorBlueprintResources/StandardMacros.FlipFlop',245,780)
    once = add('/Engine/EditorBlueprintResources/StandardMacros.DoOnce',-65,780)
    assert key['Pressed'].try_create_connection(next(iter(once.values())))
    assert key['Released'].try_create_connection(once['Reset'])
    assert once['Completed'].try_create_connection(next(iter(toggle.values())))
    for branch,y,cm,label in [('A',690,'65.0','Rough'), ('B',1020,'0.0','Calm')]:
        change = add('KismetMaterialLibrary.SetScalarParameterValue',480,y)
        set_value(change['Collection'],collection.get_path_name())
        set_value(change['ParameterName'],'Long swell cm')
        set_value(change['ParameterValue'],cm)
        assert toggle[branch].try_create_connection(change['execute'])
        message = add('KismetSystemLibrary.PrintString',965,y)
        set_value(message['InString'],label+' water   [R] Switch')
        set_value(message['Duration'],'1.4')
        set_value(message['Key'],'HarbourWaveMode')
        set_value(message['TextColor'],'(R=1.0,G=0.82,B=0.46,A=1.0)')
        assert change['then'].try_create_connection(message['execute'])
    B.compile_blueprint(bp)
    assert bp.generated_class()
    assert E.save_loaded_asset(bp,False)
    return bp

def install(actors):
    bp = build_control()
    existing = [a for a in actors.get_all_level_actors() if a.get_actor_label()=='Harbour_WaveControl']
    assert len(existing)<=1
    control = existing[0] if existing else actors.spawn_actor_from_class(bp.generated_class(),u.Vector(0.,0.,0.))
    control.set_actor_label('Harbour_WaveControl')
    control.set_editor_property('auto_receive_input',u.AutoReceiveInput.PLAYER0)
    u.log('TIDEKEY placed '+control.get_path_name())

if __name__ == '__main__':
    levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
    assert levels.load_level('/Game/Study/HarbourWater')
    install(u.get_editor_subsystem(u.EditorActorSubsystem))
    assert levels.save_current_level()
