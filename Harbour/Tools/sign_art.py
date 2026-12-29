"""Generate weathered 1600s-1700s Boston building sign atlases (color+alpha and relief/metallic/roughness).

Outputs:
  Harbour/SourceArt/T_BostonSigns.png    (2048x2048 RGBA: painted weathered sign faces + shaped alpha)
  Harbour/SourceArt/T_BostonSigns_M.png  (2048x2048 RGB:  R=height/relief, G=metallic/gilt, B=roughness)

Uses rsvg-convert for crisp shaped silhouettes and trade emblems, ImageMagick with
bold, legible 1600s-1700s Old-Style serif faces (extracted from macOS TTC families)
for crisp readability at gameplay distance, and blends Boston's T_SaltOak.png and
T_Greystone.png textures so every sign matches the established building style.
"""
from pathlib import Path
import struct
import subprocess
import tempfile
import shutil

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / 'SourceArt'
OAK_TEX = SRC / 'T_SaltOak.png'
STONE_TEX = SRC / 'T_Greystone.png'

# Bold / sturdy 1600s-1700s Old-Style & Georgian serif faces that stay razor-sharp
# at gameplay distance: (path, ttc_index_or_None)
FONT_SOURCES = {
    'hoefler_black':    ('/System/Library/Fonts/Supplemental/Hoefler Text.ttc', 1),
    'baskerville_bold': ('/System/Library/Fonts/Supplemental/Baskerville.ttc', 1),
    'baskerville_semi': ('/System/Library/Fonts/Supplemental/Baskerville.ttc', 4),
    'iowan_bold':       ('/System/Library/Fonts/Supplemental/Iowan Old Style.ttc', 1),
    'palatino_bold':    ('/System/Library/Fonts/Palatino.ttc', 2),
    'charter_bold':     ('/System/Library/Fonts/Supplemental/Charter.ttc', 3),
    'cochin_bold':      ('/System/Library/Fonts/Supplemental/Cochin.ttc', 1),
    'georgia_bold':     ('/System/Library/Fonts/Supplemental/Georgia Bold.ttf', None),
}

ATLAS_W, ATLAS_H = 2048, 2048

# Atlas cell packing: (x, y, w, h) in pixels inside 2048x2048.
CELLS = {
    'chandlery':           (0,    0,    512, 448),
    'sailmaker':           (512,  0,    512, 448),
    'fish_market':         (1024, 0,    512, 448),
    'crown_anchor_hang':   (1536, 0,    512, 448),

    'dry_goods_medallion': (0,    448,  512, 448),
    'silver':              (512,  448,  512, 448),
    'printing_hang':       (1024, 448,  512, 448),
    'bindery':             (1536, 448,  512, 448),

    'apothecary':          (0,    896,  512, 448),
    'livery':              (512,  896,  512, 448),
    'baker':               (1024, 896,  512, 448),
    'tavern_hearth':       (1536, 896,  512, 448),

    'customs':             (0,    1344, 512, 352),
    'town_house':          (512,  1344, 512, 352),
    'notices':             (1024, 1344, 512, 352),
    'crown_anchor_lintel': (1536, 1344, 512, 352),

    'dry_goods_lintel':    (0,    1696, 512, 352),
    'coach_office':        (512,  1696, 512, 352),
    'sail_loft_interior':  (1024, 1696, 512, 352),
    'printer_interior':    (1536, 1696, 512, 352),
}


def run(cmd):
    subprocess.run(cmd, check=True)


def extract_ttc(ttc_path, index, out_ttf):
    """Extract a single font subface from an OpenType .ttc collection into a standalone .ttf."""
    data = Path(ttc_path).read_bytes()
    tag, _, _, num_fonts = struct.unpack_from('>4sHHI', data, 0)
    assert tag == b'ttcf' and index < num_fonts, f'Invalid TTC {ttc_path} index {index}'
    off = struct.unpack_from('>I', data, 12 + index * 4)[0]
    sfnt, num_tables, sr, es, rsh = struct.unpack_from('>IHHHH', data, off)
    tables = []
    for i in range(num_tables):
        t_tag, csum, t_off, t_len = struct.unpack_from('>4sIII', data, off + 12 + i * 16)
        tables.append((t_tag, csum, data[t_off:t_off + t_len]))
    header = struct.pack('>IHHHH', sfnt, num_tables, sr, es, rsh)
    cur = 12 + num_tables * 16
    directory = bytearray()
    body = bytearray()
    for t_tag, csum, t_bytes in tables:
        directory += struct.pack('>4sIII', t_tag, csum, cur, len(t_bytes))
        pad = (4 - len(t_bytes) % 4) % 4
        body += t_bytes + b'\x00' * pad
        cur += len(t_bytes) + pad
    Path(out_ttf).write_bytes(header + directory + body)


def prepare_fonts(tmp):
    resolved = {}
    font_dir = tmp / 'fonts'
    font_dir.mkdir(parents=True, exist_ok=True)
    for key, (src_path, idx) in FONT_SOURCES.items():
        if idx is None:
            resolved[key] = src_path
        else:
            out = font_dir / f'{key}.ttf'
            extract_ttc(src_path, idx, out)
            resolved[key] = str(out)
    return resolved


def svg_to_png(svg_text, out_path, w, h):
    svg_path = out_path.with_suffix('.svg')
    svg_path.write_text(svg_text, encoding='utf-8')
    run(['rsvg-convert', '-w', str(w), '-h', str(h), '-o', str(out_path), str(svg_path)])


# ---------------------------------------------------------------------------
# Authentic 1600s-1700s sign silhouette paths (with >= 16px transparent margin)
# ---------------------------------------------------------------------------

def shape_arched_hanging():
    outer = 'M 44,114 Q 44,64 118,54 Q 256,22 394,54 Q 468,64 468,114 L 468,382 Q 468,408 442,408 L 70,408 Q 44,408 44,382 Z'
    inner = 'M 64,122 Q 64,80 130,72 Q 256,42 382,72 Q 448,80 448,122 L 448,372 Q 448,388 432,388 L 80,388 Q 64,388 64,372 Z'
    return outer, inner

def shape_clipped_hanging():
    outer = 'M 94,40 L 418,40 L 478,100 L 478,348 L 418,408 L 94,408 L 34,348 L 34,100 Z'
    inner = 'M 104,60 L 408,60 L 458,110 L 458,338 L 408,388 L 104,388 L 54,338 L 54,110 Z'
    return outer, inner

def shape_scalloped_hanging():
    outer = ('M 92,48 L 420,48 Q 426,92 474,98 L 474,350 Q 426,356 420,400 '
             'L 92,400 Q 86,356 38,350 L 38,98 Q 86,92 92,48 Z')
    inner = ('M 106,68 L 406,68 Q 414,106 454,112 L 454,336 Q 414,342 406,380 '
             'L 106,380 Q 98,342 58,336 L 58,112 Q 98,106 106,68 Z')
    return outer, inner

def shape_baroque_tavern():
    outer = ('M 136,44 C 188,18 324,18 376,44 C 410,62 452,52 474,92 '
             'C 488,120 468,158 472,224 C 476,290 488,328 468,364 '
             'C 446,398 400,384 364,402 C 316,426 196,426 148,402 '
             'C 112,384 66,398 44,364 C 24,328 36,290 40,224 '
             'C 44,158 24,120 38,92 C 60,52 102,62 136,44 Z')
    inner = ('M 148,64 C 194,40 318,40 364,64 C 394,80 430,72 450,106 '
             'C 460,130 446,164 450,224 C 454,284 462,318 448,348 '
             'C 430,374 388,366 354,382 C 310,404 202,404 158,382 '
             'C 124,366 82,374 64,348 C 50,318 58,284 62,224 '
             'C 66,164 52,130 62,106 C 82,72 118,80 148,64 Z')
    return outer, inner

def shape_vertical_oval():
    outer = 'M 256,26 A 174,198 0 1,1 255.9,26 Z'
    inner = 'M 256,46 A 154,178 0 1,1 255.9,46 Z'
    return outer, inner

def shape_broadside_shoulder():
    outer = ('M 118,40 Q 256,16 394,40 L 418,72 L 474,72 L 474,376 '
             'L 418,376 L 394,408 Q 256,426 118,408 L 94,376 L 38,376 L 38,72 L 94,72 Z')
    inner = ('M 130,60 Q 256,38 382,60 L 404,90 L 454,90 L 454,358 '
             'L 404,358 L 382,388 Q 256,404 130,388 L 108,358 L 58,358 L 58,90 L 108,90 Z')
    return outer, inner

def shape_vertical_plaque():
    outer = 'M 86,26 L 426,26 L 426,422 L 86,422 Z'
    inner = 'M 106,46 L 406,46 L 406,402 L 106,402 Z'
    return outer, inner

def shape_heraldic_shield():
    outer = ('M 68,40 Q 162,62 256,30 Q 350,62 444,40 '
             'L 452,224 C 452,334 356,392 256,426 C 156,392 60,334 60,224 Z')
    inner = ('M 88,62 Q 172,82 256,54 Q 340,82 424,62 '
             'L 430,222 C 430,318 344,370 256,402 C 168,370 82,318 82,222 Z')
    return outer, inner

def shape_rustic_stable():
    outer = ('M 38,50 L 474,50 L 474,356 Q 410,398 348,370 Q 256,420 164,370 Q 102,398 38,356 Z')
    inner = ('M 58,70 L 454,70 L 454,342 Q 400,376 346,352 Q 256,398 166,352 Q 112,376 58,342 Z')
    return outer, inner

def shape_baker_arch():
    outer = 'M 30,154 Q 100,150 144,92 Q 256,34 368,92 Q 412,150 482,154 L 482,384 L 30,384 Z'
    inner = 'M 48,170 Q 112,166 154,110 Q 256,56 358,110 Q 400,166 464,170 L 464,366 L 48,366 Z'
    return outer, inner

def shape_hearth_crest():
    outer = ('M 32,140 Q 90,138 128,86 Q 256,28 384,86 Q 422,138 480,140 '
             'L 480,356 Q 416,360 378,388 Q 256,420 134,388 Q 96,360 32,356 Z')
    inner = ('M 52,156 Q 104,154 140,104 Q 256,50 372,104 Q 408,154 460,156 '
             'L 460,340 Q 404,344 368,370 Q 256,398 144,370 Q 108,344 52,340 Z')
    return outer, inner

def shape_customs_frieze():
    # Clean Georgian ivory-molded wooden frieze matching the Counting House portico (512x352)
    outer = 'M 22,82 L 490,82 L 490,270 L 22,270 Z'
    inner = 'M 40,100 L 472,100 L 472,252 L 40,252 Z'
    return outer, inner

def shape_civic_tablet():
    # Dignified Georgian limestone & slate civic entablature tablet for Town House (512x352)
    outer = 'M 18,74 L 494,74 L 494,278 L 18,278 Z'
    inner = 'M 36,92 L 476,92 L 476,260 L 36,260 Z'
    return outer, inner

def shape_notices_pediment():
    outer = 'M 22,122 Q 90,120 138,88 Q 256,56 374,88 Q 422,120 490,122 L 490,270 L 22,270 Z'
    inner = 'M 40,136 Q 100,134 146,104 Q 256,74 366,104 Q 412,134 472,136 L 472,254 L 40,254 Z'
    return outer, inner

def shape_narrow_lintel():
    outer = 'M 42,90 L 470,90 Q 470,114 492,114 L 492,238 Q 470,238 470,262 L 42,262 Q 42,238 20,238 L 20,114 Q 42,114 42,90 Z'
    inner = 'M 56,106 L 456,106 Q 458,126 476,128 L 476,224 Q 458,226 456,246 L 56,246 Q 54,226 36,224 L 36,128 Q 54,126 56,106 Z'
    return outer, inner

def shape_clipped_lintel():
    outer = 'M 56,78 L 456,78 L 492,114 L 492,238 L 456,274 L 56,274 L 20,238 L 20,114 Z'
    inner = 'M 68,96 L 444,96 L 474,126 L 474,226 L 444,256 L 68,256 L 38,226 L 38,126 Z'
    return outer, inner

def shape_coach_crest():
    outer = 'M 22,120 L 146,120 Q 178,52 256,44 Q 334,52 366,120 L 490,120 L 490,292 L 22,292 Z'
    inner = 'M 40,138 L 158,138 Q 188,74 256,66 Q 324,74 354,138 L 472,138 L 472,274 L 40,274 Z'
    return outer, inner

def shape_plank_notched():
    outer = 'M 24,68 L 488,68 L 488,138 L 470,176 L 488,214 L 488,284 L 24,284 L 24,214 L 42,176 L 24,138 Z'
    inner = 'M 46,86 L 466,86 L 466,144 L 450,176 L 466,208 L 466,266 L 46,266 L 46,208 L 62,176 L 46,144 Z'
    return outer, inner

def shape_printer_frame():
    outer = 'M 22,52 L 490,52 L 490,300 L 22,300 Z'
    inner = 'M 48,78 L 464,78 L 464,274 L 48,274 Z'
    return outer, inner


# ---------------------------------------------------------------------------
# Compact, crisp hand-painted 1700s trade emblems (giving generous room for bold text!)
# ---------------------------------------------------------------------------

def emblem_chandlery():
    col = '''
      <g transform="translate(256,162) scale(0.86)" opacity="0.94">
        <ellipse cx="0" cy="22" rx="92" ry="36" fill="none" stroke="#8a6c44" stroke-width="15"/>
        <ellipse cx="0" cy="22" rx="92" ry="36" fill="none" stroke="#bfa06c" stroke-width="7" stroke-dasharray="10 7"/>
        <ellipse cx="0" cy="22" rx="72" ry="26" fill="none" stroke="#6f5433" stroke-width="11"/>
        <ellipse cx="0" cy="22" rx="72" ry="26" fill="none" stroke="#b08f5a" stroke-width="5" stroke-dasharray="9 6"/>
      </g>
      <g transform="translate(256,154) scale(0.86)">
        <circle cx="0" cy="-68" r="11" fill="none" stroke="#d9b25e" stroke-width="4.5"/>
        <path d="M -26,-50 Q 0,-70 26,-50 L 34,-36 L -34,-36 Z" fill="#a8843f" stroke="#2c2214" stroke-width="2.5"/>
        <rect x="-28" y="-36" width="56" height="68" rx="4" fill="#e2b454" stroke="#362815" stroke-width="3"/>
        <rect x="-20" y="-28" width="40" height="52" rx="2" fill="#f5e6b6" opacity="0.92"/>
        <path d="M -20,-28 L 20,24 M 20,-28 L -20,24 M 0,-28 L 0,24" stroke="#5d4520" stroke-width="3"/>
        <ellipse cx="0" cy="4" rx="8" ry="15" fill="#f7c862"/>
        <ellipse cx="0" cy="7" rx="4" ry="8" fill="#fff7dc"/>
        <path d="M -34,32 L 34,32 L 24,48 L -24,48 Z" fill="#a8843f" stroke="#2c2214" stroke-width="2.5"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,154) scale(0.86)" fill="#c8c8c8">
        <path d="M -26,-50 Q 0,-70 26,-50 L 34,-36 L -34,-36 Z"/>
        <rect x="-28" y="-36" width="56" height="68" rx="4" fill="none" stroke="#d0d0d0" stroke-width="6"/>
        <path d="M -34,32 L 34,32 L 24,48 L -24,48 Z"/>
      </g>
    '''
    return col, gilt

def emblem_sailmaker():
    col = '''
      <g transform="translate(256,162) scale(0.84)">
        <rect x="-5" y="-86" width="10" height="148" fill="#563e27" stroke="#24190f" stroke-width="2"/>
        <rect x="-92" y="-62" width="184" height="9" rx="3" fill="#684b30" stroke="#24190f" stroke-width="2"/>
        <path d="M 5,-82 L 46,-74 L 36,-67 L 5,-64 Z" fill="#ab3e2d"/>
        <path d="M -78,-53 Q -92,8 -68,54 Q 0,34 74,54 Q 94,4 78,-53 Z" fill="#e8dcc0" stroke="#3c3022" stroke-width="3"/>
        <path d="M -68,-53 Q -74,2 -54,48 M -26,-53 Q -30,0 -20,42 M 24,-53 Q 30,0 22,42 M 64,-53 Q 74,2 56,48" fill="none" stroke="#bfa985" stroke-width="2.5"/>
        <path d="M -75,-12 Q 0,-22 76,-12" fill="none" stroke="#396084" stroke-width="3.2" stroke-dasharray="7 5"/>
        <path d="M -78,-53 L -98,42 M 78,-53 L 98,42" stroke="#755d40" stroke-width="2.2"/>
      </g>
    '''
    return col, ''

def emblem_fish_market():
    col = '''
      <g transform="translate(256,158) scale(0.92)">
        <path d="M -38,-32 Q -6,-62 28,-46 Q 10,-26 -38,-32 Z" fill="#a8b4b5" stroke="#243036" stroke-width="2.5"/>
        <path d="M 28,-38 Q 56,-54 78,-36 Q 58,-22 28,-38 Z" fill="#a8b4b5" stroke="#243036" stroke-width="2.5"/>
        <path d="M -22,30 Q 8,54 44,34 Q 16,24 -22,30 Z" fill="#95a1a3" stroke="#243036" stroke-width="2.5"/>
        <path d="M 88,0 L 136,-34 Q 118,0 136,34 Z" fill="#bfc8c6" stroke="#243036" stroke-width="3"/>
        <path d="M -128,4 C -96,-38 -24,-44 46,-26 C 74,-18 92,-8 102,0 C 92,8 74,20 42,28 C -26,44 -96,36 -128,4 Z"
              fill="#d8ddd2" stroke="#243036" stroke-width="3.5"/>
        <path d="M -124,2 C -94,-34 -24,-40 46,-23 C 74,-16 90,-7 99,-1 C 50,-4 -40,-6 -124,2 Z"
              fill="#94a4a9" opacity="0.58"/>
        <path d="M -78,-22 Q -62,2 -76,24" fill="none" stroke="#303d44" stroke-width="3"/>
        <path d="M -68,-6 Q 10,-12 86,-2" fill="none" stroke="#edf0e0" stroke-width="2.5" opacity="0.85"/>
        <circle cx="-98" cy="-5" r="6" fill="#e2be64" stroke="#1e272b" stroke-width="2"/>
        <circle cx="-99" cy="-5" r="2.5" fill="#1b2226"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,158) scale(0.92)" fill="#b0b0b0">
        <path d="M -128,4 C -96,-38 -24,-44 46,-26 C 74,-18 92,-8 102,0 C 92,8 74,20 42,28 C -26,44 -96,36 -128,4 Z"/>
      </g>
    '''
    return col, gilt

def emblem_crown_anchor(cy=150, scale=0.76):
    col = f'''
      <g transform="translate(256,{cy}) scale({scale})">
        <g stroke="#292012" stroke-width="2.5">
          <circle cx="0" cy="-22" r="14" fill="none" stroke="#d9b15a" stroke-width="6"/>
          <rect x="-46" y="-8" width="92" height="11" rx="3" fill="#c49844"/>
          <rect x="-6" y="-8" width="12" height="84" rx="2" fill="#e0b964"/>
          <path d="M -62,40 C -58,76 -26,88 0,88 C 26,88 58,76 62,40 L 48,44 C 42,66 22,74 0,74 C -22,74 -42,66 -48,44 Z" fill="#dbb25a"/>
          <path d="M -68,36 L -50,24 L -46,48 Z M 68,36 L 50,24 L 46,48 Z" fill="#ecc774"/>
        </g>
        <path d="M -10,-16 C -34,8 30,22 18,48 C 10,64 -26,60 -36,74" fill="none" stroke="#a68049" stroke-width="6" stroke-linecap="round"/>
        <path d="M -10,-16 C -34,8 30,22 18,48 C 10,64 -26,60 -36,74" fill="none" stroke="#e0bf82" stroke-width="2.5" stroke-dasharray="6 5"/>
        <g transform="translate(0,-66)">
          <path d="M -38,14 Q -42,-16 0,-22 Q 42,-16 38,14 Z" fill="#8e281f"/>
          <path d="M -42,14 C -46,-16 -14,-30 0,-30 C 14,-30 46,-16 42,14" fill="none" stroke="#ecc76d" stroke-width="6"/>
          <path d="M 0,-30 L 0,14" stroke="#ecc76d" stroke-width="5"/>
          <circle cx="0" cy="-35" r="5.5" fill="#f0d07a" stroke="#3a2a11" stroke-width="1.5"/>
          <path d="M 0,-46 L 0,-38 M -4,-42 L 4,-42" stroke="#f0d07a" stroke-width="2.6"/>
          <path d="M -46,12 L 46,12 L 40,28 L -40,28 Z" fill="#e6be62" stroke="#2c200e" stroke-width="2.5"/>
          <circle cx="-26" cy="20" r="3.5" fill="#a82e24"/>
          <circle cx="0" cy="20" r="4" fill="#2f6652"/>
          <circle cx="26" cy="20" r="3.5" fill="#a82e24"/>
        </g>
      </g>
    '''
    gilt = f'''
      <g transform="translate(256,{cy}) scale({scale})" fill="#d4d4d4">
        <rect x="-46" y="-8" width="92" height="11" rx="3"/>
        <rect x="-6" y="-8" width="12" height="84" rx="2"/>
        <path d="M -62,40 C -58,76 -26,88 0,88 C 26,88 58,76 62,40 L 48,44 C 42,66 22,74 0,74 C -22,74 -42,66 -48,44 Z"/>
        <path d="M -46,-54 L 46,-54 L 40,-38 L -40,-38 Z"/>
      </g>
    '''
    return col, gilt

def emblem_dry_goods():
    # Pure pictorial merchant medallion (scales + folded cloth bolt, bold & clean without tiny cursive)
    col = '''
      <g transform="translate(256,244) scale(1.12)">
        <rect x="-68" y="42" width="136" height="44" rx="8" fill="#9a4032" stroke="#2c1712" stroke-width="3"/>
        <rect x="-60" y="50" width="120" height="28" rx="4" fill="#b45341" opacity="0.72"/>
        <path d="M -42,42 L -42,86 M 42,42 L 42,86" stroke="#e2c17a" stroke-width="4.5"/>
        <rect x="-5" y="-114" width="10" height="148" fill="#dbb25e" stroke="#312410" stroke-width="2.2"/>
        <path d="M -38,34 L 38,34 L 26,18 L -26,18 Z" fill="#c49a46" stroke="#312410" stroke-width="2.2"/>
        <circle cx="0" cy="-120" r="10" fill="none" stroke="#e6c06a" stroke-width="5"/>
        <path d="M -86,-82 Q 0,-102 86,-82" fill="none" stroke="#ecc672" stroke-width="8" stroke-linecap="round"/>
        <path d="M -82,-80 L -102,-8 M -82,-80 L -62,-8 M 82,-80 L 62,-8 M 82,-80 L 102,-8" stroke="#d4b064" stroke-width="2.8"/>
        <path d="M -108,-8 Q -82,18 -56,-8 Z" fill="#e2ba64" stroke="#312410" stroke-width="2.5"/>
        <path d="M 56,-8 Q 82,18 108,-8 Z" fill="#e2ba64" stroke="#312410" stroke-width="2.5"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,244) scale(1.12)" fill="#d0d0d0">
        <rect x="-5" y="-114" width="10" height="148"/>
        <path d="M -86,-82 Q 0,-102 86,-82" fill="none" stroke="#d4d4d4" stroke-width="8"/>
        <path d="M -108,-8 Q -82,18 -56,-8 Z M 56,-8 Q 82,18 108,-8 Z"/>
      </g>
    '''
    return col, gilt

def emblem_silver():
    col = '''
      <g transform="translate(248,168) scale(0.84)">
        <path d="M 44,-46 C 98,-52 104,18 58,42 C 44,50 40,36 52,28 C 76,12 74,-26 42,-28"
              fill="none" stroke="#d6dddc" stroke-width="11" stroke-linecap="round"/>
        <path d="M -42,-58 L 42,-58 L 52,68 L -52,68 Z" fill="#dce2e0" stroke="#2c3535" stroke-width="3.5"/>
        <path d="M -28,-56 L -10,-56 L -14,66 L -34,66 Z" fill="#f4f8f6" opacity="0.78"/>
        <path d="M 16,-56 L 38,-56 L 46,66 L 22,66 Z" fill="#929d9c" opacity="0.54"/>
        <rect x="-48" y="4" width="96" height="8" rx="3" fill="#c2cbca" stroke="#2c3535" stroke-width="2"/>
        <path d="M -58,64 L 58,64 L 64,78 L -64,78 Z" fill="#cbd4d2" stroke="#2c3535" stroke-width="2.5"/>
        <path d="M -48,-58 Q 0,-96 48,-58 Z" fill="#e5ebe9" stroke="#2c3535" stroke-width="3"/>
        <circle cx="0" cy="-98" r="6" fill="#f4f8f6" stroke="#2c3535" stroke-width="2"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(248,168) scale(0.84)" fill="#d8d8d8">
        <path d="M -42,-58 L 42,-58 L 52,68 L -52,68 Z"/>
        <path d="M -48,-58 Q 0,-96 48,-58 Z"/>
      </g>
    '''
    return col, gilt

def emblem_printing():
    col = '''
      <g transform="translate(256,144) scale(0.82)">
        <rect x="-112" y="-60" width="224" height="106" rx="6" fill="#e8dcc0" stroke="#362319" stroke-width="3"/>
        <rect x="-104" y="-52" width="208" height="90" rx="3" fill="none" stroke="#8e2c22" stroke-width="2.2"/>
        <rect x="-46" y="-42" width="12" height="78" fill="#2c1e16"/>
        <rect x="34" y="-42" width="12" height="78" fill="#2c1e16"/>
        <rect x="-56" y="-42" width="112" height="13" fill="#2c1e16"/>
        <rect x="-5" y="-29" width="10" height="34" fill="#4f3b2a"/>
        <path d="M 5,-12 L 64,-20" stroke="#962e23" stroke-width="6" stroke-linecap="round"/>
        <rect x="-32" y="2" width="64" height="10" fill="#2c1e16"/>
        <rect x="-66" y="18" width="132" height="12" fill="#3b281c"/>
        <rect x="-24" y="13" width="48" height="6" fill="#f7f0de" stroke="#2c1e16" stroke-width="1.5"/>
        <path d="M -86,-2 Q -74,-18 -64,-2 Q -74,14 -86,-2 Z" fill="#962e23"/>
        <path d="M 86,-2 Q 74,-18 64,-2 Q 74,14 86,-2 Z" fill="#962e23"/>
      </g>
    '''
    return col, ''

def emblem_bindery():
    col = '''
      <g transform="translate(256,162) scale(0.86)">
        <path d="M -68,-64 L 54,-78 L 74,56 L -48,72 Z" fill="#7c2920" stroke="#24130d" stroke-width="3.5"/>
        <path d="M -68,-64 L -48,-66 L -28,68 L -48,72 Z" fill="#581d16" stroke="#24130d" stroke-width="2.5"/>
        <path d="M -64,-42 L -44,-44 M -60,-16 L -40,-18 M -56,10 L -36,8 M -52,36 L -32,34" stroke="#e4be68" stroke-width="4.5"/>
        <path d="M -34,-54 L 42,-63 L 58,44 L -18,54 Z" fill="none" stroke="#e4be68" stroke-width="2.8"/>
        <path d="M 12,-28 L 28,-4 L 12,20 L -4,-4 Z" fill="#e4be68"/>
        <path d="M 54,-78 L 66,-68 L 84,62 L 74,56 Z" fill="#e8dbc0" stroke="#24130d" stroke-width="2"/>
        <rect x="44" y="-32" width="22" height="10" rx="2" fill="#e4be68" stroke="#24130d" stroke-width="1.8"/>
        <rect x="52" y="12" width="22" height="10" rx="2" fill="#e4be68" stroke="#24130d" stroke-width="1.8"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,162) scale(0.86)" fill="#c8c8c8">
        <path d="M 12,-28 L 28,-4 L 12,20 L -4,-4 Z"/>
        <rect x="44" y="-32" width="22" height="10" rx="2"/>
        <rect x="52" y="12" width="22" height="10" rx="2"/>
      </g>
    '''
    return col, gilt

def emblem_apothecary():
    col = '''
      <g transform="translate(256,154) scale(0.86)">
        <g stroke="#8aa672" stroke-width="3.2" fill="#7a9862">
          <path d="M -52,44 Q -96,12 -86,-42" fill="none"/>
          <ellipse cx="-92" cy="-22" rx="13" ry="6" transform="rotate(-35 -92 -22)"/>
          <ellipse cx="-84" cy="4" rx="14" ry="6" transform="rotate(-20 -84 4)"/>
          <ellipse cx="-70" cy="26" rx="12" ry="5" transform="rotate(-10 -70 26)"/>
          <path d="M 52,44 Q 96,12 86,-42" fill="none"/>
          <ellipse cx="92" cy="-22" rx="13" ry="6" transform="rotate(35 92 -22)"/>
          <ellipse cx="84" cy="4" rx="14" ry="6" transform="rotate(20 84 4)"/>
          <ellipse cx="70" cy="26" rx="12" ry="5" transform="rotate(10 70 26)"/>
        </g>
        <path d="M 10,-6 L 44,-68 C 52,-82 68,-72 60,-58 L 24,2 Z" fill="#e5c16a" stroke="#2c2210" stroke-width="3"/>
        <path d="M -58,-18 L 58,-18 L 44,44 Q 0,58 -44,44 Z" fill="#dcb358" stroke="#2c2210" stroke-width="3.5"/>
        <rect x="-64" y="-26" width="128" height="12" rx="5" fill="#edd07c" stroke="#2c2210" stroke-width="3"/>
        <path d="M -42,42 L 42,42 L 50,58 L -50,58 Z" fill="#c29a44" stroke="#2c2210" stroke-width="2.5"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,154) scale(0.86)" fill="#d4d4d4">
        <path d="M -58,-18 L 58,-18 L 44,44 Q 0,58 -44,44 Z"/>
        <rect x="-64" y="-26" width="128" height="12" rx="5"/>
        <path d="M 10,-6 L 44,-68 C 52,-82 68,-72 60,-58 L 24,2 Z"/>
      </g>
    '''
    return col, gilt

def emblem_livery():
    col = '''
      <g transform="translate(256,158) scale(0.86)">
        <circle cx="0" cy="-64" r="14" fill="none" stroke="#dcb35e" stroke-width="5"/>
        <path d="M -48,66 C -84,22 -84,-58 0,-60 C 84,-58 84,22 48,66 L 30,52 C 56,18 56,-34 0,-36 C -56,-34 -56,18 -30,52 Z"
              fill="#ccc6b6" stroke="#26211c" stroke-width="3.5"/>
        <path d="M -38,54 C -68,18 -68,-46 0,-48 C 68,-46 68,18 38,54" fill="none" stroke="#453d34" stroke-width="4"/>
        <g fill="#231e19">
          <circle cx="-54" cy="24" r="4"/><circle cx="-59" cy="-4" r="4"/><circle cx="-46" cy="-30" r="4"/>
          <circle cx="54" cy="24" r="4"/><circle cx="59" cy="-4" r="4"/><circle cx="46" cy="-30" r="4"/>
        </g>
        <rect x="-52" y="54" width="22" height="14" rx="2" fill="#aca596" stroke="#26211c" stroke-width="2"/>
        <rect x="30" y="54" width="22" height="14" rx="2" fill="#aca596" stroke="#26211c" stroke-width="2"/>
      </g>
    '''
    gilt = '''
      <g transform="translate(256,158) scale(0.86)" fill="#b0b0b0">
        <path d="M -48,66 C -84,22 -84,-58 0,-60 C 84,-58 84,22 48,66 L 30,52 C 56,18 56,-34 0,-36 C -56,-34 -56,18 -30,52 Z"/>
      </g>
    '''
    return col, gilt

def emblem_baker():
    col = '''
      <g transform="translate(256,160) scale(0.82)">
        <g stroke="#e4be66" stroke-width="3.4" fill="#edca76">
          <path d="M -84,22 Q -38,-4 0,-42 M 84,22 Q 38,-4 0,-42" fill="none"/>
          <ellipse cx="-56" cy="-4" rx="13" ry="5" transform="rotate(-32 -56 -4)"/>
          <ellipse cx="-38" cy="-18" rx="13" ry="5" transform="rotate(-38 -38 -18)"/>
          <ellipse cx="-18" cy="-32" rx="12" ry="5" transform="rotate(-44 -18 -32)"/>
          <ellipse cx="56" cy="-4" rx="13" ry="5" transform="rotate(32 56 -4)"/>
          <ellipse cx="38" cy="-18" rx="13" ry="5" transform="rotate(38 38 -18)"/>
          <ellipse cx="18" cy="-32" rx="12" ry="5" transform="rotate(44 18 -32)"/>
        </g>
        <path d="M -46,24 C -46,-14 46,-14 46,24 Z" fill="#daa95e" stroke="#3c2313" stroke-width="3"/>
        <path d="M -22,-2 Q -12,10 -16,22 M 0,-6 Q 6,8 2,22 M 22,-2 Q 26,10 20,22" fill="none" stroke="#6f431d" stroke-width="3"/>
        <path d="M -52,24 L 52,24" stroke="#f0d28c" stroke-width="3"/>
      </g>
    '''
    return col, ''

def emblem_coach_wheel():
    spokes = ''.join(
        f'<line x1="0" y1="0" x2="{30*__import__("math").cos(i*3.14159/4):.1f}" '
        f'y2="{30*__import__("math").sin(i*3.14159/4):.1f}" stroke="#e4be66" stroke-width="3.2"/>'
        for i in range(8)
    )
    col = f'''
      <g transform="translate(256,112)">
        <circle cx="0" cy="0" r="30" fill="none" stroke="#edd07a" stroke-width="6"/>
        <circle cx="0" cy="0" r="30" fill="none" stroke="#422a16" stroke-width="1.5"/>
        {spokes}
        <circle cx="0" cy="0" r="7" fill="#edd07a" stroke="#3c2614" stroke-width="2"/>
      </g>
    '''
    gilt = '<circle cx="256" cy="112" r="30" fill="none" stroke="#d0d0d0" stroke-width="7"/>'
    return col, gilt

def emblem_compass_star():
    col = '''
      <g transform="translate(82,176) scale(0.56)">
        <circle cx="0" cy="0" r="36" fill="none" stroke="#e5d6b2" stroke-width="2.8"/>
        <path d="M 0,-42 L 9,-9 L 42,0 L 9,9 L 0,42 L -9,9 L -42,0 L -9,-9 Z" fill="#e5d6b2"/>
        <circle cx="0" cy="0" r="5" fill="#2b3d4a"/>
      </g>
      <g transform="translate(430,176) scale(0.56)">
        <circle cx="0" cy="0" r="36" fill="none" stroke="#e5d6b2" stroke-width="2.8"/>
        <path d="M 0,-42 L 9,-9 L 42,0 L 9,9 L 0,42 L -9,9 L -42,0 L -9,-9 Z" fill="#e5d6b2"/>
        <circle cx="0" cy="0" r="5" fill="#2b3d4a"/>
      </g>
    '''
    return col, ''

def ornament_fleurons(y=192, xs=(68, 444), fill='#e5d2a4'):
    s = ''
    for x in xs:
        s += f'''
          <g transform="translate({x},{y}) scale(0.82)">
            <path d="M -16,0 Q -6,-10 0,0 Q 6,-10 16,0 Q 6,10 0,0 Q -6,10 -16,0 Z" fill="{fill}"/>
            <circle cx="0" cy="0" r="3" fill="{fill}"/>
          </g>
        '''
    return s, ''


# ---------------------------------------------------------------------------
# Sign Specifications: 20 unique, BOLD, effortlessly legible 1600s-1700s Boston signs
# ---------------------------------------------------------------------------

def build_sign_specs():
    return [
        dict(
            key='chandlery',
            shape=shape_arched_hanging(),
            substrate='oak',
            bg='#1b2e40',
            frame='#3b2a1b',
            trim='#d9b25e',
            gilt_trim=True,
            planks=4,
            emblem=emblem_chandlery(),
            lines=[('Chandlery', 'iowan_bold', 64, 342, '#f5e4b8', True)],
            rough=166,
        ),
        dict(
            key='sailmaker',
            shape=shape_clipped_hanging(),
            substrate='oak',
            bg='#1d3629',
            frame='#453220',
            trim='#e2d0a6',
            gilt_trim=False,
            planks=4,
            emblem=emblem_sailmaker(),
            lines=[('Sailmaker', 'hoefler_black', 70, 340, '#f7ebd0', False)],
            rough=180,
        ),
        dict(
            key='fish_market',
            shape=shape_scalloped_hanging(),
            substrate='oak',
            bg='#213a4b',
            frame='#4b3928',
            trim='#d8cfb4',
            gilt_trim=False,
            planks=4,
            emblem=emblem_fish_market(),
            lines=[('Fish Market', 'iowan_bold', 58, 334, '#f6edd8', False)],
            rough=186,
        ),
        dict(
            key='crown_anchor_hang',
            shape=shape_baroque_tavern(),
            substrate='oak',
            bg='#15291e',
            frame='#2a1e14',
            trim='#deb65e',
            gilt_trim=True,
            planks=5,
            emblem=emblem_crown_anchor(cy=150, scale=0.72),
            lines=[
                ('Crown &', 'hoefler_black', 66, 294, '#f7da8c', True),
                ('Anchor', 'hoefler_black', 68, 358, '#f7da8c', True),
            ],
            rough=155,
        ),
        dict(
            key='dry_goods_medallion',
            shape=shape_vertical_oval(),
            substrate='oak',
            bg='#1d2d3d',
            frame='#312519',
            trim='#deb660',
            gilt_trim=True,
            planks=0,
            emblem=emblem_dry_goods(),
            lines=[],
            rough=160,
        ),
        dict(
            key='silver',
            shape=shape_vertical_oval(),
            substrate='oak',
            bg='#243330',
            frame='#252928',
            trim='#d4dcdb',
            gilt_trim=True,
            planks=0,
            emblem=emblem_silver(),
            lines=[('Silver', 'charter_bold', 76, 342, '#f0f5f3', True)],
            rough=150,
        ),
        dict(
            key='printing_hang',
            shape=shape_broadside_shoulder(),
            substrate='oak',
            bg='#5c201a',
            frame='#2f1d14',
            trim='#e2be6e',
            gilt_trim=True,
            planks=0,
            emblem=emblem_printing(),
            lines=[
                ('Printing', 'palatino_bold', 74, 286, '#faf0d6', False),
                ('Office', 'palatino_bold', 70, 354, '#f4d894', True),
            ],
            rough=168,
        ),
        dict(
            key='bindery',
            shape=shape_vertical_plaque(),
            substrate='oak',
            bg='#1c3525',
            frame='#3a2516',
            trim='#deb55e',
            gilt_trim=True,
            planks=0,
            emblem=emblem_bindery(),
            lines=[('Bindery', 'hoefler_black', 66, 346, '#f7dd94', True)],
            rough=158,
        ),
        dict(
            key='apothecary',
            shape=shape_heraldic_shield(),
            substrate='oak',
            bg='#21362c',
            frame='#282520',
            trim='#deb55e',
            gilt_trim=True,
            planks=0,
            emblem=emblem_apothecary(),
            lines=[('Apothecary', 'hoefler_black', 46, 302, '#f7df98', True)],
            rough=164,
        ),
        dict(
            key='livery',
            shape=shape_rustic_stable(),
            substrate='oak',
            bg='#273825',
            frame='#422e1d',
            trim='#d8cca8',
            gilt_trim=False,
            planks=4,
            emblem=emblem_livery(),
            lines=[('Livery', 'iowan_bold', 78, 326, '#f6ebd4', False)],
            rough=192,
        ),
        dict(
            key='baker',
            shape=shape_baker_arch(),
            substrate='oak',
            bg='#6e251c',
            frame='#3f2819',
            trim='#ebd08a',
            gilt_trim=False,
            planks=3,
            emblem=emblem_baker(),
            lines=[('Baker', 'cochin_bold', 96, 314, '#fbf0d8', False)],
            rough=176,
        ),
        dict(
            key='tavern_hearth',
            shape=shape_hearth_crest(),
            substrate='oak',
            bg='#162a1f',
            frame='#342215',
            trim='#deb65e',
            gilt_trim=True,
            planks=3,
            emblem=emblem_crown_anchor(cy=166, scale=0.68),
            lines=[('Crown & Anchor', 'hoefler_black', 44, 320, '#f7db8e', True)],
            rough=155,
        ),

        # --- Compact horizontal plaques, civic entablatures & interior boards (512x352) ---
        # Customs: matches Counting House's exact dark bottle-green doors & warm ivory Georgian woodwork!
        dict(
            key='customs',
            shape=shape_customs_frieze(),
            substrate='oak',
            bg='#162c24',
            frame='#b9ae95',
            trim='#dfc070',
            gilt_trim=True,
            planks=0,
            emblem=('', ''),
            lines=[('CUSTOMS', 'baskerville_bold', 72, 202, '#f7e1a0', True)],
            rough=172,
        ),
        # Town House: dignified warm limestone-framed slate tablet with big bold Baskerville capitals!
        dict(
            key='town_house',
            shape=shape_civic_tablet(),
            substrate='stone',
            bg='#20262c',
            frame='#b7ac96',
            trim='#e2cc92',
            gilt_trim=True,
            planks=0,
            emblem=('', ''),
            lines=[('TOWN HOUSE', 'baskerville_bold', 55, 196, '#f8e9bc', True)],
            rough=192,
        ),
        dict(
            key='notices',
            shape=shape_notices_pediment(),
            substrate='oak',
            bg='#382719',
            frame='#23180f',
            trim='#cca96e',
            gilt_trim=False,
            planks=2,
            emblem=ornament_fleurons(194, (66, 446), '#dec996'),
            lines=[('NOTICES', 'baskerville_bold', 66, 214, '#f6ebd0', False)],
            rough=194,
        ),
        dict(
            key='crown_anchor_lintel',
            shape=shape_narrow_lintel(),
            substrate='oak',
            bg='#17261d',
            frame='#2f1f14',
            trim='#d9b25e',
            gilt_trim=True,
            planks=2,
            emblem=('', ''),
            lines=[('Crown & Anchor', 'hoefler_black', 47, 194, '#f6db8e', True)],
            rough=162,
        ),
        dict(
            key='dry_goods_lintel',
            shape=shape_clipped_lintel(),
            substrate='oak',
            bg='#1b2e40',
            frame='#39281a',
            trim='#e4d2a6',
            gilt_trim=False,
            planks=2,
            emblem=('', ''),
            lines=[('Dry Goods', 'baskerville_bold', 74, 202, '#f8eed6', False)],
            rough=176,
        ),
        dict(
            key='coach_office',
            shape=shape_coach_crest(),
            substrate='oak',
            bg='#68231a',
            frame='#352114',
            trim='#e4c172',
            gilt_trim=True,
            planks=3,
            emblem=emblem_coach_wheel(),
            lines=[('Coach Office', 'cochin_bold', 70, 232, '#faf0d6', False)],
            rough=172,
        ),
        dict(
            key='sail_loft_interior',
            shape=shape_plank_notched(),
            substrate='oak',
            bg='#243844',
            frame='#4e3925',
            trim='#dcd0b2',
            gilt_trim=False,
            planks=3,
            emblem=emblem_compass_star(),
            lines=[('Sail Loft', 'charter_bold', 68, 200, '#f8efda', False)],
            rough=188,
        ),
        dict(
            key='printer_interior',
            shape=shape_printer_frame(),
            substrate='oak',
            bg='#e2d4b4',
            frame='#342114',
            trim='#8a281e',
            gilt_trim=False,
            planks=0,
            emblem=(
                '<rect x="60" y="90" width="392" height="172" fill="none" stroke="#3c2a1e" stroke-width="2.8"/>'
                '<path d="M 88,116 L 424,116 M 88,236 L 424,236" stroke="#8f291e" stroke-width="2.5"/>',
                ''
            ),
            lines=[
                ('Type', 'palatino_bold', 68, 198, '#1a120d', False),
                ('&', 'hoefler_black', 66, 198, '#8f291e', False),
                ('Ink', 'palatino_bold', 68, 198, '#1a120d', False),
            ],
            inline_words=True,
            rough=188,
        ),
    ]


def render_cell(spec, fonts, tmp):
    key = spec['key']
    _, _, w, h = CELLS[key]
    outer, inner = spec['shape']
    cell_dir = tmp / key
    cell_dir.mkdir(parents=True, exist_ok=True)

    planks_svg = ''
    if spec['planks'] > 1:
        step = h / (spec['planks'] + 1)
        for i in range(1, spec['planks'] + 1):
            py = int(i * step)
            planks_svg += f'<line x1="0" y1="{py}" x2="{w}" y2="{py}" stroke="#000000" stroke-opacity="0.30" stroke-width="3"/>'
            planks_svg += f'<line x1="0" y1="{py+2}" x2="{w}" y2="{py+2}" stroke="#ffffff" stroke-opacity="0.10" stroke-width="1.5"/>'

    mask_svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">
      <path d="{outer}" fill="#ffffff"/>
    </svg>'''
    mask_png = cell_dir / 'mask.png'
    svg_to_png(mask_svg, mask_png, w, h)

    emblem_col, emblem_gilt = spec['emblem']
    base_svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">
      <defs>
        <linearGradient id="age" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0%" stop-color="#ffffff" stop-opacity="0.09"/>
          <stop offset="50%" stop-color="#ffffff" stop-opacity="0.00"/>
          <stop offset="100%" stop-color="#000000" stop-opacity="0.22"/>
        </linearGradient>
        <clipPath id="clipOuter"><path d="{outer}"/></clipPath>
        <clipPath id="clipInner"><path d="{inner}"/></clipPath>
      </defs>
      <g clip-path="url(#clipOuter)">
        <path d="{outer}" fill="{spec['frame']}"/>
        <path d="{outer}" fill="none" stroke="#ffffff" stroke-opacity="0.22" stroke-width="7"/>
        <path d="{outer}" fill="none" stroke="#000000" stroke-opacity="0.45" stroke-width="3"/>
        <path d="{inner}" fill="{spec['bg']}"/>
        <g clip-path="url(#clipInner)">{planks_svg}</g>
        <path d="{inner}" fill="none" stroke="#000000" stroke-opacity="0.46" stroke-width="8"/>
        <path d="{inner}" fill="none" stroke="{spec['trim']}" stroke-width="3.6" stroke-opacity="0.92"/>
        <rect width="{w}" height="{h}" fill="url(#age)"/>
        {emblem_col}
      </g>
    </svg>'''
    base_png = cell_dir / 'base.png'
    svg_to_png(base_svg, base_png, w, h)

    relief_planks = ''
    if spec['planks'] > 1:
        step = h / (spec['planks'] + 1)
        for i in range(1, spec['planks'] + 1):
            py = int(i * step)
            relief_planks += f'<line x1="0" y1="{py}" x2="{w}" y2="{py}" stroke="#303030" stroke-width="4"/>'

    relief_svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">
      <rect width="{w}" height="{h}" fill="#404040"/>
      <path d="{outer}" fill="#d8d8d8"/>
      <path d="{inner}" fill="#909090"/>
      <g>{relief_planks}</g>
      <path d="{inner}" fill="none" stroke="#e4e4e4" stroke-width="4"/>
    </svg>'''
    relief_png = cell_dir / 'relief_base.png'
    svg_to_png(relief_svg, relief_png, w, h)

    gilt_trim_svg = f'<path d="{inner}" fill="none" stroke="#c8c8c8" stroke-width="4"/>' if spec['gilt_trim'] else ''
    gilt_svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}">
      <rect width="{w}" height="{h}" fill="#000000"/>
      {gilt_trim_svg}
      {emblem_gilt}
    </svg>'''
    gilt_png = cell_dir / 'gilt_base.png'
    svg_to_png(gilt_svg, gilt_png, w, h)

    text_png = cell_dir / 'text.png'
    text_mask_png = cell_dir / 'text_mask.png'
    text_gilt_png = cell_dir / 'text_gilt.png'
    cmd_col = ['magick', '-size', f'{w}x{h}', 'xc:none']
    cmd_msk = ['magick', '-size', f'{w}x{h}', 'xc:black']
    cmd_glt = ['magick', '-size', f'{w}x{h}', 'xc:black']

    if spec.get('inline_words'):
        offsets = [(-104, 0), (8, 2), (102, 0)]
        for (txt, font_key, pt, _, color, is_gilt), (ox, oy) in zip(spec['lines'], offsets):
            fpath = fonts[font_key]
            sign_x = f'+{ox}' if ox >= 0 else str(ox)
            sign_y = f'+{oy}' if oy >= 0 else str(oy)
            cmd_col += ['-font', fpath, '-pointsize', str(pt), '-gravity', 'Center',
                        '-fill', color, '-annotate', f'{sign_x}{sign_y}', txt]
            cmd_msk += ['-font', fpath, '-pointsize', str(pt), '-gravity', 'Center',
                        '-fill', '#d0d0d0', '-annotate', f'{sign_x}{sign_y}', txt]
    else:
        for txt, font_key, pt, baseline_y, color, is_gilt in spec['lines']:
            fpath = fonts[font_key]
            top_y = baseline_y - int(pt * 0.80)
            shadow_col = 'rgba(8,6,4,0.85)'
            cmd_col += ['-font', fpath, '-pointsize', str(pt), '-gravity', 'North',
                        '-fill', shadow_col, '-annotate', f'+2+{top_y+3}', txt,
                        '-stroke', 'rgba(10,8,6,0.45)', '-strokewidth', '1',
                        '-fill', color, '-annotate', f'+0+{top_y}', txt,
                        '-stroke', 'none']
            cmd_msk += ['-font', fpath, '-pointsize', str(pt), '-gravity', 'North',
                        '-fill', '#f0f0f0', '-annotate', f'+0+{top_y}', txt]
            if is_gilt:
                cmd_glt += ['-font', fpath, '-pointsize', str(pt), '-gravity', 'North',
                            '-fill', '#d8d8d8', '-annotate', f'+0+{top_y}', txt]

    run(cmd_col + [str(text_png)])
    run(cmd_msk + [str(text_mask_png)])
    run(cmd_glt + [str(text_gilt_png)])

    grain_src = STONE_TEX if spec['substrate'] == 'stone' else OAK_TEX
    seed_x = (hash(key) & 0x1FF) % 640
    seed_y = ((hash(key) >> 9) & 0x1FF) % 640
    grain_png = cell_dir / 'grain.png'
    grain_lo, grain_hi = ('38%', '62%') if spec['substrate'] == 'stone' else ('42%', '58%')
    run([
        'magick', str(grain_src),
        '-crop', f'{w}x{h}+{seed_x}+{seed_y}', '+repage',
        '-colorspace', 'Gray',
        '-auto-level',
        '+level', f'{grain_lo},{grain_hi}',
        str(grain_png)
    ])

    col_out = cell_dir / 'color.png'
    run([
        'magick', str(base_png),
        str(grain_png), '-compose', 'Overlay', '-composite',
        str(text_png), '-compose', 'Over', '-composite',
        '(', str(grain_png), '+level', '47%,53%', ')',
        '-compose', 'Overlay', '-composite',
        '-modulate', '108,92,100',
        str(mask_png), '-alpha', 'Off', '-compose', 'CopyOpacity', '-composite',
        str(col_out)
    ])

    r_png = cell_dir / 'ch_r.png'
    g_png = cell_dir / 'ch_g.png'
    b_png = cell_dir / 'ch_b.png'
    m_out = cell_dir / 'mat.png'

    run([
        'magick', str(relief_png), '-blur', '0x2.2',
        str(text_mask_png), '-compose', 'Lighten', '-composite',
        '(', str(grain_png), '-evaluate', 'Multiply', '0.25', ')',
        '-compose', 'Overlay', '-composite',
        '-colorspace', 'Gray',
        str(r_png)
    ])
    run([
        'magick', str(gilt_png),
        str(text_gilt_png), '-compose', 'Lighten', '-composite',
        '-colorspace', 'Gray',
        str(g_png)
    ])
    base_rough = spec['rough']
    run([
        'magick', '-size', f'{w}x{h}', f'xc:rgb({base_rough},{base_rough},{base_rough})',
        '(', str(grain_png), '-evaluate', 'Multiply', '0.35', ')',
        '-compose', 'Overlay', '-composite',
        '(', str(g_png), '-evaluate', 'Multiply', '0.55', ')',
        '-compose', 'MinusSrc', '-composite',
        '-colorspace', 'Gray',
        str(b_png)
    ])
    run([
        'magick', str(r_png), str(g_png), str(b_png),
        '-combine', '-colorspace', 'sRGB',
        str(m_out)
    ])
    return col_out, m_out


def main():
    assert OAK_TEX.exists() and STONE_TEX.exists(), 'Missing SourceArt grain textures'
    tmp = Path(tempfile.mkdtemp(prefix='boston_signs_'))
    try:
        fonts = prepare_fonts(tmp)
        specs = build_sign_specs()
        col_cmd = ['magick', '-size', f'{ATLAS_W}x{ATLAS_H}', 'xc:none']
        mat_cmd = ['magick', '-size', f'{ATLAS_W}x{ATLAS_H}', 'xc:rgb(128,0,185)']

        for spec in specs:
            col_png, mat_png = render_cell(spec, fonts, tmp)
            x, y, _, _ = CELLS[spec['key']]
            col_cmd += [str(col_png), '-geometry', f'+{x}+{y}', '-compose', 'Over', '-composite']
            mat_cmd += [str(mat_png), '-geometry', f'+{x}+{y}', '-compose', 'Over', '-composite']

        out_col = SRC / 'T_BostonSigns.png'
        out_mat = SRC / 'T_BostonSigns_M.png'
        run(col_cmd + ['PNG32:' + str(out_col)])
        run(mat_cmd + ['PNG24:' + str(out_mat)])
        print(f'Wrote {out_col} and {out_mat} ({len(specs)} signs)')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
