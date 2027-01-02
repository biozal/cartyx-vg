"""Build the ship crew casting page with the selected boatswain and deckhand."""
from pathlib import Path
from tempfile import TemporaryDirectory

from audition import ROOT, np, sf
from casting_page import pack

crew = Path(__file__).with_name("crew")
folder = ROOT / "crew" / "round-four"
folder.mkdir(parents=True, exist_ok=True)
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cartyx · Ship crew auditions</title>
<style>
*{box-sizing:border-box}body{max-width:1040px;margin:auto;padding:30px 5vw;background:#10232a;color:#faf0dc;font:16px/1.45 system-ui}
h1,h2{font:normal 44px Georgia;margin:14px 0}h2{font-size:24px;margin:0}
header,small{color:#edbf83;font:600 12px system-ui;letter-spacing:.12em;text-transform:uppercase}
p{margin:4px 0 16px;color:#b6ccce}
section,.bar{display:grid;align-items:center;grid-template-columns:1fr 1.5fr 1.5fr;gap:20px;border-top:1px solid #45606a;padding:20px 0}
.bar{background:#203c43;border-radius:12px;border:0;padding:16px 18px;grid-template-columns:auto 1fr;margin-bottom:16px}
button{border:0;border-radius:9px;padding:12px 19px;font:600 16px system-ui;background:#f5ca8b;color:#132529;cursor:pointer}
label{display:block;font-size:15px;cursor:pointer}
input{accent-color:#8cddc6;margin-right:8px}
audio{width:100%;height:39px;margin-top:12px;display:block}
.playing{color:#8cddc6}.fixed{grid-column:span 2}
.options{grid-template-columns:repeat(2,minmax(0,1fr))}.bar{margin-bottom:24px}.options>div:has(:checked){color:#9bdbcd}
@media(max-width:780px){section,.bar,.options{grid-template-columns:minmax(0,1fr);gap:16px}.fixed{grid-column:auto}h1{font-size:34px}}
</style>
<header>Cartyx &nbsp; / &nbsp; Ship crew &nbsp; / &nbsp; Round 4</header>
<h1>Maine to Boston</h1>
<p>Compare the slower readings with the originals. Select a take to hear it with the boatswain and deckhand.</p>
<div class="bar"><button id="play">▶ Play crew</button><output aria-live="polite"></output></div>"""


def player(code, path):
    return f'<audio id="a{code}" controls aria-label="Voice {code}" src="{pack(path)["src"]}"></audio>'


for code, note in [("01E", "Low growl"), ("01C", "Dry rasp")]:
    page += f'<h2>Lookout {code} · {note}</h2><section class="options">'
    for suffix, label in [("-slow", "Slower"), ("", "Original")]:
        key = code + suffix
        path = crew / "alternates" / f"{key}.wav"
        checked = "checked" if key == "01E-slow" else ""
        page += f'<div><label><input type="radio" name="v01" value="{key}" {checked}>{label} · {sf.info(path).duration:.1f} s</label>'
        page += player(key, path) + "</div>"
    page += "</section>"
with TemporaryDirectory(dir=folder) as tmp:
    wav = Path(tmp) / "boatswain.wav"
    a, b = [sf.read(crew / f"Boatswain{suffix}.wav") for suffix in ("", "-2")]
    assert a[1] == b[1] == 48000
    sf.write(wav, np.concatenate([a[0], np.zeros(14400), b[0]]), 48000)
    page += '<section><h2>Boatswain</h2><div class="fixed"><small>02 · Selected</small>'
    page += player("02", wav) + "</div></section>"
page += '<section><h2>Deckhand</h2><div class="fixed"><small>03A · Selected</small>'
page += player("03A", crew / "alternates" / "03A.wav") + "</div></section>"
page += """<script>
const button=document.querySelector('#play'), statusLine=document.querySelector('output'),
tracks=[...document.querySelectorAll('audio')];
let queue=[],running=false;
const selection=()=>[document.querySelector('[name=v01]:checked').value,'02','03A'];
function stop(){
 running=false;queue=[];button.textContent='▶ Play crew';
 for(const t of tracks)t.pause();
 statusLine.textContent=selection().join('   →   ');
}
function next(){
 if(!queue.length)return stop();
 const t=queue.shift();
 t.currentTime=0;t.play().catch(()=>{stop();statusLine.textContent='Press play on the individual recording.'});
}
button.onclick=()=>{
 if(running)return stop();
 stop();running=true;button.textContent='■ Stop crew';
 queue=selection().map(id=>document.getElementById('a'+id));next()
};
for(const input of document.querySelectorAll('input'))input.onchange=stop;
for(const t of tracks){
 t.onplay=()=>{
  for(const other of tracks)if(other!==t&&!other.paused){running=false;queue=[];button.textContent='▶ Play crew';other.pause()}
  t.parentElement.classList.add('playing');statusLine.textContent='Playing '+t.id.slice(1);
 };
 t.onpause=()=>{t.parentElement.classList.remove('playing');if(!t.ended&&running&&tracks.every(a=>a.paused))stop()};
 t.onended=()=>running?next():stop()
}
stop()
</script></html>"""
(folder / "index.html").write_text(page)
