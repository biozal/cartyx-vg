"""Generate crisp Retina-sharp 4096x2048 1840s Boston Chunk #2 Street, Park, Landmark & Shop Sign Atlas
(T_B1840_Chunk2Signs.png) for Boston Common, Public Garden & Tremont Shop Row.
"""
from pathlib import Path
import html
import random
import subprocess
import tempfile

SIGNS = [
    # --- 13 Clean Intersection Street & Park Plaques ---
    ('WASHINGTON ST.',         'street',   'CITY OF BOSTON'),
    ('TREMONT ST.',            'street',   'CITY OF BOSTON'),
    ('PARK ST.',               'street',   'CITY OF BOSTON'),
    ('BROMFIELD ST.',          'street',   'CITY OF BOSTON'),
    ('WINTER ST.',             'street',   'CITY OF BOSTON'),
    ('TEMPLE PLACE',           'street',   'CITY OF BOSTON'),
    ('WEST ST.',               'street',   'CITY OF BOSTON'),
    ('BOYLSTON ST.',           'street',   'CITY OF BOSTON'),
    ('BEACON ST.',             'street',   'CITY OF BOSTON'),
    ('CHARLES ST.',            'street',   'CITY OF BOSTON'),
    ('BOSTON COMMON',          'wharf',    'EST. 1634 · PUBLIC PARK'),
    ('FROG POND',              'wharf',    'BOSTON COMMON'),
    ('PUBLIC GARDEN',          'wharf',    'EST. 1837 · BOTANICAL'),

    # --- 10 Historic Landmark & Border Brass Plaques ---
    ('OLD SOUTH MEETING HOUSE','landmark', 'EST. 1729 · WASH. & MILK'),
    ('BROMFIELD HOUSE',        'landmark', 'EST. 1825 · BROMFIELD ST.'),
    ("MARLBORO' HOTEL",        'landmark', 'WASHINGTON ST.'),
    ('LION THEATRE',           'landmark', 'EST. 1836 · WASHINGTON ST.'),
    ('BOYLSTON MARKET',        'landmark', 'EST. 1810 · WASH. & BOYLSTON'),
    ('PARK STREET CHURCH',     'landmark', 'EST. 1809 · PARK & TREMONT'),
    ("ST. PAUL'S CHURCH",      'landmark', 'EST. 1820 · TREMONT ST.'),
    ('MASONIC TEMPLE',         'landmark', 'EST. 1832 · TREMONT & TEMPLE'),
    ('GRANARY BURYING GROUND', 'landmark', 'EST. 1660 · TREMONT ST.'),
    ('TO KING\'S CHAPEL & DOCKS','wharf',  'NORTH VIA TREMONT (CHUNK #1)'),

    # --- 12 Unique 1840s Tremont Row & Washington St. Shop Nameplates ---
    ('WASHINGTON TEA & SPICE', 'shop',     'C2-R1-1 · WASHINGTON ST.'),
    ('WASHINGTON HABERDASHER', 'shop',     'C2-R1-2 · WASHINGTON ST.'),
    ('WASHINGTON BOOKBINDER',  'shop',     'C2-R1-3 · WASHINGTON ST.'),
    ('WASHINGTON MILLINER',    'shop',     'C2-R1-4 · WASHINGTON ST.'),
    ('TREMONT BOOKSHOP',       'shop',     'C2-R2-1 · TREMONT ROW'),
    ('WINTER ST. APOTHECARY',  'shop',     'C2-R2-2 · TREMONT & WINTER'),
    ('TEMPLE PLACE TAILOR',    'shop',     'C2-R2-3 · TREMONT ST.'),
    ('WEST ST. CONFECTIONERY', 'shop',     'C2-R2-4 · TREMONT & WEST'),
    ('BOYLSTON ST. TAVERN',    'shop',     'C2-R2-5 · TREMONT & BOYLSTON'),
    ('PARK ST. MUSIC SHOP',    'shop',     'C2-R2-6 · TREMONT ROW'),
    ('COMMON GATE COFFEE',     'shop',     'C2-R2-7 · TREMONT MALL'),
    ('CHARLES ST. FLORIST',    'shop',     'C2-R3-1 · PUBLIC GARDEN'),
]

COLS = 8
ROWS = 5  # 40 cells (35 used)
ATLAS_W = 4096
ATLAS_H = 2048
CELL_W = ATLAS_W // COLS   # 512 px
CELL_H = ATLAS_H // ROWS   # 409 px

CELLS = {}
for idx, (label, _kind, _sub) in enumerate(SIGNS):
    c = idx % COLS
    r = idx // COLS
    CELLS[label] = (c * CELL_W, r * CELL_H, CELL_W, CELL_H)


def generate_atlas(out_png: Path) -> Path:
    rng = random.Random(1842)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{ATLAS_W}" height="{ATLAS_H}" viewBox="0 0 {ATLAS_W} {ATLAS_H}">',
    ]

    for label, kind, sub in SIGNS:
        cx, cy, cw, ch = CELLS[label]
        px, py = 12, 32
        x, y, w, h = cx + px, cy + py, cw - 2 * px, ch - 2 * py
        if kind == 'wharf':
            bg, rim, fg = '#162822', '#c8b072', '#f2ecd6'
        elif kind == 'landmark':
            bg, rim, fg = '#2a1a12', '#e2bf73', '#fbf0d4'
        elif kind == 'shop':
            bg, rim, fg = '#1b2620', '#cfb276', '#f4ead2'
        else:
            bg, rim, fg = '#1b1d22', '#b8b09c', '#f4eee0'

        n = len(label)
        fs = 44 if n <= 12 else (36 if n <= 16 else (29 if n <= 21 else 24))
        esc = html.escape(label)

        parts.append('<g>')
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="18" ry="18" fill="{bg}" stroke="{rim}" stroke-width="7"/>')
        parts.append(f'<rect x="{x+13}" y="{y+13}" width="{w-26}" height="{h-26}" rx="10" ry="10" fill="none" stroke="{rim}" stroke-width="2.5" opacity="0.85"/>')
        for _ in range(22):
            gx = rng.randint(x + 16, x + w - 16)
            gy = rng.randint(y + 16, y + h - 16)
            gr = rng.randint(4, 15)
            op = round(rng.uniform(0.05, 0.18), 2)
            parts.append(f'<circle cx="{gx}" cy="{gy}" r="{gr}" fill="#080604" opacity="{op}"/>')
        for rx in (x + 24, x + w - 24):
            for ry in (y + 24, y + h - 24):
                parts.append(f'<circle cx="{rx}" cy="{ry}" r="5.5" fill="{rim}" stroke="#101012" stroke-width="2"/>')
        ty = y + h * 0.54
        parts.append(f'<text x="{x + w/2 + 2}" y="{ty + 3}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.0" fill="#050505" opacity="0.88">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{ty}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.0" fill="{fg}">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{y + h - 28}" text-anchor="middle" font-family="Georgia, serif" font-size="16" letter-spacing="2.4" fill="{rim}" opacity="0.92">{html.escape(sub)}</text>')
        parts.append('</g>')

    parts.append('</svg>')
    svg_text = '\n'.join(parts)

    out_png.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile('w', suffix='.svg', delete=False, encoding='utf-8') as tf:
        tf.write(svg_text)
        svg_path = Path(tf.name)
    try:
        subprocess.run(['rsvg-convert', '-w', str(ATLAS_W), '-h', str(ATLAS_H), str(svg_path), '-o', str(out_png)], check=True)
    finally:
        svg_path.unlink(missing_ok=True)
    return out_png
