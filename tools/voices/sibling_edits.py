"""Rebuild the selected sibling readings from fixed takes, preserving original audio."""
from pathlib import Path
import shutil

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

source = Path(__file__).with_name("siblings_1")
out = source.parents[2] / ".audition/siblings/selected"
out.mkdir(parents=True, exist_ok=True)


def splice(left, right, rate, gap):
    # Only fade 5 ms of room tone at each cut.
    left, right = left.copy(), right.copy()
    fade = np.linspace(0, 1, rate // 200)
    left[-len(fade):] *= fade[::-1]
    right[:len(fade)] *= fade
    return np.concatenate([left, np.zeros(round(rate * gap)), right])


def edit_sandra():
    audio, rate = sf.read(source / "Sandra-retake.wav")
    assert rate == 48000
    # Allow a beat after "I did it!" and "Come here" without slowing her vowels.
    for t, gap in [(2.38, .18), (1.74, .33)]:
        cut = round(rate * t)
        audio = splice(audio[:cut], audio[cut:], rate, gap)
    sf.write(out / "Sandra-Happy.wav", audio, rate)


def edit_joey():
    take, rate = sf.read(source / "Joey-retake.wav")
    original, original_rate = sf.read(source / "Joey-AQ-Happy.wav")
    assert rate == original_rate == 24000
    # Replace only the opening exclamation, joining within the original pause.
    audio = splice(take[:round(1.14 * rate)], original[round(1.12 * rate):], rate, .04)
    sf.write(out / "Joey-Happy.wav", audio, rate)


edit_sandra()
edit_joey()
reel = []
for name, stem in [("Sandra", "Sandra-E"), ("Joey", "Joey-AQ")]:
    for mood in ("Happy", "Scared"):
        path = out / f"{name}-{mood}.wav"
        if mood == "Scared":
            shutil.copyfile(source / f"{stem}-Scared.wav", path)
        data, rate = sf.read(path)
        reel.extend([resample_poly(data, 1, rate // 24000), np.zeros(20000)])
    shutil.copyfile(source / f"{stem}-Happy.wav", out / f"{name}-Original.wav")
sf.write(out / "Sandra-and-Joey.wav", np.concatenate(reel), 24000)

page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Sandra and Joey · Second readings</title>
<style>
body{margin:auto;padding:5vw;max-width:820px;background:#11272c;color:#f7eed9;font:17px/1.55 system-ui}
h1,h2{font:40px Georgia;margin:.5em 0}h2{font-size:30px}small{color:#f3bd7c}
audio{width:100%;margin:12px 0 24px}section{border-top:1px solid #557173}
div{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,320px),1fr));gap:16px}
</style><small>CARTYX &nbsp; / &nbsp; VOICE 1 &nbsp; / &nbsp; SECOND READINGS</small>
<h1>Sandra &amp; Joey</h1>
<p>Listen to Sandra, then Joey. Each revised happy reading is followed by the original scared take.</p>
<audio controls src="Sandra-and-Joey.wav"></audio>"""
for name, note in [("Sandra", "A softer start and more time between phrases."),
                   ("Joey", "A new opening. The original continues from “Did you see?”")]:
    page += f"<section><h2>{name}</h2><p>{note}</p><div>"
    for suffix, title in [("Original", "Original happy"), ("Happy", "Revised happy")]:
        page += f'<label>{title}<audio controls src="{name}-{suffix}.wav"></audio></label>'
    page += f'</div>Scared · unchanged<audio controls src="{name}-Scared.wav"></audio></section>'
page += """<script>document.addEventListener('play',event=>{
for(const audio of document.querySelectorAll('audio')) if(audio!==event.target)audio.pause()
},true)</script></html>"""
(out / "index.html").write_text(page)
