"""Positions shared by the dock props, timber pedestals and custom water glints."""
import unreal as u

NEAR_LAMPS_Y=(-635,906)
CARGO_XY=(62,-893)

def clear_approach(actors):
    # Harbour copies retain build.py's multi-actor props. Move each whole assembly
    # once, including the point light and the crate's diagonal brace.
    scene=actors.get_all_level_actors()
    def move(names,origin,target,half_width,half_length,count):
        x,y=origin
        group=[]
        for a in scene:
            p=a.get_actor_location()
            if (a.get_actor_label().startswith(names) and abs(p.x-x)<=half_width
                and abs(p.y-y)<=half_length and 0<p.z<250):
                group.append(a)
        if not group:
            return
        assert len(group)==count,(origin,[a.get_actor_label() for a in group])
        delta=u.Vector(target[0]-x,target[1]-y,0)
        for a in group:
            assert a.set_actor_location(a.get_actor_location()+delta,False,True)
        u.log(f'QUAY moved {len(group)} parts from {origin} to {target}')
    move(('Dock_Iron_','Dock_Slate_','Dock_Brass_','Dock_Pane_','Dock_Lamp_'),
         (-192,672),(-192,NEAR_LAMPS_Y[1]),25,15,16)
    move('Dock_Oak',(-141,769),CARGO_XY,45,41,6)
