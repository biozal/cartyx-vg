"""Rebuild the Maine to Boston crew audition using saved synthetic references."""
import json
from pathlib import Path
from html import escape
from audition import ROOT, MODELS, load_model, record, np, sf
from casting_page import pack

source = Path(__file__).with_name("crew")
out = ROOT / "crew" / "review"
out.mkdir(parents=True, exist_ok=True)
cast = {
    "Lookout": "Clear, bright calls over the wind",
    "Boatswain": "A rough bass giving orders · revised “water”",
    "Deckhand": "A young voice teasing a passenger",
}
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cartyx · Ship crew</title>
<style>
body{max-width:980px;margin:auto;background:linear-gradient(150deg,#203d43,#0f2027 55%);min-height:100vh;color:#faf0d9;padding:32px 5vw;font:16px/1.45 system-ui}
header,article,section{display:grid;align-items:center;gap:20px}
header{grid-template-columns:1fr auto;border-bottom:1px solid #486064;padding-bottom:18px}
small,header{font:600 12px system-ui;letter-spacing:.13em;color:#eac184;text-transform:uppercase}
h1,h2{font:normal 48px/1.1 Georgia;margin:25px 0 9px}
h2{font-size:27px;margin-top:8px}p{color:#c0d3d1;margin:5px 0 16px}
article{background:#25464d;padding:16px 20px;border-radius:14px;grid-template-columns:1fr 2fr;margin:24px 0}
section{grid-template-columns:1fr 1.35fr 1.35fr;border-top:1px solid #456066;padding:22px 0;align-items:start}
audio{width:100%;height:42px}label{display:flex;flex-direction:column;gap:14px;justify-content:space-between;height:100%}
span{color:#9bdbcd}section p{font-size:14px}label:has(audio:playing){color:#9bdbcd}
@media(max-width:800px){section,article{grid-template-columns:1fr;gap:14px}h1{font-size:37px}section p{margin-bottom:0}label{gap:6px}}
</style>
<header>Cartyx &nbsp; / &nbsp; Voice auditions<span>Ship crew</span></header>
<h1>Maine to Boston</h1>
<p>Three Boston voices on the approach to Long Wharf. Hear the calls in sequence or play a line on its own.</p>"""


def player(path, title):
    return f'<audio controls preload="metadata" aria-label="{title}" src="{pack(path)["src"]}"></audio>'


model = load_model(str(ROOT / MODELS["vox"]))
reel = []
rows = ""
for number, (role, note) in enumerate(cast.items(), 1):
    profile = json.loads((source / f"{role}.json").read_text())
    rows += f"<section><div><small>Voice 0{number}</small><h2>{role}</h2><p>{note}</p></div>"
    for index, settings in enumerate(profile["takes"], 1):
        title = f"{role} {index}"
        path = out / f"{role}-{index}.wav"
        if "fixed_take" in settings:
            path = source / settings["fixed_take"]
        elif settings == profile["reference"]:
            path = source / f"{role}.wav"
        else:
            settings["ref_audio"] = str(source / settings["ref_audio"])
            record(model, path, **settings)
        # Keep pronunciation cues out of the displayed script.
        text = settings["text"].replace("Hahbah", "Harbor").replace("hahbah", "harbor")
        text = text.replace("stahboard", "starboard")
        rows += f'<label>“{escape(text)}”{player(path, title)}</label>'
        audio, rate = sf.read(path)
        assert rate == 48000
        gain = min(.94 / np.max(abs(audio)), .085 / np.sqrt(np.mean(audio**2)))
        reel.extend([audio * gain, np.zeros(14400 if index == 1 else 24000)])
    rows += "</section>"
full = out / "arrival.wav"
sf.write(full, np.concatenate(reel), 48000)
page += f'<article><small>All six lines · {round(len(np.concatenate(reel))/48000)} seconds</small>{player(full, "Play the full arrival")}</article>'
page += rows + """<script>
document.addEventListener('play', event=>{
  for(const track of document.querySelectorAll('audio')) if(track!==event.target)track.pause()
},true)
</script></html>"""
(out / "index.html").write_text(page)
