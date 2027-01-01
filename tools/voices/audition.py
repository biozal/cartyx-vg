"""Offline Apple Silicon casting test. All audio stays outside gameplay."""
import argparse
import json
import os
from pathlib import Path
from time import perf_counter

ROOT = Path(__file__).resolve().parents[2] / ".audition"
os.environ["HF_HOME"] = str(ROOT / "hf")
os.environ["HF_HUB_OFFLINE"] = "1"

import mlx.core as mx
import numpy as np
import soundfile as sf
from mlx_audio.tts.utils import load_model

MODELS = {
    "vox": "VoxCPM2-bf16",
    "design": "Qwen3-TTS-12Hz-1.7B-VoiceDesign-bf16",
    "qwen": "Qwen3-TTS-12Hz-1.7B-Base-bf16",
}
PROFILE = ("Male, late fifties, deep baritone, slightly gravelly. Subtle coastal "
           "New England accent, measured and quietly authoritative, with natural warmth.")
SCRIPT = "This is a voice test. Take a moment, listen closely, and tell me when you're ready."
READS = [
    ("Neutral", "calm, matter of fact", "We can try that again."),
    ("Welcoming", "warm and welcoming", "It's good to see you. Come on in."),
    ("Suspicious", "quietly suspicious, hesitant", "Wait a minute. Who told you that?"),
    ("Angry", "angry, sharp and commanding", "Stop! I said stop!"),
    ("Sorrowful", "soft, sorrowful, slow", "I'm sorry. I thought we had more time."),
    ("Amused", "amused, smiling, playful", "Well, that's one way to do it!"),
]


# Existing Wharf watch dialogue, PartnerStreet.cpp (boat branch and local greeting).
WHARF = [
    ("Wages", "brisk, dry, businesslike", "Wages or cargo? If you’re collecting wages, come back tomorrow. If it’s cargo, come back with a receipt."),
    ("Clerk", "firm, slightly impatient", "Stand there. Keep your finger on the page. I’ll fetch the clerk."),
]


def record(model, path, text, seed, **kwargs):
    meta = path.with_suffix(".json")
    settings = dict(text=text, seed=seed, **kwargs)
    if path.exists() and meta.exists():
        if json.loads(meta.read_text())["settings"] != settings:
            raise ValueError(f"Settings changed for {path}. Use a fresh output folder.")
        return
    mx.random.seed(seed)
    start = perf_counter()
    parts = list(model.generate(text=text, max_tokens=240, **kwargs))
    data = np.concatenate([np.asarray(p.audio, dtype=np.float32).reshape(-1) for p in parts])
    rate = parts[0].sample_rate
    elapsed = perf_counter() - start
    peak = float(np.abs(data).max())
    duration = len(data) / rate
    if not np.isfinite(peak) or peak < 0.001 or not 0.4 <= duration < 18:
        raise ValueError(f"Check {path.name}: {duration}s, peak {peak}")
    sf.write(path, data / max(1, peak / 0.98), rate, subtype="PCM_16")
    meta.write_text(json.dumps(dict(settings=settings, sample_rate=rate,
                                    seconds=duration, render_seconds=elapsed), indent=2))
    print(f"{path.name}: {duration:.2f}s audio in {elapsed:.2f}s", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", choices=[*MODELS, "cast"])
    parser.add_argument("--reference", default="vox-1")
    parser.add_argument("--folder", default="review")
    args = parser.parse_args()
    out = ROOT / args.folder
    out.mkdir(parents=True, exist_ok=True)
    design = args.stage in ("cast", "design")
    key = "vox" if args.stage == "cast" else args.stage
    model = load_model(str(ROOT / MODELS[key]))
    options = {} if key == "vox" else dict(lang_code="english")
    if design:
        for i in range(1, 4):
            record(model, out / f"{key}-{i}.wav", SCRIPT, 130 + i, instruct=PROFILE, **options)
        return
    ref = out / f"{args.reference}.wav"
    if not ref.exists():
        parser.error(f"Missing {ref}")
    for i, (name, direction, text) in enumerate(READS + WHARF):
        control = dict(instruct=direction) if key == "vox" else dict(ref_text=SCRIPT)
        # Initial Qwen take truncated the last word with seed 524.
        seed = 624 if key == "qwen" and name == "Sorrowful" else 520 + i
        record(model, out / f"{args.reference}-{key}-{name}.wav", text, seed,
               ref_audio=str(ref), **control, **options)


if __name__ == "__main__":
    main()
