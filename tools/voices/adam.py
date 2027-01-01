"""Adam Paquette casting, using the guide's existing Long Wharf dialogue."""
import argparse
import re

from audition import ROOT, MODELS, record, load_model

SOURCE = ROOT.parent / "Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerStreet.cpp"
lines = re.findall(r'Say\(TEXT\("The guide"\),TEXT\("([^"]+)"\)', SOURCE.read_text())
if len(lines) != 9:
    raise ValueError("Guide dialogue changed. Review the selected lines.")
out = ROOT / "adam"
out.mkdir(exist_ok=True)
reference = lines[0] + " " + lines[1].split(".")[0] + "."
# A private pronunciation aid for the synthetic references only.
french = "Vous avez répondu à l'annonce ? Montrez-moi vos mains. J'espérais qu'elles seraient sûres."
profile = ("French male, 48 years old, deep resonant gravelly baritone, native French "
           "from France, tired and guarded, intimate, understated delivery.")
voices = {
    "A": ("fr-design-1", 980, "Un homme français de quarante-cinq ans. Voix grave, chaleureuse et légèrement éraillée. Il parle calmement avec un fort accent français."),
    "B": ("fr-design-2b", 182, profile),
    "C": ("fr-design-4b", 184, profile),
}
reads = [
    ("Notice", reference, 411, ""),
    ("Surprise", lines[2], 812, ", startled and guarded"),
    ("Warning", lines[6], 816, ", serious, quietly warning"),
    ("Reassurance", lines[8], 818, ", gentle and reassuring"),
]


def render(stage):
    model = load_model(str(ROOT / MODELS[stage]))
    for label, (stem, seed, description) in voices.items():
        ref = out / f"{stem}.wav"
        if stage == "design":
            record(model, ref, french, seed, instruct=description, lang_code="french")
            continue
        for title, text, take, direction in reads:
            if stage == "vox":
                options = dict(instruct="speaking English with a strong French accent" + direction)
            else:
                options = dict(lang_code="french", ref_text=french)
            record(model, out / f"{label}-{stage}-{title}.wav", text, take,
                   ref_audio=str(ref), **options)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", choices=MODELS)
    render(parser.parse_args().stage)
