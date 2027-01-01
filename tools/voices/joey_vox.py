"""Compare Joey's selected Qwen readings with VoxCPM2 using the English WAVs."""
import re
import numpy as np
from scipy.signal import resample_poly
import soundfile as sf
from audition import ROOT, MODELS, load_model, record
from siblings import phrases
from joey_review import build

out = ROOT / "siblings/joey-vox"
out.mkdir(exist_ok=True)
selected = out.parent / "selected"
moods = ["Happy", "Scared"]
refs = [selected / f"Joey-{m}.wav" for m in moods]
model = load_model(str(ROOT / MODELS["vox"]))
quiet = "gentle, quiet, French accent"
happy = out / "Happy-0.wav"
scared = out / "Soft-1.wav"
record(model, happy, phrases["Joey"][0], 901, ref_audio=str(refs[0]), instruct="")
record(model, scared, phrases["Joey"][1], 916, ref_audio=str(refs[1]), instruct=quiet)

# Different text checks whether the same voice carries to gameplay dialogue.
source = ROOT.parent / "Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerStreet.cpp"
lines = re.findall(r'Say\(TEXT\("Joey"\),TEXT\("([^"]+)"\)', source.read_text())
if len(lines) != 2:
    raise ValueError("Review the Joey script selection.")
for i, text in enumerate(lines):
    record(model, out / f"Quiet-{i}.wav", text, 916, ref_audio=str(refs[1]),
           instruct=quiet)


def reel(filename, paths):
    parts = []
    for path in paths:
        data, rate = sf.read(path)
        data = resample_poly(data, 24000, rate)
        gain = min(.94 / np.max(np.abs(data)), .075 / np.sqrt(np.mean(data**2)))
        parts.extend([data * gain, np.zeros(14400)])
    sf.write(out / filename, np.concatenate(parts), 24000)


reel("Joey-comparison.wav", [refs[0], happy, refs[1], scared])
reel("Joey-Long-Wharf.wav", [out / f"Quiet-{i}.wav" for i in range(2)])
build(out)
