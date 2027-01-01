"""Import generated 1840s Boston Meshy.ai GLB hero landmarks into /Game/Study/Boston1840/."""
from pathlib import Path
import unreal as u

SRC_DIR = Path('/Users/labeaaa/Downloads/boston_meshy')
DEST_ROOT = '/Game/Study/Boston1840'
ASSETS = [
    ('kings_chapel', 'KingsChapel'),
    ('custom_house_1840s', 'CustomHouse1840'),
    ('old_state_house_1840s', 'OldStateHouse1840'),
]

tools = u.AssetToolsHelpers.get_asset_tools()
eal = u.EditorAssetLibrary

for fname, subfolder in ASSETS:
    src = SRC_DIR / f'{fname}.glb'
    if not src.exists():
        u.log_warning(f'Skipping missing GLB: {src}')
        continue
    dest = f'{DEST_ROOT}/{subfolder}'
    task = u.AssetImportTask()
    task.set_editor_property('filename', str(src))
    task.set_editor_property('destination_path', dest)
    task.set_editor_property('automated', True)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('save', True)
    tools.import_asset_tasks([task])

    imported = eal.list_assets(dest, recursive=True)
    u.log(f'IMPORTED {len(imported)} assets into {dest}:')
    for a in imported:
        obj = eal.load_asset(a)
        cls = obj.get_class().get_name() if obj else 'None'
        extra = ''
        if isinstance(obj, u.StaticMesh):
            try:
                ns = obj.get_editor_property('nanite_settings')
                if ns.enabled:
                    ns.enabled = False
                    obj.set_editor_property('nanite_settings', ns)
                    obj.build(False)
                    eal.save_loaded_asset(obj, False)
            except Exception as exc:
                u.log_warning(f'Nanite toggle note on {a}: {exc}')
            b = obj.get_bounding_box()
            extra = (f' bounds=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f})..'
                     f'({b.max.x:.1f},{b.max.y:.1f},{b.max.z:.1f}) mats={len(obj.static_materials)}')
        u.log(f'  [{cls}] {a}{extra}')

u.log('BOSTON_1840_HEROES import complete')
