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


wharf = out / "Joey-Long-Wharf.wav"
reel(wharf.name, [out / f"Quiet-{i}.wav" for i in range(2)])

# Use the same English voice reference for both emotions.
happy = out / "T4-0.wav"
record(model, happy, "I did it! Did you see? I did it all by myself.", 920,
       ref_audio=str(wharf), instruct="a boy smiling proudly")


def frightened(stem, seed, instruction, spans):
    raw = out / f"{stem}.wav"
    record(model, raw, "I'm scared, can you hold my hand?", seed,
           ref_audio=str(wharf), instruct=instruction)
    data, rate = sf.read(raw)
    # Edits are in hundredths of a second, inside pauses in these specific takes.
    pieces = []
    for start, end in spans:
        piece = data[start * rate // 100:end * rate // 100].copy()
        fade = np.linspace(0, 1, rate // 200)
        piece[:len(fade)] *= fade
        piece[-len(fade):] *= fade[::-1]
        pieces.append(piece)
    result = out / f"{stem}-edit.wav"
    sf.write(result, np.concatenate(pieces), rate)
    return result


scared = frightened("T1-1", 917, "anxious, scared, urgent",
                    [(16, 52), (101, 192), (218, 366)])
frightened("T3-1", 919, "fearful, trembling", [(10, 114), (144, 294)])
reel("Joey-comparison.wav", [refs[0], happy, refs[1], scared])
build(out)
