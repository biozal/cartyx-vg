"""Package Joey's audition as one offline HTML file with embedded audio."""
from base64 import b64encode
from html import escape
import json
from pathlib import Path


def build(folder):
    def player(path, label):
        data = b64encode(path.read_bytes()).decode("ascii")
        return (f'<audio controls preload="metadata" aria-label="{escape(label)}" '
                f'src="data:audio/wav;base64,{data}"></audio>')

    def transcript(stem):
        return escape(json.loads((folder / f"{stem}.json").read_text())["settings"]["text"])

    html = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Joey · Cartyx voice review</title>
<style>
*{box-sizing:border-box}body{background:#10252b;color:#fcf3de;margin:0 auto;max-width:1000px;
padding:clamp(20px,5vw,58px);font:16px/1.5 system-ui}
header,small{color:#efbd80;font-size:13px;letter-spacing:.1em;font-weight:600}
h1,h2,h3{font:normal 48px Georgia;margin:12px 0}h2{font-size:31px}h3{font-size:24px}
p{margin:6px 0 16px;color:#d7e1dc}section{padding:20px 0;border-bottom:1px solid #476268}
aside{padding:16px 20px;background:#203c42;border-radius:14px}
.row{display:grid;grid-template-columns:1fr 1fr;gap:24px}
audio{display:block;width:100%;margin-top:8px;height:44px}
@media(max-width:720px){.row{grid-template-columns:1fr;gap:14px}h1{font-size:38px}}
</style>
<header>CARTYX &nbsp; / &nbsp; CASTING &nbsp; / &nbsp; AGE 5</header>
<h1>Joey’s voice</h1>
<p>Compare the selected Qwen3 voice with VoxCPM2 using the same Long Wharf recording for both emotions.</p>
<aside><small>PLAY ALL FOUR</small><p>Happy, then scared. Qwen3 plays first in each pair.</p>"""
    html += player(folder / "Joey-comparison.wav", "All four readings") + "</aside>"
    for mood, stem in [("Happy", "T4-0"), ("Scared", "T1-1")]:
        html += f'<section><h2>{mood}</h2><p>“{transcript(stem)}”</p><div class="row">'
        for label, path in [("Qwen3 · Original", folder.parent / "selected" / f"Joey-{mood}.wav"),
                            ("VoxCPM2 · New take", folder / ("T1-1-edit.wav" if mood == "Scared" else f"{stem}.wav"))]:
            html += f'<div><small>{label}</small>{player(path, mood + " " + label)}</div>'
        html += "</div>"
        if mood == "Scared":
            html += '<small>VoxCPM2 · Quieter alternative</small>'
            html += player(folder / "T3-1-edit.wav", "Quieter scared reading")
        html += "</section>"
    html += '<section><small>VOXCPM2</small><h2>Long Wharf</h2>'
    html += player(folder / "Joey-Long-Wharf.wav", "Both Long Wharf lines")
    for i in range(2):
        stem = f"Quiet-{i}"
        html += f'<h3>“{transcript(stem)}”</h3>'
        html += player(folder / f"{stem}.wav", f"Long Wharf line {i+1}")
    html += """</section><script>
document.addEventListener('play',event=>{
  for(const other of document.querySelectorAll('audio')){
    if(other!==event.target && !other.paused)other.pause()
  }
},true)
</script></html>"""
    (folder / "index.html").write_text(html)


if __name__ == "__main__":
    build(Path(__file__).resolve().parents[2] / ".audition/siblings/joey-vox")
