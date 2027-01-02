# Local AI voices

The current cast has **19 approved voices**. Voice approval identifies the speaker to
use for future reads. Each new performance still needs a listening pass. These are
offline auditions. No voices have been assigned to actors in Unreal by these tools.

## Listen in a browser

Run from the root of a dedicated worktree on Apple Silicon. Install `uv` first.
[Setup](../tools/voices/setup.sh) creates a Python 3.12 environment and downloads
pinned MLX checkpoints for VoxCPM2, Qwen3-TTS Base and Qwen3-TTS VoiceDesign.
Allow about 15 GB and internet access for setup. Subsequent renders run locally.

```sh
sh tools/voices/setup.sh
source .audition/venv/bin/activate
python -B tools/voices/guard_cast.py
open .audition/guards/index.html
```

Use the same activated shell for these pages. Open the HTML file to play the
clips in the browser. Keep the generated directory together for pages that
link to nearby audio files.

| Session | Build from the worktree root | Open |
| --- | --- | --- |
| Adam, nine English lines including the boat line | `python -B tools/voices/adam_selected.py` | `open .audition/adam/selected/index.html` |
| Sandra and Joey, original and edited takes | `python -B tools/voices/sibling_edits.py` | `open .audition/siblings/selected/index.html` |
| Ship crew, final choices | `python -B tools/voices/crew_review.py` | `open .audition/crew/selected/index.html` |
| Pastor, sermon and register | `python -B tools/voices/pastor_review.py` | `open .audition/pastor/selected/index.html` |
| Guards, two lines per speaker | `python -B tools/voices/guard_cast.py` | `open .audition/guards/index.html` |

Adam's script renders dialogue from a saved French reference. The other four
pages use checked-in audio without loading a speech model. Browser stars are
local preferences. Record casting changes in Git so another worktree can reproduce them.

## Cast and delivery

Paths below are relative to [tools/voices](../tools/voices/). The ages, accents
and delivery notes describe the audition briefs. The siblings' test phrases,
crew exchanges and sermon are audition material. The existing dialogue used for
comparison comes from [PartnerStreet.cpp](../Harbour/Plugins/CartyxPartner/Source/CartyxPartner/Private/PartnerStreet.cpp).

| Speaker | Choice | English speech engine | Saved reference or selected take |
| --- | --- | --- | --- |
| Adam Paquette | B | VoxCPM2 | [French reference](../tools/voices/adam_b/fr-design-2b.wav) |
| Sandra, 8 | 1 / E | VoxCPM2 | [French reference](../tools/voices/siblings_1/Sandra-E.wav) |
| Joey, 5 | 1 / A | Qwen3-TTS Base | [French reference](../tools/voices/siblings_1/Joey-A.wav) |
| Lookout | 01E slower | VoxCPM2 | [Approved tempo](../tools/voices/crew/alternates/01E-slow.wav) |
| Boatswain | 02 corrected | VoxCPM2 | [Reference](../tools/voices/crew/Boatswain.wav) and [corrected second line](../tools/voices/crew/Boatswain-2.wav) |
| Deckhand | 03A | VoxCPM2 | [Selected read](../tools/voices/crew/alternates/03A.wav) |
| Pastor | 02 | VoxCPM2 | [Reference](../tools/voices/pastor/02.wav) and [Minister line](../tools/voices/pastor/02-register.wav) |

### French speakers reading English

- **Adam** uses the synthetic French B reference from Qwen VoiceDesign. Give
  VoxCPM2 explicit English delivery instructions and listen for a sustained
  French accent through longer lines.
- **Sandra** sounded rushed and angry on the original happy line. Listen for
  a gentle, inviting laugh and room between phrases. Compare the pause edits
  with the original before approving a happy performance.
- **Joey** needs excitement on the first “I did it!” The edit replaces only
  that opening exclamation. The scared read is the strongest guide to his voice.
  Keep both children's scared recordings intact. The happy edits remain under review.

Joey's VoxCPM2 tests drifted upward in pitch when happy and sounded slow and flat
when scared. Qwen remained the choice after the [five-model audition](../tools/voices/README.md#five-model-audition).
That test compared Qwen, VoxCPM2, ZONOS3 Mini, MOSS-TTS v1.5 and Chatterbox
Multilingual v3 across 30 clips. Each engine used the same French references
and English lines without acting prompts. The comparison used English mode
for Qwen. To match Joey 1, use the original French mode with English text and
the exact French reference transcript. The additional comparison models need
about 29 GB and are optional.

### Boston crew and pastor

- **01E** has the rough, older lookout sound. Match the 8.6-second slower
  performance. It already has three 100 ms pause extensions and a pitch-preserving
  tempo factor of 0.87. Applying the slowdown again would change the approved read.
- **02** has a weathered, commanding bass. Check “water” against the corrected
  recording. The [settings](../tools/voices/crew/Boatswain.json) identify the fixed take.
- **03A** is younger, rough and lightly teasing. Use the saved read for continuity.
  Its [settings](../tools/voices/crew/alternates/03A.json) include the original
  synthetic reference prompt and seed. The initial Deckhand and Lookout files
  belong to the earlier audition.
- **Pastor 02** is an older, firm pulpit voice. Compare the same speaker in the
  sermon and the shorter existing Minister line when judging a new take.

### Boston guards

All six men and six women below are approved. The last round added W08, W09
and W10. W07 was declined. [The page builder](../tools/voices/guard_cast.py)
lists the approved IDs and checks both transcripts against the game source.

| Man | Delivery | Woman | Delivery |
| --- | --- | --- | --- |
| M04 | Measured baritone | W01 | Husky and firm |
| M05 | Strong projection, slower edit | W05 | Quiet authority |
| M07 | Resonant bass | W06 | Clear and skeptical |
| M08 | Young and attentive | W08 | Dry and direct |
| M09 | Dry and weary | W09 | Clear and alert |
| M10 | Cool baritone | W10 | Cool and precise |

Use VoxCPM2 with [guards](../tools/voices/guards/)/`<ID>.wav` as the speaker
reference. Compare the question with `<ID>-order.wav` to hear the shift to a
command. Use M04 as a pacing check. Most early candidates rushed the lines,
while M06 dragged.

For M05, keep `M05.wav` as the original synthesis reference. Play
`M05-slow.wav` and `M05-slow-order.wav` for approval. The question adds two
100 ms pauses and uses a tempo factor of 0.87. The command uses 0.89.
These edits are specific to those recordings.

## Make and review a retake

1. Start with the saved speaker WAV. Follow [Adam's renderer](../tools/voices/adam_selected.py)
   for VoxCPM2 or [the sibling script](../tools/voices/siblings.py) for Qwen.
   Reuse the original reference transcript exactly for Qwen. Keep pronunciation
   hints separate from the displayed game text.
2. Write to a fresh directory under `.audition/` using the
   [recording helper](../tools/voices/audition.py). Keep the WAV and JSON together.
   Record the model, reference, text, seed, direction or language, and any edits.
   Existing paths may reuse cached takes or reject changed settings.
3. Compare the original and retake in the browser at similar levels. Check
   identity, accent, first-word energy, pauses, pronunciation and clipped endings.
   Listen to contrasting emotions back to back. If one phrase fails, preserve
   the rest of the accepted performance where possible.
4. After approval, save the exact reference, any fixed edits and their settings
   under `tools/voices/`. Update the relevant page builder and this roster.
   Rebuild the page and play both the individual line and its surrounding lines.
   Keep model weights, environments, working renders and HTML out of Git.

The [audition recipes](../tools/voices/README.md) cover the initial harbor master
experiment, alternate speakers, retake seeds, Joey's cross-model test and the
blind listening page. Rebuilding the review from saved takes preserves the
chosen audio even when a fresh generation differs.
