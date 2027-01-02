"""Audition the Boston minister using the pulpit recordings as voice references."""
import json
import re
from html import escape
from pathlib import Path

from audition import ROOT, MODELS, load_model, record
from casting_page import pack

refs = Path(__file__).with_name("pastor")
out = ROOT / "pastor" / "review"
out.mkdir(parents=True, exist_ok=True)
source = ROOT.parent / "Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerStreet.cpp"
line, = re.findall(r'TEXT\("(They took our school register[^"]+)"', source.read_text())
sermon = json.loads((refs / "01.json").read_text())["text"]
voices = {"01": "Gravelly baritone", "02": "Full pulpit voice", "03": "Quiet authority"}
model = load_model(str(ROOT / MODELS["vox"]))
page = """<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cartyx · Boston Church</title>
<style>
*{box-sizing:border-box}body{max-width:1080px;margin:auto;padding:36px 5vw;min-height:100vh;
background:radial-gradient(ellipse at top left,#263939,#0e2027 75%);color:#fff4e2;font:16px/1.5 system-ui}
h1,h2{font:normal 48px Georgia;margin:18px 0}h2{font-size:21px;margin:4px 0}
header,small{font:600 12px system-ui;letter-spacing:.14em;color:#f4c984;text-transform:uppercase}
p{margin:8px 0;color:#c7d5d3}article,section{display:grid;gap:24px}
article{grid-template-columns:1fr 1fr;margin:24px 0}blockquote{font:19px/1.5 Georgia;margin:0;padding:18px;background:#233c41;border-radius:14px}
blockquote small{display:block;margin-bottom:10px}
section{grid-template-columns:1fr 1.5fr 1.5fr;border-top:1px solid #49626a;align-items:center;padding:22px 0}
audio{width:100%;display:block;height:42px;margin-top:6px}
label{font-size:14px;color:#bad1cf}label.active,output{color:#93dfcc}
button,select{border:0;border-radius:8px;padding:11px 15px;font:600 15px system-ui;cursor:pointer}
button{color:#102328;background:#f4c984}select{color:#fff4e2;background:#2b484b}
nav{display:flex;align-items:center;flex-wrap:wrap;gap:12px;margin:18px 0}
@media(max-width:820px){article,section{grid-template-columns:minmax(0,1fr);gap:12px}h1{font-size:38px}}
</style>
<header>Cartyx &nbsp; / &nbsp; Boston Church &nbsp; / &nbsp; Casting</header>
<h1>The pastor</h1>
<p>Listen for how each voice carries the room, then how it changes when he speaks to one person.</p>"""
page += f"""<article><blockquote><small>Sermon · Audition only</small>“{escape(sermon)}”</blockquote>
<blockquote><small>School register · Game dialogue</small>“{escape(line)}”</blockquote></article>
<nav><button>▶ Play all</button><select aria-label="Playback order"><option>Both lines per voice</option>
<option>Sermons only</option><option>School register only</option></select><output aria-live="polite"></output></nav>"""
for code, note in voices.items():
    ref = refs / f"{code}.wav"
    assert json.loads(ref.with_suffix(".json").read_text())["text"] == sermon
    private = out / f"{code}-register.wav"
    record(model, private, line, 3205, ref_audio=str(ref),
           instruct="Older male minister speaking firmly to one person, grave and deeply concerned, measured, with quiet conviction.")
    page += f"<section><div><small>Voice {code}</small><h2>{note}</h2></div>"
    for name, path in [("Sermon", ref), ("School register", private)]:
        page += f'<label>{name}<audio controls preload="metadata" aria-label="Voice {code} · {name}" src="{pack(path)["src"]}"></audio></label>'
    page += "</section>"
page += """<script>
const tracks=[...document.querySelectorAll('audio')],button=document.querySelector('button'),
order=document.querySelector('select'),statusLine=document.querySelector('output');
let queue=[],current=null;
function stop(){
 queue=[];current=null;button.textContent='▶ Play all';statusLine.textContent='';
 for(const track of tracks)track.pause()
}
function next(){
 if(!queue.length)return stop();
 current=queue.shift();current.currentTime=0;
 current.play().catch(e=>{if(e.name!=='AbortError')stop()})
}
button.onclick=()=>{
 if(current)return stop();
 stop();button.textContent='■ Stop';
 queue=tracks.filter((_,i)=>!order.selectedIndex||i%2===order.selectedIndex-1);next()
};
order.onchange=stop;
for(const t of tracks){
 t.onplay=()=>{
  if(current!==t){current=null;queue=[];button.textContent='▶ Play all'}
  for(const other of tracks)if(other!==t)other.pause();
  t.parentElement.classList.add('active');statusLine.textContent=t.getAttribute('aria-label')
 };
 t.onpause=()=>{t.parentElement.classList.remove('active');if(!t.ended&&tracks.every(x=>x.paused))stop()};
 t.onended=()=>current===t?next():stop()
}
</script></html>"""
(out / "index.html").write_text(page)
