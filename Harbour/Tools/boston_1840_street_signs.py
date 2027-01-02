"""Generate crisp Retina-sharp 4096x2048 1840s Boston Street, Wharf, Landmark & Building Sign Atlas (T_B1840_StreetSigns.png).

Uses vector SVG rendered via rsvg-convert so every street corner post, mounted landmark brass plaque,
and unique 1840s Boston shop nameplate is razor-sharp on 4K/Retina displays.
"""
from pathlib import Path
import html
import random
import subprocess
import tempfile

SIGNS = [
    # --- 5 Wharves / Docks (weathered maritime slate-navy enamel w/ aged gilt trim) ---
    ('LONG WHARF',             'wharf',    'BOSTON HARBOUR'),
    ('T WHARF',                'wharf',    'BOSTON HARBOUR'),
    ('CITY WHARF',             'wharf',    'BOSTON HARBOUR'),
    ('CENTRAL WHARF',          'wharf',    'BOSTON HARBOUR'),
    ('INDIA WHARF',            'wharf',    'BOSTON HARBOUR'),

    # --- 13 Clean Intersection Street Plaques (sooty cast-iron municipal plaques) ---
    ('COMMERCIAL ST.',         'street',   'CITY OF BOSTON'),
    ('INDIA ST.',              'street',   'CITY OF BOSTON'),
    ('STATE ST.',              'street',   'CITY OF BOSTON'),
    ('BROAD ST.',              'street',   'CITY OF BOSTON'),
    ('MERCHANTS ROW',          'street',   'CITY OF BOSTON'),
    ('SOUTH MARKET ST.',       'street',   'CITY OF BOSTON'),
    ('NORTH MARKET ST.',       'street',   'CITY OF BOSTON'),
    ('EXCHANGE ST.',           'street',   'CITY OF BOSTON'),
    ('KILBY ST.',              'street',   'CITY OF BOSTON'),
    ('WASHINGTON ST.',         'street',   'CITY OF BOSTON'),
    ('COURT SQUARE',           'street',   'CITY OF BOSTON'),
    ('SCHOOL ST.',             'street',   'CITY OF BOSTON'),
    ('TREMONT ST.',            'street',   'CITY OF BOSTON'),

    # --- 8 Historic Landmark Brass Plaques (mounted cleanly on/beside each landmark!) ---
    ('CUSTOM HOUSE',           'landmark', 'EST. 1840 · INDIA ST.'),
    ('QUINCY MARKET',          'landmark', 'EST. 1826 · MARKET PLAZA'),
    ('FANEUIL HALL',           'landmark', 'EST. 1742 · DOCK SQUARE'),
    ('OLD STATE HOUSE',        'landmark', 'EST. 1713 · STATE & WASH.'),
    ('COURT HOUSE',            'landmark', 'EST. 1836 · COURT SQUARE'),
    ("KING'S CHAPEL",          'landmark', 'EST. 1754 · SCHOOL & TREMONT'),
    ('TREMONT THEATRE',        'landmark', 'EST. 1827 · TREMONT ST.'),
    ('TREMONT HOUSE',          'landmark', 'EST. 1829 · TREMONT ST.'),

    # --- 25 Unique 1840s Boston Shop Nameplates (mounted directly above every shop facade!) ---
    ('INDIA WHARF CHANDLERY',  'shop',     'R1-1 · INDIA ST.'),
    ('INDIA ROW DRY GOODS',    'shop',     'R1-2 · INDIA ST.'),
    ('LONG WHARF TAVERN',      'shop',     'R1-3 · COMMERCIAL ST.'),
    ('COMMERCIAL DRY GOODS',   'shop',     'R1-4 · NORTH MARKET'),

    ('BROAD ST. LIVERY',       'shop',     'R2-1 · BROAD ST.'),
    ('BROAD ST. COACH',        'shop',     'R2-2 · BROAD ST.'),
    ('WATER ST. PRESS',        'shop',     'R2-3 · BROAD ST.'),
    ('HARBOR SAILMAKER',       'shop',     'R2-4 · BROAD ST.'),
    ('MERCHANTS APOTHECARY',   'shop',     'R2-5 · BROAD ST.'),
    ('MERCHANTS DRY GOODS',    'shop',     'R2-6 · MERCHANTS ROW'),
    ('NORTH MARKET SILVER',    'shop',     'R2-7 · NORTH MARKET'),

    ('KILBY ST. BINDERY',      'shop',     'R3-1 · KILBY ST.'),
    ('KILBY PRESS',            'shop',     'R3-2 · KILBY ST.'),
    ('EXCHANGE COACH',         'shop',     'R3-3 · KILBY ST.'),
    ('STATE ST. BAKER',        'shop',     'R3-4 · KILBY & STATE'),
    ('EXCHANGE TAVERN',        'shop',     'R3-5 · EXCHANGE ST.'),
    ('NORTH MARKET GOODS',     'shop',     'R3-6 · NORTH MARKET'),

    ('WASHINGTON COACH',       'shop',     'R4-1 · WASHINGTON ST.'),
    ('OLD CORNER BOOKSTORE',   'shop',     'R4-2 · WASH. & SCHOOL'),
    ('DOCK SQ. TAVERN',        'shop',     'R4-3 · DOCK SQUARE'),
    ('DOCK SQ. BAKER',         'shop',     'R4-4 · WASHINGTON ST.'),
    ('WASHINGTON SILVER',      'shop',     'R4-5 · WASHINGTON ST.'),

    ('COURT ST. PRESS',        'shop',     'R5-1 · COURT ST.'),
    ('TREMONT DRY GOODS',      'shop',     'R5-2 · TREMONT ST.'),
    ('TREMONT SILVERSMITH',    'shop',     'R5-3 · TREMONT ST.'),
]

COLS = 8
ROWS = 7  # 56 cells (51 used, plenty of room!)
ATLAS_W = 4096
ATLAS_H = 2048
CELL_W = ATLAS_W // COLS   # 512 px
CELL_H = ATLAS_H // ROWS   # 292 px

CELLS = {}
for idx, (label, _kind, _sub) in enumerate(SIGNS):
    c = idx % COLS
    r = idx // COLS
    CELLS[label] = (c * CELL_W, r * CELL_H, CELL_W, CELL_H)


def generate_atlas(out_png: Path) -> Path:
    rng = random.Random(1840)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{ATLAS_W}" height="{ATLAS_H}" viewBox="0 0 {ATLAS_W} {ATLAS_H}">',
    ]

    for label, kind, sub in SIGNS:
        cx, cy, cw, ch = CELLS[label]
        px, py = 12, 22
        x, y, w, h = cx + px, cy + py, cw - 2 * px, ch - 2 * py
        if kind == 'wharf':
            bg, rim, fg = '#172432', '#c8a86a', '#f2e8cf'
        elif kind == 'landmark':
            bg, rim, fg = '#2a1a12', '#e2bf73', '#fbf0d4'
        elif kind == 'shop':
            bg, rim, fg = '#1b2620', '#cfb276', '#f4ead2'
        else:
            bg, rim, fg = '#1b1d22', '#b8b09c', '#f4eee0'

        n = len(label)
        fs = 46 if n <= 11 else (38 if n <= 15 else (32 if n <= 19 else 27))
        esc = html.escape(label)

        parts.append('<g>')
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="16" ry="16" fill="{bg}" stroke="{rim}" stroke-width="7"/>')
        parts.append(f'<rect x="{x+12}" y="{y+12}" width="{w-24}" height="{h-24}" rx="9" ry="9" fill="none" stroke="{rim}" stroke-width="2.5" opacity="0.85"/>')
        for _ in range(22):
            gx = rng.randint(x + 16, x + w - 16)
            gy = rng.randint(y + 16, y + h - 16)
            gr = rng.randint(4, 15)
            op = round(rng.uniform(0.05, 0.18), 2)
            parts.append(f'<circle cx="{gx}" cy="{gy}" r="{gr}" fill="#080604" opacity="{op}"/>')
        for rx in (x + 24, x + w - 24):
            for ry in (y + 24, y + h - 24):
                parts.append(f'<circle cx="{rx}" cy="{ry}" r="5.5" fill="{rim}" stroke="#101012" stroke-width="2"/>')
        ty = y + h * 0.55
        parts.append(f'<text x="{x + w/2 + 2}" y="{ty + 3}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.2" fill="#050505" opacity="0.88">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{ty}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.2" fill="{fg}">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{y + h - 24}" text-anchor="middle" font-family="Georgia, serif" font-size="16" letter-spacing="2.8" fill="{rim}" opacity="0.92">{html.escape(sub)}</text>')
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
