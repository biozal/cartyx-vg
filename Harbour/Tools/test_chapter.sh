#!/bin/bash
# The test flag isolates character and checkpoint writes from the player's slot.
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Agent
log=$PWD/Saved/Agent/ChapterTest.log
size=$(Tools/display.sh drawable)
./"Play Name We Carry.command" -PartnerTest -TailorTest -unattended "-abslog=$log" "$@"
python3 - "$log" "$size" <<'PY'
from pathlib import Path
import re
import struct
import sys

log = Path(sys.argv[1])
text = log.read_text(errors='replace')
# Offscreen Slate has no native window for the Mac input method. The
# name entry assertion still exercises Slate's character and focus events.
offscreen = any(line.startswith('LogInit: Command Line:') and '-RenderOffscreen' in line.split() for line in text.splitlines())
def missing_ime_window(line):
    return offscreen and 'LogMacTextInputMethodSystem: Error:' in line and "context failed when its window couldn't be found" in line

failed = [s for s in text.splitlines() if not missing_ime_window(s) and any(x in s for x in
          ('CHAPTER CHECK FAILED', 'Fatal error:', 'Error:', 'Ensure condition failed', 'Failed to compile Material'))]
if failed:
    sys.exit('\n'.join(failed[:18]))
if study := re.search(r'-StudySpecies=(\w+)', text):
    messages = ['Boston entered at checkpoint 0', 'CHAPTER species study finished']
    names = [study[1]+'-'+view for view in ('Creator', 'Dock', 'Walk', 'Run')]
elif '-LookResume' in text:
    messages = ['CHAPTER resume look checks finished','Boston entered at checkpoint 2']
    names = ['MonkIdentity','MonkFaces','MonkMarket']
else:
    messages = ['CHAPTER tested 432 combinations', 'CHAPTER rendered 60 character sets', 'CHAPTER traffic checks',
                'CHAPTER controller movement and creator checks finished', 'Quay/Boston shift',
                'CHAPTER Market Row closest pass','Boston entered at checkpoint 0', 'CHAPTER checks finished']
    if text.count('CHAPTER pass dt ') != 6:
        sys.exit('Missing pedestrian passing checks')
    names = ['PartnerIdentity', 'PartnerGallery', 'PartnerArmor', 'PartnerDyes', 'PartnerFaces', 'PartnerClose', 'PartnerWhiskers', 'PartnerLeather', *[f'PartnerPage{i}' for i in range(1,6)]]
    names += ['Boston'+n for n in ('Start','Family','Freight','Map','Guide','Traveler','Joey','Sandra','Loft','Market','Square','Press',
                                   'Chapel','Coach','Landing','Workshop','Tavern','Printroom','ChurchApproach','ChurchPew')]
if '-CastStudy' in text:
    messages.append('CHAPTER rendered 48 Catfolk class portraits and 48 gear views')
    messages.append('CHAPTER rendered and restored 12 wardrobe studies')
if '-HeadFit' in text:
    messages.append("CHAPTER checked %d exposed skin portraits" % (1408 if "-CastStudy" in text else 1376))
    messages.append('CHAPTER fit 19200 portraits, 161280 poses, 0 failed' if '-CastStudy' in text else
                    'CHAPTER fit 10800 portraits, 90720 poses, 0 failed')
for message in messages:
    if message not in text:
        sys.exit('Missing check — ' + message)
for name in names:
    if f'Tracing Screenshot "{name}"' not in text:
        sys.exit('Missing capture — ' + name)
    with (log.parent / (name+'.png')).open('rb') as file:
        data = file.read(24)
    size = '%dx%d' % struct.unpack('>II', data[16:24])
    if size != sys.argv[2] or data[:8] != b'\x89PNG\r\n\x1a\n':
        sys.exit('Invalid capture for ' + name + ' at ' + size)
print(f'Passed input, sheet, story and save checks. {len(names)} screenshots at {size}.')
PY
