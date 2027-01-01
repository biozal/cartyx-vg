"""Make the Adam casting page and a short English-only listening reel."""
from html import escape
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly
from adam import out, reads, voices

html = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Adam Paquette · Cartyx</title>
<style>
body{background:#11272c;color:#f7eed9;margin:auto;max-width:1000px;padding:5vw;font:17px/1.55 system-ui}
header,b,a{color:#f3bd7c}header{font-size:.8rem;letter-spacing:.15em}
h1,h2{font:normal 3.2rem Georgia;margin:.35em 0}h2{font-size:2rem;margin-top:1.5em}
p{max-width:680px}section{display:grid;grid-template-columns:repeat(3,1fr);gap:20px}
article{border-top:1px solid #557173;padding:12px 0}audio{display:block;width:100%;margin:6px 0 16px}
small{color:#b4ccca}@media(max-width:800px){section{grid-template-columns:1fr}}
</style>
<header>CARTYX &nbsp; / &nbsp; LONG WHARF &nbsp; / &nbsp; VOICE AUDITION</header>
<h1>Adam Paquette</h1>
<p>Three French voices speaking English. Start with the same opening read by A, B and C using VoxCPM2. Then compare the two engines for each speaker below.</p>
<audio controls src="Adam-ABC.wav"></audio>
<small>Each speaker uses a saved synthetic French reference from Qwen VoiceDesign.
The opening combines two of Adam’s replies. All four readings use existing game dialogue.</small>"""
reel = []
for title, text, _, _ in reads:
    html += f"<h2>{title}</h2><p>“{escape(text)}”</p><section>"
    for label in voices:
        html += f"<article><b>Voice {label}</b>"
        for key, model in [("vox", "VoxCPM2"), ("qwen", "Qwen3 Base")]:
            filename = f"{label}-{key}-{title}.wav"
            data, rate = sf.read(out / filename)
            if key == "vox" and title == "Notice":
                audio = resample_poly(data, 24000, rate)
                gain = min(.95 / max(abs(audio)), .08 / np.sqrt(np.mean(audio**2)))
                reel.extend([audio * gain, np.zeros(16000)])
            html += f'<br><small>{model}</small><audio controls preload="metadata" src="{filename}"></audio>'
        html += "</article>"
    html += "</section>"
html += """<script>document.addEventListener('play',event=>{
for(const audio of document.querySelectorAll('audio')) if(audio!==event.target)audio.pause()
},true)</script></html>"""
sf.write(out / "Adam-ABC.wav", np.concatenate(reel), 24000)
(out / "index.html").write_text(html)
