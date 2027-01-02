"""Build the offline guard audition from reviewed takes. No model loads required."""
import json
import re
from pathlib import Path

from audition import ROOT
from casting_page import pack

VOICES = {
    "M01": "Gravelly bass", "M02": "Clipped tenor", "M03": "Dry rasp",
    "M04": "Measured baritone", "M05": "Brisk and blunt", "M06": "Low and deliberate",
    "W01": "Husky and firm", "W02": "Sharp and clear", "W03": "Weathered and direct",
    "W04": "Cool and composed",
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
    for code, note in VOICES.items():
        clips = []
        for suffix, text in [("", question), ("-order", command)]:
            path = base / f"{code}{suffix}.wav"
            settings = json.loads(path.with_suffix(".json").read_text())["settings"]
            if settings["text"] != text or (suffix and settings["ref_audio"] != code+".wav"):
                raise ValueError(f"Review script or reference for {path}")
            clips.append(pack(path))
        voices[code] = dict(note=note, clips=clips)
    payload = json.dumps(dict(voices=voices, lines=[question, command]), ensure_ascii=False)
    template = base.with_suffix(".html").read_text()
    (out / "index.html").write_text(template.replace("/*CAST*/null", payload))


if __name__ == "__main__":
    build()
