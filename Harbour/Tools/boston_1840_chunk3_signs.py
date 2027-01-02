"""Generate a 4K (4096x2048) Retina brass/enamel plaque atlas for 1840s Boston — Chunk #3 (Beacon Hill & State House)."""
import html
import random
import subprocess
import tempfile
from pathlib import Path

ATLAS_W = 4096
ATLAS_H = 2048
COLS = 4
ROWS = 8
CELL_W = ATLAS_W // COLS
CELL_H = ATLAS_H // ROWS

# Only crisp building & hero landmark nameplates (ZERO street signs — all street names live on the Mariner's Compass!)
SIGNS = [
    # Row 0-1: Hero Landmarks (mahogany & brass)
    ('MASSACHUSETTS STATE HOUSE', 'EST. 1798 · BEACON HILL',    True),
    ('PEMBERTON PAVILION',        'EST. 1835 · GREEK REVIVAL',  True),
    ('BOWDOIN STREET CHURCH',     'EST. 1831 · GOTHIC GRANITE', True),
    ('HANCOCK HOUSE',             'EST. 1737 · BEACON HILL',    True),
    ('WEST CHURCH',               'EST. 1806 · ASHER BENJAMIN', True),
    ('CHARLES ST. MEETING HOUSE', 'EST. 1807 · ASHER BENJAMIN', True),
    ('SEARS MANSION',             'FEDERAL TOWNHOUSE',          True),
    ('OTIS TOWNHOUSE',            'FEDERAL TOWNHOUSE',          True),
    # Row 2-3: Beacon Hill Shops & Trades (deep hunter green & brass)
    ('BEACON HILL APOTHECARY',    'DRUGS & REMEDIES',           True),
    ('MT. VERNON BOOKSELLER',     'BOOKS & PRINTS',             True),
    ('PEMBERTON LAW CHAMBERS',    'ATTORNEYS AT LAW',           True),
    ('SOMERSET TAILOR & DRAPER',  'FINE WOOLENS',               True),
    ('BOWDOIN PROVISIONER',       'TEA · FLOUR · SPICE',        True),
    ('JOY STREET BAKERY',         'FRESH BREAD DAILY',          True),
    ('CHARLES ST. ANTIQUARY',     'SILVER & CLOCKS',            True),
    ('CAMBRIDGE ST. TAVERN',      'ALES & ROASTS',              True),
    # Row 4-5: Distinguished Beacon Hill Federal Residences, Craftsmen & Galleries (Federal navy & brass)
    ('BEACON ST. MANSION',        'FEDERAL RESIDENCE',          True),
    ('MT. VERNON MANOR',          'FEDERAL RESIDENCE',          True),
    ('WEST CEDAR DRAPER',         'LINENS & CLOTHS',            True),
    ('PINCKNEY BOOKBINDER',       'LEATHER & FOLIOS',           True),
    ('CHESTNUT ST. PARLOR',       'FEDERAL RESIDENCE',          True),
    ('BEACON HILL GALLERY',       'PORTRAITS & MAPS',           True),
    ('CHARLES ST. MILLINER',      'BONNETS & SILKS',            True),
    ('SPRUCE ST. CABINETMAKER',   'FINE MAHOGANY',              True),
    ('CHARLES ST. BOOKSHOP',      'MAPS & ALMANACS',            True),
]

CELLS = {}
for idx, (title, sub, _is_land) in enumerate(SIGNS):
    c = idx % COLS
    r = idx // COLS
    CELLS[title] = (c * CELL_W, r * CELL_H, CELL_W, CELL_H)


def generate_atlas(out_png: Path) -> Path:
    out_png.parent.mkdir(parents=True, exist_ok=True)
    rng = random.Random(184303)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{ATLAS_W}" height="{ATLAS_H}" viewBox="0 0 {ATLAS_W} {ATLAS_H}">',
        f'<rect width="{ATLAS_W}" height="{ATLAS_H}" fill="#101216"/>',
    ]
    for idx, (title, sub, is_land) in enumerate(SIGNS):
        c = idx % COLS
        r = idx // COLS
        x = c * CELL_W + 18
        y = r * CELL_H + 16
        w = CELL_W - 36
        h = CELL_H - 32
        if idx < 8:
            bg, rim, fg = '#241811', '#e4c278', '#fbf2d8'  # Hero landmarks & historic squares: mahogany & brass
        elif idx < 16:
            bg, rim, fg = '#18241e', '#d2b476', '#f4ebd4'  # Shops & trades: deep hunter green & gold
        else:
            bg, rim, fg = '#181e28', '#d4b87c', '#f5eedc'  # Distinguished Beacon Hill rows: Federal navy & gold

        n = len(title)
        fs = 62 if n <= 14 else (54 if n <= 18 else (46 if n <= 22 else 40))
        esc = html.escape(title)
        parts.append('<g>')
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="18" ry="18" fill="{bg}" stroke="{rim}" stroke-width="8"/>')
        parts.append(f'<rect x="{x+14}" y="{y+14}" width="{w-28}" height="{h-28}" rx="10" ry="10" fill="none" stroke="{rim}" stroke-width="3" opacity="0.88"/>')
        for _ in range(18):
            gx = rng.randint(x + 18, x + w - 18)
            gy = rng.randint(y + 18, y + h - 18)
            gr = rng.randint(4, 14)
            op = round(rng.uniform(0.05, 0.16), 2)
            parts.append(f'<circle cx="{gx}" cy="{gy}" r="{gr}" fill="#070503" opacity="{op}"/>')
        for rx in (x + 28, x + w - 28):
            for ry in (y + 28, y + h - 28):
                parts.append(f'<circle cx="{rx}" cy="{ry}" r="6.5" fill="{rim}" stroke="#101012" stroke-width="2"/>')
        ty = y + h * 0.54
        parts.append(f'<text x="{x + w/2 + 2}" y="{ty + 3}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.2" fill="#050505" opacity="0.88">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{ty}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.2" fill="{fg}">{esc}</text>')
        if sub:
            parts.append(f'<text x="{x + w/2}" y="{y + h - 28}" text-anchor="middle" font-family="Georgia, serif" font-size="24" letter-spacing="3.0" fill="{rim}" opacity="0.94">{html.escape(sub)}</text>')
        parts.append('</g>')

    parts.append('</svg>')
    svg_text = '\n'.join(parts)
    with tempfile.NamedTemporaryFile('w', suffix='.svg', delete=False, encoding='utf-8') as tf:
        tf.write(svg_text)
        svg_path = Path(tf.name)
    try:
        subprocess.run(['rsvg-convert', '-w', str(ATLAS_W), '-h', str(ATLAS_H), str(svg_path), '-o', str(out_png)], check=True)
    finally:
        svg_path.unlink(missing_ok=True)
    return out_png
