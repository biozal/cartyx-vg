"""Build a standalone listening page beside a set of rendered WAVs."""
import argparse
import json
from html import escape
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly
from audition import READS, ROOT, SCRIPT, WHARF

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--reference", default="vox-1")
parser.add_argument("--folder", default="review")
args = parser.parse_args()
out = ROOT / args.folder


def player(stem):
    meta = json.loads((out / f"{stem}.json").read_text())
    assert (out / f"{stem}.wav").is_file()
    return f"""<div><audio controls preload="metadata" src="{escape(stem)}.wav"></audio>
    <small class="detail">{meta['seconds']:.1f}s · {meta['sample_rate']//1000} kHz · rendered in {meta['render_seconds']:.1f}s</small></div>"""


page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cartyx · Voice audition</title>
<style>
body{max-width:960px;margin:0 auto;padding:5vw;background:#10252b;color:#f6efdf;font:17px/1.5 system-ui}
h1,h2{font:normal 3rem Georgia;margin:.3em 0}h2{font-size:2rem;margin-top:1.6em}
header,b{color:#eab879}header{letter-spacing:.18em;font-size:.8rem}
section{display:grid;grid-template-columns:1fr 1fr 1fr;gap:18px;align-items:center;padding:19px 0;border-top:1px solid #486065}
audio{display:block;width:100%;margin:.4em 0}small{color:#bcd1cd}
body:not(.show) .detail{display:none}
label{cursor:pointer}input{accent-color:#eab879}
@media(max-width:780px){section{grid-template-columns:1fr;gap:4px}section:first-of-type div:empty{display:none}}
</style>
<header>CARTYX &nbsp; / &nbsp; CASTING SESSION 01</header>
<h1>Harbor master</h1>
<p>Listen to the reference first. Does the same person come through in each reading?
The first six lines are studio tests. The last two are existing Wharf watch lines from the game. All casting is provisional.</p>
"""
page += f"<section><b>Reference · {escape(args.reference)}</b>{player(args.reference)}<div></div></section>"
reel_name = f"{args.reference}-comparison.wav"
page += f'<p>Play all eight pairs &nbsp; · &nbsp; A then B</p><audio controls src="{escape(reel_name)}"></audio>'
for other in sorted(out.glob("*-comparison.wav")):
    if other.name != reel_name:
        stem = escape(other.name.removesuffix("-comparison.wav"))
        page += f'<p><a style="color:#eab879" href="{stem}.html">Switch to reference {stem} →</a></p>'
page += """<h2>Six readings</h2>
<p>A and B stay in the same order throughout. Compare speaker identity, delivery and clarity.</p>
<label><input type="checkbox" onchange="document.body.classList.toggle('show',this.checked)"> Reveal models and timings</label>
<p class="detail">A uses VoxCPM2 with a direction per reading. B uses Qwen3-TTS Base with the reference transcript and punctuation alone. Timings exclude model loading.</p>"""
for name, _, text in READS + WHARF:
    if name == WHARF[0][0]:
        page += "<h2>Long Wharf · Wharf watch</h2>"
    page += f"<section><div><b>{name}</b><br>{escape(text)}</div>"
    for letter, key, title in [("A", "vox", "VoxCPM2"), ("B", "qwen", "Qwen3 Base")]:
        page += f'<div>{letter} <span class="detail">· {title}</span>{player(f"{args.reference}-{key}-{name}")}</div>'
    page += "</section>"
page += f"<h2>Original voice candidates</h2><p>{SCRIPT}</p>"
for key, title in [("vox", "VoxCPM2"), ("design", "Qwen3 VoiceDesign")]:
    page += f"<p>{title}</p><section>"
    for i in range(1, 4):
        page += f"<div>{key}-{i}{player(f'{key}-{i}')}</div>"
    page += "</section>"
page += """<script>
document.addEventListener('play',event=>{
  for (const track of document.querySelectorAll('audio')) if(track!==event.target) track.pause()
}, true)
</script></html>"""


# Keep untouched originals alongside a level-matched, alternating listening reel.

reel = []
for name, _, _ in READS + WHARF:
    for engine, gap in [("vox", 0.45), ("qwen", 1.0)]:
        wav, rate = sf.read(out / f"{args.reference}-{engine}-{name}.wav")
        wav = resample_poly(wav, 24000, rate)
        gain = min(0.95 / np.max(np.abs(wav)), 0.08 / np.sqrt(np.mean(wav**2)))
        reel.extend([wav * gain, np.zeros(round(24000 * gap))])
sf.write(out / reel_name, np.concatenate(reel), 24000)
(out / f"{args.reference}.html").write_text(page)
(out / "index.html").write_text(page)
