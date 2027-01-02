"""Import downloaded 3D Meshy grass models from ~/Downloads/grass into /Game/Study/Boston1840/Props/."""
import json
from pathlib import Path
import unreal as u

TOOLS = Path(__file__).parent
CATALOG_PATH = TOOLS / 'boston_1840_prop_catalog.json'
E = u.get_editor_subsystem(u.EditorAssetSubsystem)
ASSET_TOOLS = u.AssetToolsHelpers.get_asset_tools()

NEW_GRASS = [
    ('Grass_TallMeadow',    Path.home() / 'Downloads/grass/Meshy_AI_Tall_Meadow_Grass_20260902_texture.glb'),
    ('Grass_Daisies',       Path.home() / 'Downloads/grass/Meshy_AI_Moonlit_Daisies_in_Grass_20261107_texture.glb'),
    ('Grass_UnrealCluster', Path.home() / 'Downloads/grass/Meshy_AI_Unreal_Grass_Cluster_20260927_texture.glb'),
    ('Grass_Realistic',     Path.home() / 'Downloads/grass/Meshy_AI_realistic_grass_model_20261210_image-to-3d-texture.glb'),
    ('Grass_SodBlock',      Path.home() / 'Downloads/grass/Meshy_AI_Sod_Block_20260510_texture.glb'),
]


def configure_foliage_mesh(mesh):
    """Enable Nanite + disable expensive mesh distance fields on dense Meshy 3D grass so thousands of instances render at 120 FPS."""
    try:
        ns = mesh.get_editor_property('nanite_settings')
        ns.set_editor_property('enabled', True)
        mesh.set_editor_property('nanite_settings', ns)
    except Exception as exc:
        u.log_warning(f'Nanite config note: {exc}')
    try:
        bs = mesh.get_editor_property('build_settings')
        if hasattr(bs, 'generate_distance_field_as_if_two_sided'):
            bs.set_editor_property('generate_distance_field_as_if_two_sided', False)
    except Exception:
        pass
    try:
        # Disable collision on grass static meshes so party and NPCs glide smoothly through meadow blades
        mesh.set_editor_property('body_setup', None)
    except Exception:
        pass
    try:
        u.EditorStaticMeshLibrary.set_generate_lightmap_uvs(mesh, False)
    except Exception:
        pass
    E.save_loaded_asset(mesh, False)


def main():
    cat = json.loads(CATALOG_PATH.read_text(encoding='utf-8')) if CATALOG_PATH.exists() else {}
    for key, glb in NEW_GRASS:
        if not glb.exists():
            u.log_warning(f'Missing {glb}')
            continue
        dest = f'/Game/Study/Boston1840/Props/{key}'
        existing = [p for p in (E.list_assets(dest, recursive=True) or []) if '/StaticMeshes/' in p]
        if not existing:
            u.log(f'Importing {key} from {glb.name} ({glb.stat().st_size / (1024*1024):.1f} MB)...')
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
            configure_foliage_mesh(mesh)
            b = mesh.get_bounding_box()
            tris = 0
            try:
                tris = mesh.get_num_triangles(0)
            except Exception:
                pass
            cat[key] = {
                'mesh': mpath,
                'triangles': int(tris),
                'min': [round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2)],
                'max': [round(b.max.x, 2), round(b.max.y, 2), round(b.max.z, 2)],
                'size': [round(b.max.x - b.min.x, 2), round(b.max.y - b.min.y, 2), round(b.max.z - b.min.z, 2)],
            }
            u.log(f'GRASS_OK {key}: {mpath} tris={tris} size={cat[key]["size"]}')
        else:
            u.log_warning(f'No static mesh found after importing {key}')
    CATALOG_PATH.write_text(json.dumps(cat, indent=2), encoding='utf-8')
    u.log('Grass import complete!')


if __name__ == '__main__':
    main()
