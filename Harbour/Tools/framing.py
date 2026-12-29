"""Shared exploration camera. Forward is +X, with the deck centered on X=0."""
import unreal as u

def frame_harbour(actors,levels):
    camera, = [a for a in actors.get_all_level_actors() if a.get_actor_label().startswith('Dock_View_')]
    camera.set_actor_location_and_rotation(u.Vector(-2940,0,1230),u.Rotator(0,-20.8,0),False,True)
    camera.camera_component.set_editor_property('field_of_view',43.)
    camera.camera_component.set_editor_property('constrain_aspect_ratio',False)
    levels.set_level_viewport_camera_info(camera.get_actor_location(),camera.get_actor_rotation(),'None')
    # A 16:9 view sees just beyond the rear corners of the original pier.
    # Extend the outer boards from their ends, preserving each interior joint.
    for plank in actors.get_all_level_actors():
        if not plank.get_actor_label().startswith('Dock_Oak'):
            continue
        loc=plank.get_actor_location()
        scale=plank.get_actor_scale3d()
        if abs(loc.z+5)<.01 and abs(scale.x-.243)<.001 and abs(scale.y*50+abs(loc.y)-1260)<2:
            loc.y+=100 if loc.y>0 else -100
            scale.y+=2.
            plank.set_actor_location(loc,False,True)
            plank.set_actor_scale3d(scale)
        elif abs(loc.z+30)<.01 and abs(scale.y-26)<.01:
            scale.y=29.2
            plank.set_actor_scale3d(scale)
    return camera
