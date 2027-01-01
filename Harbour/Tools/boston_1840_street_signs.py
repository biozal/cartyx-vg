"""Generate crisp Retina-sharp 2048x2048 1840s Boston Street & Wharf Name Sign Atlas (T_B1840_StreetSigns.png).

Uses vector SVG rendered via rsvg-convert so every street corner and dock entrance sign is
razor-sharp on 4K/Retina displays, with weathered cast-iron enamel borders, rivets, and serif type.
"""
from pathlib import Path
import html
import random
import subprocess
import tempfile

SIGNS = [
    # Wharves / Docks (weathered maritime slate-navy enamel w/ aged gilt trim)
    ('LONG WHARF',       'wharf'),
    ('T WHARF',          'wharf'),
    ('CITY WHARF',       'wharf'),
    ('CENTRAL WHARF',    'wharf'),
    ('INDIA WHARF',      'wharf'),
    # 1840s Boston Streets (sooty cast-iron municipal plaques w/ crisp ivory serif lettering)
    ('COMMERCIAL ST.',   'street'),
    ('INDIA ST.',        'street'),
    ('STATE ST.',        'street'),
    ('BROAD ST.',        'street'),
    ('MERCHANTS ROW',    'street'),
    ('SOUTH MARKET ST.', 'street'),
    ('NORTH MARKET ST.', 'street'),
    ('DOCK SQUARE',      'street'),
    ('KILBY ST.',        'street'),
    ('EXCHANGE ST.',     'street'),
    ('CONGRESS ST.',     'street'),
    ('DEVONSHIRE ST.',   'street'),
    ('WATER ST.',        'street'),
    ('MILK ST.',         'street'),
    ('WASHINGTON ST.',   'street'),
    ('COURT ST.',        'street'),
    ('SCHOOL ST.',       'street'),
    ('TREMONT ST.',      'street'),
    ("KING'S CHAPEL",    'landmark'),
    ('QUINCY MARKET',    'landmark'),
    ('FANEUIL HALL',     'landmark'),
    ('OLD STATE HOUSE',  'landmark'),
    ('CUSTOM HOUSE',     'landmark'),
]

COLS = 4
ROWS = 7  # 28 cells
ATLAS_W = 2048
ATLAS_H = 2048
CELL_W = ATLAS_W // COLS
CELL_H = ATLAS_H // ROWS

CELLS = {}
for idx, (label, _kind) in enumerate(SIGNS):
    c = idx % COLS
    r = idx // COLS
    CELLS[label] = (c * CELL_W, r * CELL_H, CELL_W, CELL_H)


def generate_atlas(out_png: Path) -> Path:
    rng = random.Random(1840)
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{ATLAS_W}" height="{ATLAS_H}" viewBox="0 0 {ATLAS_W} {ATLAS_H}">',
        '<defs>',
        '<filter id="grit"><feTurbulence type="fractalNoise" baseFrequency="0.06" numOctaves="3" result="n"/>'
        '<feColorMatrix type="matrix" values="0 0 0 0 0.08  0 0 0 0 0.06  0 0 0 0 0.04  0 0 0 0.22 0" in="n" result="g"/>'
        '<feComposite in="g" in2="SourceGraphic" operator="atop"/></filter>',
        '</defs>',
    ]

    for label, kind in SIGNS:
        cx, cy, cw, ch = CELLS[label]
        px, py = 14, 28
        x, y, w, h = cx + px, cy + py, cw - 2 * px, ch - 2 * py
        if kind == 'wharf':
            bg, rim, fg, sub = '#172432', '#c8a86a', '#f2e8cf', 'BOSTON HARBOUR'
        elif kind == 'landmark':
            bg, rim, fg, sub = '#2c1c15', '#d6b46e', '#f7edd3', 'BOSTON · EST.'
        else:
            bg, rim, fg, sub = '#1c1d20', '#b8b09c', '#f4eee0', 'CITY OF BOSTON'

        # Adjust font size cleanly for long names
        fs = 48 if len(label) <= 11 else (42 if len(label) <= 14 else 35)
        esc = html.escape(label)

        parts.append(f'<g>')
        # Outer weathered cast-iron/enamel board
        parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="18" ry="18" fill="{bg}" stroke="{rim}" stroke-width="8"/>')
        parts.append(f'<rect x="{x+14}" y="{y+14}" width="{w-28}" height="{h-28}" rx="10" ry="10" fill="none" stroke="{rim}" stroke-width="3" opacity="0.85"/>')
        # Subtle 1840s soot/weathering dabs
        for _ in range(28):
            gx = rng.randint(x + 18, x + w - 18)
            gy = rng.randint(y + 18, y + h - 18)
            gr = rng.randint(4, 18)
            op = round(rng.uniform(0.06, 0.22), 2)
            parts.append(f'<circle cx="{gx}" cy="{gy}" r="{gr}" fill="#0a0806" opacity="{op}"/>')
        # Corner iron rivets
        for rx in (x + 26, x + w - 26):
            for ry in (y + 26, y + h - 26):
                parts.append(f'<circle cx="{rx}" cy="{ry}" r="6" fill="#9a9282" stroke="#101012" stroke-width="2"/>')
        # Drop shadow + crisp serif street/dock title
        ty = y + h * 0.56
        parts.append(f'<text x="{x + w/2 + 2}" y="{ty + 3}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.5" fill="#060606" opacity="0.85">{esc}</text>')
        parts.append(f'<text x="{x + w/2}" y="{ty}" text-anchor="middle" font-family="Georgia, Baskerville, serif" font-weight="bold" font-size="{fs}" letter-spacing="1.5" fill="{fg}">{esc}</text>')
        # Subtitle band
        parts.append(f'<text x="{x + w/2}" y="{y + h - 28}" text-anchor="middle" font-family="Georgia, serif" font-size="18" letter-spacing="3.5" fill="{rim}" opacity="0.88">{html.escape(sub)}</text>')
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


if __name__ == '__main__':
    out = Path(__file__).parent.parent / 'SourceArt/Boston1840/T_B1840_StreetSigns.png'
    generate_atlas(out)
    print(f'Wrote {out} ({len(SIGNS)} street & wharf signs)')
