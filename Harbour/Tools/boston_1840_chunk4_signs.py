"""Generate a 4K (4096x2048) Retina brass/enamel plaque atlas for 1840s Boston — Chunk #4 (West End, Bulfinch Triangle & Canal Depots)."""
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

# Only real 1840s West End / Bulfinch Triangle landmarks + select Hanover/Causeway trade fronts
# (Private West End Federal residences have NO commercial signs, and street names live on the Mariner's Compass!)
SIGNS = [
    # Row 0-1: Real 1840s Map Landmarks (mahogany & brass)
    ('AMERICAN HOUSE',            'EST. 1835 · HANOVER ST.',    True),
    ('NATIONAL THEATRE',          'EST. 1836 · PORTLAND ST.',   True),
    ('LEVERETT STREET JAIL',      'EST. 1822 · WEST END',       True),
    ('GREEN STREET CHURCH',       'EST. 1826 · WEST END',       True),
    ('MASS. GENERAL HOSPITAL',    'EST. 1821 · BULFINCH',       True),
    ('BOSTON & LOWELL DEPOT',     'EST. 1835 · CAUSEWAY ST.',   True),
    ('CANAL BRIDGE',              'EST. 1809 · CHARLES RIVER',  True),
    ('WARREN & LOWELL BRIDGE',    'EST. 1828 · CHARLES RIVER',  True),
    # Row 2: Authentic Hanover St., Bulfinch Triangle & Causeway Commercial Fronts (hunter green & brass)
    ('HANOVER ST. APOTHECARY',    'DRUGS & REMEDIES',           True),
    ('HANOVER ST. DRY GOODS',     'CLOTHS & IMPORTED WARE',     True),
    ('BOWDOIN SQ. TAVERN',        'ALES & ROASTS',              True),
    ('MERRIMAC HARNESS SHOP',     'SADDLERY & COACHES',         True),
    ('CAUSEWAY DEPOT INN',        'LODGING FOR TRAVELERS',      True),
]

CELLS = {}
for idx, (title, sub, _is_land) in enumerate(SIGNS):
    c = idx % COLS
    r = idx // COLS
    CELLS[title] = (c * CELL_W, r * CELL_H, CELL_W, CELL_H)


def generate_atlas(out_png: Path) -> Path:
    out_png.parent.mkdir(parents=True, exist_ok=True)
    rng = random.Random(184404)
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
            bg, rim, fg = '#241811', '#e4c278', '#fbf2d8'  # Hero landmarks: mahogany & brass
        else:
            bg, rim, fg = '#18241e', '#d2b476', '#f4ebd4'  # Period Hanover/Causeway shops: hunter green & brass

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
