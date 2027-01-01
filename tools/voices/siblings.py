"""Private casting tests for Sandra and Joey. No gameplay changes."""
import argparse
from audition import ROOT, MODELS, record, load_model

out = ROOT / "siblings"
out.mkdir(exist_ok=True)
roles = {
    "Sandra": ("eight-year-old French girl", "bright, sweet, articulate, curious, light and clear",
               "Regarde, j'ai réussi ! Viens voir, je vais te montrer comment on fait."),
    "Joey": ("five-year-old French boy", "adorable tiny preschool boy, high soft voice, round vowels, short hesitant phrases",
             "Regarde ! Je l'ai fait tout seul. Tu as vu ? Je peux le refaire !"),
}
styles = [
    ("Happy", "happy, excited, smiling with delight"),
    ("Scared", "scared, whispering nervously with a slight tremble"),
]
phrases = {
    "Sandra": ["Look, I did it! Come here, I'll show you how.", "Did you hear that? Please, stay close to me."],
    "Joey": ["I did it! Did you see? I did it all by myself!", "I'm scared. Can you hold my hand?"],
}


def generate(stage):
    model = load_model(str(ROOT / MODELS[stage]))
    for i in range(5):
        for name, (role, tone, french) in roles.items():
            if stage == "qwen" and i not in (0, 3, 4):
                continue
            stem = f"{name}-{'ABCDE'[i]}"
            ref = out / f"{stem}.wav"
            description = f"A real {role}, native French from France. {tone}. Natural little child's voice, intimate and spontaneous."
            if i >= 3:
                child = "petite fille de huit ans" if name == "Sandra" else "tout petit garçon de cinq ans"
                description = f"Voix naturelle d'un enfant français, {child}. Une voix douce et mignonne, un peu timide, qui parle tout bas avec tendresse. Très jeune, légère, enfantine."
            if stage == "design":
                record(model, ref, french, 220+i, instruct=description, lang_code="french")
                continue
            for j, (emotion, direction) in enumerate(styles):
                if stage == "qwen":
                    record(model, out / f"{stem}Q-{emotion}.wav", phrases[name][j], 430+j,
                           ref_audio=str(ref), ref_text=french, lang_code="french")
                    continue
                instruction = f"{role} speaking English with a French accent, {direction}"
                if i >= 3:
                    instruction = "English with a strong French accent, " + ("giggling happily, sweet and soft" if j == 0 else "terrified, shaky breath, whispering very quietly, near tears")
                record(model, out / f"{stem}-{emotion}.wav", phrases[name][j], 330+j,
                       ref_audio=str(ref), instruct=instruction)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("stage", choices=["design", "vox", "qwen"])
    generate(parser.parse_args().stage)
