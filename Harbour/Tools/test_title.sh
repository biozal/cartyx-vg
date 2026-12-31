#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved/Agent
log=$PWD/Saved/Agent/TitleTest.log
size=$(Tools/display.sh drawable)
./"Play Cartyx.command" -TitleTest -unattended "-abslog=$log" "$@"
python3 - "$log" "$size" <<'PY'
from pathlib import Path
import struct
import sys

log = Path(sys.argv[1])
text = log.read_text(errors='replace')
offscreen = any(line.startswith('LogInit: Command Line:') and '-RenderOffscreen' in line.split() for line in text.splitlines())
def missing_ime_window(line):
    return offscreen and 'LogMacTextInputMethodSystem: Error:' in line and "context failed when its window couldn't be found" in line

failed = [s for s in text.splitlines() if not missing_ime_window(s) and any(x in s for x in
          ('TITLE CHECK FAILED', 'Fatal error:', 'Error:', 'Ensure condition failed', 'Failed to compile Material'))]
if failed:
    sys.exit('\n'.join(failed[:18]))

for msg in ('Boston entered at checkpoint 0', 'TITLE checks finished'):
    if msg not in text:
        sys.exit('Missing check — ' + msg)

names = [
    'TitleScreen', 'TitleScreenLookEachOther', 'TitleScreenHugReach', 'TitleScreenHug', 'TitleCredits',
    'TitleSettingsVideo', 'TitleSettingsGraphics', 'TitleSettingsAudio',
    'TitleSettingsKeyboard', 'TitleSettingsController',
    'PauseMenu', 'TitleScreenWithSave', 'LoadGameScreen'
]
for name in names:
    if f'Tracing Screenshot "{name}"' not in text:
        sys.exit('Missing capture — ' + name)
    p = log.parent / (name + '.png')
    data = p.read_bytes()[:24]
    got = '%dx%d' % struct.unpack('>II', data[16:24])
    if got != sys.argv[2] or data[:8] != b'\x89PNG\r\n\x1a\n':
        sys.exit(f'Invalid capture for {name} at {got}')

print(f'Passed Title Screen, Settings, Credits, Save/Load and Pause checks. {len(names)} screenshots at {sys.argv[2]}.')
PY
