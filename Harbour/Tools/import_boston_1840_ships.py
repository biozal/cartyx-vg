"""Import the two 144MB ultra-high-definition galleon ships from ~/Downloads/ships/."""
import json
from pathlib import Path
import unreal as u

TOOLS = Path(__file__).parent
CATALOG_PATH = TOOLS / 'boston_1840_prop_catalog.json'
E = u.get_editor_subsystem(u.EditorAssetSubsystem)
ASSET_TOOLS = u.AssetToolsHelpers.get_asset_tools()

NEW_SHIPS = [
    ('Ship_MidnightGalleon', Path.home() / 'Downloads/ships/Meshy_AI_Crimson_Sails_Of_The_Midnight_Galleon_20261202_texture.glb'),
    ('Ship_LionheadGalleon', Path.home() / 'Downloads/ships/Meshy_AI_The_Lionhead_Galleon_20261202_texture.glb'),
]

def main():
    cat = json.loads(CATALOG_PATH.read_text(encoding='utf-8')) if CATALOG_PATH.exists() else {}
    for key, glb in NEW_SHIPS:
        if not glb.exists():
            u.log_warning(f'Missing {glb}')
            continue
        dest = f'/Game/Study/Boston1840/Props/{key}'
        existing = [p for p in (E.list_assets(dest, recursive=True) or []) if '/StaticMeshes/' in p]
        if not existing:
            task = u.AssetImportTask()
            task.set_editor_property('filename', str(glb))
            task.set_editor_property('destination_path', dest)
            task.set_editor_property('automated', True)
            task.set_editor_property('replace_existing', False)
            task.set_editor_property('save', True)
            ASSET_TOOLS.import_asset_tasks([task])
            existing = [p for p in (E.list_assets(dest, recursive=True) or []) if '/StaticMeshes/' in p]
        if existing:
            mpath = existing[0].split('.')[0]
            mesh = E.load_asset(mpath)
            b = mesh.get_bounding_box()
            cat[key] = {
                'mesh': mpath,
                'min': [round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2)],
                'max': [round(b.max.x, 2), round(b.max.y, 2), round(b.max.z, 2)],
                'size': [round(b.max.x - b.min.x, 2), round(b.max.y - b.min.y, 2), round(b.max.z - b.min.z, 2)],
            }
            u.log(f'Imported {key}: {mpath} size={cat[key]["size"]}')
    CATALOG_PATH.write_text(json.dumps(cat, indent=2), encoding='utf-8')
    u.log('High-res ship import complete!')

if __name__ == '__main__':
    main()
