"""Import Meshy_AI_Klosters_Church_Deep_Relief_20261103_image-to-3d-texture.glb into /Game/Study/Church/."""
from pathlib import Path
import unreal as u

src = '/Users/labeaaa/Downloads/Meshy_AI_Klosters_Church_Deep_Relief_20261103_image-to-3d-texture.glb'
dest = '/Game/Study/Church'
assert Path(src).exists(), f'Missing {src}'

task = u.AssetImportTask()
task.set_editor_property('filename', src)
task.set_editor_property('destination_path', dest)
task.set_editor_property('automated', True)
task.set_editor_property('replace_existing', True)
task.set_editor_property('save', True)

tools = u.AssetToolsHelpers.get_asset_tools()
tools.import_asset_tasks([task])

eal = u.EditorAssetLibrary
assets = eal.list_assets(dest, recursive=True)
u.log(f'IMPORTED {len(assets)} assets into {dest}:')
for a in assets:
    obj = eal.load_asset(a)
    cls = obj.get_class().get_name() if obj else 'None'
    extra = ''
    if isinstance(obj, u.StaticMesh):
        b = obj.get_bounding_box()
        extra = f'  bounds=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f})..({b.max.x:.1f},{b.max.y:.1f},{b.max.z:.1f}) mats={len(obj.static_materials)}'
    u.log(f'  [{cls}] {a}{extra}')
