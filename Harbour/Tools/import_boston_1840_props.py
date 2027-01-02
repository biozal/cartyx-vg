"""Import curated 1840s Boston community props, ships, trees, and wildlife from ~/Downloads/ into /Game/Study/Boston1840/Props/."""
import json
from pathlib import Path
import unreal as u

DL = Path('/Users/labeaaa/Downloads')
DEST_ROOT = '/Game/Study/Boston1840/Props'

# Curated, period-fitting, lightweight GLB selections (skipping 200MB+ un-remeshed blobs)
CURATED = [
    # Market & Food Stalls
    ('Stall_Market',       DL / 'stalls/Meshy_AI_Market_Stall_20261118_texture.glb'),
    ('Stall_RusticWood',   DL / 'stalls/Meshy_AI_Rustic_Wooden_Market_Stall_20261114_texture.glb'),
    ('Stall_Harvest',      DL / 'stalls/Meshy_AI_Rustic_Harvest_Stall_20261115_texture.glb'),
    ('Stall_Weathered',    DL / 'stalls/Meshy_AI_Weathered_Market_Stall_20261116_texture.glb'),
    ('NoticeBoard',        DL / 'stalls/Meshy_AI_Medieval_Notice_Board_20261103_image-to-3d-texture.glb'),
    # Wagons, Carts & Horses
    ('Cart_HorseSacks',    DL / 'vehicles/Meshy_AI_Horse_Drawn_Cart_Loaded_With_Sacks_20261119_texture.glb'),
    ('Wagon_Wooden',       DL / 'vehicles/Meshy_AI_Weathered_Wooden_Wagon_20261115_texture.glb'),
    ('Horse_Draft',        DL / 'street_props/Meshy_AI_Draft_Horse_in_Harness_20260917_texture.glb'),
    # Street Furniture & Gas Lamps
    ('Lamp_Victorian',     DL / 'street_props/Meshy_AI_Victorian_Street_Lantern_20261204_texture.glb'),
    ('Lamp_Vintage',       DL / 'street_props/Meshy_AI_Vintage_Street_Lamp_20261115_texture.glb'),
    ('Bollard_Black',      DL / 'street_props/Meshy_AI_Black_Street_Bollard_20261105_texture.glb'),
    ('Bench_Park',         DL / 'street_props/Meshy_AI_park_bench_20251009_texture.glb'),
    ('Pump_Hand',          DL / 'street_props/Meshy_AI_Rusty_Hand_Pump_20261024_texture.glb'),
    ('Well_Wooden',        DL / 'street_props/Meshy_AI_Old_Wooden_Well_20261018_texture.glb'),
    # Waterfront & Dock Props
    ('Dock_Crane',         DL / 'dock_props/Meshy_AI_crane_20261225_image-to-3d-texture.glb'),
    ('Dock_Anchor',        DL / 'dock_props/Meshy_AI_18th_century_anchor_20260805_image-to-3d-texture.glb'),
    ('Dock_FishRack',      DL / 'dock_props/Meshy_AI_fish_rack_20261224_image-to-3d-texture.glb'),
    ('Dock_CargoStash',    DL / 'dock_props/Meshy_AI_Rustic_Cargo_Stash_20261027_texture.glb'),
    ('Dock_StackedCrates', DL / 'dock_props/Meshy_AI_High_Detailed_PBR_3D_Model_A_stacked_20260427_texture.glb'),
    # King's Chapel Burying Ground Props
    ('Church_IronFence',   DL / 'church_props/Meshy_AI_Gothic_Iron_Fence_with_Stone_Columns_20260630_generate.glb'),
    ('Church_IronGate',    DL / 'church_props/Meshy_AI_Gothic_Iron_Gate_20260914_texture.glb'),
    ('Church_Gravestone',  DL / 'church_props/Meshy_AI_Weathered_Gravestone_20261115_texture.glb'),
    ('Church_Headstones',  DL / 'church_props/Meshy_AI_creami_20_lapidi_vittoriane_senza_20260903_generate.glb'),
    # Harbor Ships & Boats (in addition to /Game/Study/TitleShip/Meshy_AI_Medieval_ship_1_20260426_texture)
    ('Ship_TimberGalleon', DL / 'ships/Meshy_AI_Timber_Galleon_20260301_texture.glb'),
    ('Ship_CrimsonTrader', DL / 'ships/Meshy_AI_Crimson_Sail_Trader_20261026_texture.glb'),
    ('Ship_FishingBoat',   DL / 'ships/Meshy_AI_Old_Fishing_Boat_3D_20261129_image-to-3d-texture.glb'),
    ('Ship_NettedRowboat', DL / 'ships/Meshy_AI_Netted_Rowboat_20260704_texture_remesh_tri.glb'),
    # Trees & Street Wildlife
    ('Tree_Conifer',       DL / 'trees/Meshy_AI_Conifer_Collection_20261112_texture_remesh_tri.glb'),
    ('Tree_Elm',           DL / 'trees/Meshy_AI_Ancient_Guardian_20260812_texture.glb'),
    ('Animal_Dog',         DL / 'dogs/Meshy_AI_Golden_Retriever_Triangle_Remesh_40k_20261222_texture_remesh_tri.glb'),
    ('Animal_Rat',         DL / 'rats/Meshy_AI_Whisker_Wonder_20261116_texture.glb'),
]

tools = u.AssetToolsHelpers.get_asset_tools()
eal = u.EditorAssetLibrary
catalog = {}

for key, src in CURATED:
    if not src.exists():
        u.log_warning(f'Missing source GLB for {key}: {src}')
        continue
    dest = f'{DEST_ROOT}/{key}'
    existing_mesh = None
    if eal.does_directory_exist(dest):
        for a in eal.list_assets(dest, recursive=True):
            obj = eal.load_asset(a)
            if isinstance(obj, u.StaticMesh):
                existing_mesh = (a, obj)
                break
    if existing_mesh:
        path, obj = existing_mesh
        b = obj.get_bounding_box()
        catalog[key] = {
            'mesh': path.split('.')[0],
            'min': [round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2)],
            'max': [round(b.max.x, 2), round(b.max.y, 2), round(b.max.z, 2)],
        }
        u.log(f'CACHED {key} -> {path}')
        continue

    task = u.AssetImportTask()
    task.set_editor_property('filename', str(src))
    task.set_editor_property('destination_path', dest)
    task.set_editor_property('automated', True)
    task.set_editor_property('replace_existing', True)
    task.set_editor_property('save', True)
    tools.import_asset_tasks([task])

    for a in eal.list_assets(dest, recursive=True):
        obj = eal.load_asset(a)
        if isinstance(obj, u.StaticMesh):
            try:
                ns = obj.get_editor_property('nanite_settings')
                if ns.enabled:
                    ns.enabled = False
                    obj.set_editor_property('nanite_settings', ns)
                    obj.build(False)
                    eal.save_loaded_asset(obj, False)
            except Exception as exc:
                u.log_warning(f'Nanite note {key}: {exc}')
            b = obj.get_bounding_box()
            catalog[key] = {
                'mesh': a.split('.')[0],
                'min': [round(b.min.x, 2), round(b.min.y, 2), round(b.min.z, 2)],
                'max': [round(b.max.x, 2), round(b.max.y, 2), round(b.max.z, 2)],
            }
            u.log(f'IMPORTED {key} -> {a} size=({b.max.x-b.min.x:.1f}, {b.max.y-b.min.y:.1f}, {b.max.z-b.min.z:.1f})')
            break

out_json = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).parent / 'Tools/boston_1840_prop_catalog.json'
out_json.write_text(json.dumps(catalog, indent=2))
u.log(f'BOSTON_1840_PROPS complete: {len(catalog)}/{len(CURATED)} props cataloged at {out_json}')
