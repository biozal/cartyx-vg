"""Render matched English auditions from one fixed French reference per actor."""
import argparse
import json
from pathlib import Path
from time import perf_counter

from audition import ROOT, MODELS, load_model, mx, np, sf
from siblings import phrases
from huggingface_hub import snapshot_download

HERE = Path(__file__).resolve().parent
OUT = ROOT / "casting"
REPOS = {
    "zonos": "mlx-community/ZONOS3-Mini",
    "chatter": "mlx-community/chatterbox-multilingual-v3",
    "moss": "OpenMOSS-Team/MOSS-TTS-v1.5",
}
REFERENCES = {"Joey": "siblings_1/Joey-A", "Sandra": "siblings_1/Sandra-E",
              "Adam": "adam_b/fr-design-2b"}
LINES = {**phrases, "Adam": ["You answered the notice? Let me see your hands.",
                            "If they trace the load, they’ll come looking for whoever signs."]}
LABELS = {"Joey": ["Happy", "Scared"], "Sandra": ["Happy", "Scared"], "Adam": ["Notice", "Warning"]}


def render(engine, seed):
    OUT.mkdir(exist_ok=True)
    path = snapshot_download(REPOS[engine], local_files_only=True, ignore_patterns=["*.py", "images/*"]) if engine in REPOS else str(ROOT / MODELS[engine])
    model = load_model(path)
    for name, stem in REFERENCES.items():
        ref = HERE / (stem + ".wav")
        transcript = json.loads(ref.with_suffix(".json").read_text())["settings"]["text"]
        for i, text in enumerate(LINES[name]):
            dest = OUT / f"{name}-{engine}-{i}.wav"
            if dest.exists():
                continue
            options = {"ref_audio": str(ref)}
            if engine == "chatter":
                audio, rate = sf.read(ref, dtype="float32")
                options = dict(audio_prompt=mx.array(audio), audio_prompt_sr=rate,
                               verbose=False, lang_code="en")
            elif engine == "qwen":
                options.update(ref_text=transcript, lang_code="english")
            elif engine == "moss":
                options.update(language="English")
            elif engine == "zonos":
                options.update(seed=seed)
            mx.random.seed(seed)
            start = perf_counter()
            parts = list(model.generate(text=text, max_tokens=240, **options))
            chunks = []
            for p in parts:
                a = np.asarray(p.audio, dtype=np.float32).squeeze()
                if a.ndim == 2:
                    a = a.mean(axis=int(a.shape[0] > a.shape[1]))
                chunks.append(a)
            data = np.concatenate(chunks)
            rate = parts[0].sample_rate
            peak = np.max(np.abs(data))
            if not np.isfinite(peak) or peak < .001 or not .4 < len(data)/rate < 18:
                raise ValueError(f"Check {dest}, peak {peak}, duration {len(data)/rate}")
            sf.write(dest, data / max(1, peak/.97), rate)
            dest.with_suffix(".json").write_text(json.dumps(dict(text=text, seed=seed, reference=stem,
                seconds=len(data)/rate, elapsed=perf_counter()-start), indent=2))
            print(dest.name, len(data)/rate, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", choices=[*REPOS, "vox", "qwen"])
    parser.add_argument("--seed", type=int, default=204)
    args = parser.parse_args()
    render(args.engine, args.seed)
