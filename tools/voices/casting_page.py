"""Package local, level-matched listening copies into a portable offline page."""
import base64
import io
import json
from scipy.signal import resample_poly
from compare import HERE, ROOT, OUT, LINES, LABELS, REFERENCES, np, sf

models = {"qwen": "Qwen3-TTS", "vox": "VoxCPM2", "zonos": "ZONOS3-Mini",
          "moss": "MOSS-TTS v1.5", "chatter": "Chatterbox V3"}


def pack(path):
    audio, rate = sf.read(path)
    assert audio.ndim == 1 and np.isfinite(audio).all() and audio.any()
    audio = resample_poly(audio, 24000, rate)
    # Match active speech levels, ignoring quiet frames and leaving peak headroom.
    frames = audio[:len(audio)//480*480].reshape(-1, 480)
    power = np.mean(frames**2, axis=1)
    rms = np.sqrt(power[power > power.max() * .001].mean())
    audio *= min(.93 / np.max(abs(audio)), .075 / rms)
    peaks = np.array([np.max(abs(chunk)) for chunk in np.array_split(audio, 68)])
    buffer = io.BytesIO()
    sf.write(buffer, audio, 24000, format="WAV", subtype="PCM_16")
    return dict(seconds=round(len(audio)/24000, 1), wave=np.rint(30*np.sqrt(peaks/peaks.max())).tolist(),
                src="data:audio/wav;base64," + base64.b64encode(buffer.getvalue()).decode())


def build():
    actors = {}
    for actor, script in LINES.items():
        takes = {}
        for key in models:
            pair = []
            for i, text in enumerate(script):
                path = OUT / f"{actor}-{key}-{i}.wav"
                meta = json.loads(path.with_suffix(".json").read_text())
                assert meta["text"] == text and meta["reference"] == REFERENCES[actor]
                pair.append(pack(path))
            takes[key] = pair
        previous = ROOT / ("adam/selected" if actor == "Adam" else "siblings/selected")
        extras = {}
        paths = [previous / (f"{actor}-{label}.wav" if actor != "Adam" else f"{label}.wav")
                 for label in LABELS[actor]]
        if all(p.exists() for p in paths):
            extras["Earlier Qwen3 edit" if actor == "Joey" else "Earlier VoxCPM2 edit"] = list(map(pack, paths))
        if actor == "Joey":
            paths = [ROOT / "siblings/joey-vox" / f for f in ("T4-0.wav", "T1-1-edit.wav")]
            if all(p.exists() for p in paths):
                extras["Earlier VoxCPM2 edit"] = list(map(pack, paths))
        actors[actor] = dict(script=script, labels=LABELS[actor], takes=takes,
                             ref=pack(HERE / (REFERENCES[actor]+".wav")), extras=extras)
    template = (HERE / "casting.html").read_text()
    payload = json.dumps(dict(models=models, actors=actors), ensure_ascii=False)
    (OUT / "index.html").write_text(template.replace("/*CAST*/null", payload))


if __name__ == "__main__":
    build()
