"""Build the offline guard audition from reviewed takes. No model loads required."""
import json
import re
from pathlib import Path

from audition import ROOT
from casting_page import pack

APPROVED = {
    "M05": "Slower take", "M04": "Measured baritone",
    "W01": "Husky and firm",
    "M07": "Resonant bass", "M08": "Young and attentive",
    "M09": "Dry and weary", "M10": "Cool baritone",
    "W05": "Quiet authority", "W06": "Clear and skeptical",
}
CANDIDATES = {
    "W08": "Dry and direct", "W09": "Clear and alert", "W10": "Cool and precise",
}
base = Path(__file__).with_name("guards")
out = ROOT / "guards"
source = ROOT.parent / "Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerStreet.cpp"
script = source.read_text()
command, = re.findall(r'Say\(TEXT\("Wharf watch"\),TEXT\("([^"]+)"\)', script)
question, = re.findall(r'TEXT\("(Wages or cargo\?[^"]+)"', script)


def build():
    out.mkdir(exist_ok=True)
    voices = {}
    for code, note in (APPROVED | CANDIDATES).items():
        clips = []
        for suffix, text in [("", question), ("-order", command)]:
            stem = "M05-slow" if code == "M05" else code
            path = base / f"{stem}{suffix}.wav"
            settings = json.loads(path.with_suffix(".json").read_text())["settings"]
            if settings["text"] != text or (suffix and settings["ref_audio"] != code+".wav"):
                raise ValueError(f"Review script or reference for {path}")
            clips.append(pack(path))
        voices[code] = dict(note=note, clips=clips, approved=code in APPROVED)
    payload = json.dumps(dict(voices=voices, lines=[question, command]), ensure_ascii=False)
    template = base.with_suffix(".html").read_text()
    (out / "index.html").write_text(template.replace("/*CAST*/null", payload))


if __name__ == "__main__":
    build()
