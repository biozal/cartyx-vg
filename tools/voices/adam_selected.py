"""Render Adam Paquette's selected Voice B with VoxCPM2 for offline review."""
from html import escape
from pathlib import Path
import numpy as np
import soundfile as sf

from adam import lines, voices, out
from audition import MODELS, ROOT, load_model, record

ref = Path(__file__).with_name("adam_b") / (voices["B"][0] + ".wav")
folder = out / "selected"
folder.mkdir(exist_ok=True)
takes = [
    ("Notice", 411, ""),
    ("Warrant", 412, ", quietly serious"),
    ("Surprise", 812, ", startled and guarded"),
    ("Watch", 414, ", hushed urgency"),
    ("Crossing", 411, ""),
    ("Children", 416, ", quietly reassuring"),
    ("Warning", 816, ", serious, quietly warning"),
    ("Paper", 418, ", gentle"),
    ("Reassurance", 818, ", gentle and reassuring"),
]
model = load_model(str(ROOT / MODELS["vox"]))
for text, (name, seed, direction) in zip(lines, takes, strict=True):
    record(model, folder / f"{name}.wav", text, seed, ref_audio=str(ref),
           instruct="speaking English with a strong French accent" + direction)

page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Adam Paquette · Long Wharf</title>
<style>body{margin:auto;padding:5vw;max-width:720px;background:#11272c;color:#f7eed9;font:17px/1.5 system-ui}
h1{font:42px Georgia}small{color:#f3bd7c}audio{width:100%;margin:10px 0 24px}
section{padding-top:18px;border-top:1px solid #486065}</style>
<small>LONG WHARF &nbsp; / &nbsp; VOICE B &nbsp; / &nbsp; VoxCPM2</small>
<h1>Adam Paquette</h1><p>All nine lines in script order, including the boat route.
Other speakers are omitted.</p><audio controls src="Adam-Long-Wharf.wav"></audio>"""
reel = []
for i, (text, (name, _, _)) in enumerate(zip(lines, takes, strict=True), 1):
    audio, rate = sf.read(folder / f"{name}.wav")
    assert rate == 48000
    reel.extend([audio, np.zeros(rate * 3 // 4)])
    title = "Crossing · boat route only" if name == "Crossing" else name
    page += f'<section><small>{i:02} · {title}</small><p>{escape(text)}</p><audio controls src="{name}.wav"></audio></section>'
sf.write(folder / "Adam-Long-Wharf.wav", np.concatenate(reel), 48000)
page += """<script>document.addEventListener('play',event=>{
for(const audio of document.querySelectorAll('audio')) if(audio!==event.target)audio.pause()
},true)</script></html>"""
(folder / "index.html").write_text(page)
