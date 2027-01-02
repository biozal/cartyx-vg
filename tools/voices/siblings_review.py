"""Build a paired, English-only listening page and reel for each sibling."""
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly
from siblings import out, phrases, styles

picks = {"Sandra": ["E", "B", "DQ"], "Joey": ["AQ", "D", "C"]}
preview = []
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sandra and Joey · Cartyx</title>
<style>
body{margin:auto;max-width:960px;padding:5vw;background:#11272c;color:#f7eed9;font:17px/1.5 system-ui}
header,b,small{color:#f3bd7c}h1,h2{font:44px Georgia;margin:.4em 0}h2{font-size:32px;margin-top:1.4em}
section{display:grid;grid-template-columns:1fr 2fr 2fr;gap:20px;padding:20px 0;border-top:1px solid #557173}
audio{width:100%;margin:10px 0}p{max-width:700px}
@media(max-width:800px){section{grid-template-columns:1fr;gap:4px}}
</style><header>CARTYX &nbsp; / &nbsp; VOICE AUDITION</header>
<h1>Sandra &amp; Joey</h1>
<p>Each pair starts happy, then turns scared. Listen for the same child in both takes.
The English phrases are casting exercises. Each voice uses one original French reference.</p>"""
for name, letters in picks.items():
    reel = []
    age = 8 if name == "Sandra" else 5
    page += f'<h2>{name} · age {age}</h2><small>Play all three pairs in order</small><audio controls src="{name}.wav"></audio>'
    for number, letter in enumerate(letters, 1):
        page += f"<section><b>{name} {number}</b>"
        for (emotion, _), line in zip(styles, phrases[name], strict=True):
            filename = f"{name}-{letter}-{emotion}.wav"
            audio, rate = sf.read(out / filename)
            audio = resample_poly(audio, 48000, rate)
            gain = min(.93 / max(abs(audio)), .075 / np.sqrt(np.mean(audio**2)))
            reel.extend([audio * gain, np.zeros(30000 if emotion == "Happy" else 65000)])
            if number == 1:
                preview.extend(reel[-2:])
            page += f'<div><small>{emotion}</small><audio controls src="{filename}"></audio>{line}</div>'
        page += "</section>"
    sf.write(out / f"{name}.wav", np.concatenate(reel), 48000)
page += """<script>document.addEventListener('play',event=>{
for(const audio of document.querySelectorAll('audio')) if(audio!==event.target)audio.pause()
},true)</script></html>"""
sf.write(out / "Sandra-and-Joey.wav", np.concatenate(preview), 48000)
(out / "index.html").write_text(page)
