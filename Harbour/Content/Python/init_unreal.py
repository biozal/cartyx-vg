"""Frame the test in the first perspective viewport when opening the editor."""
import unreal as ue

def frame_view():
    viewport = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    for cam in actors.get_all_level_actors():
        if isinstance(cam, ue.CameraActor) and cam.get_actor_label().startswith("Dock_View_"):
            viewport.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation(), "None")
            viewport.set_level_viewport_fov(43.0, "None")
            ue.log('CARTYX framed harbour camera')
            break

args = ue.SystemLibrary.get_command_line().lower()
if "-run=" not in args and "-game" not in args:
    frame_view()
