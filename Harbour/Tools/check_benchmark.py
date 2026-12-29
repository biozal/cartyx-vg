"""Validate one Unreal AgentCapture run before presenting it as a gameplay benchmark."""
import json
from pathlib import Path
import sys

size, mode, base = sys.argv[1:4]
level = sys.argv[4] if len(sys.argv)>4 else "HarbourWater"
data = json.loads(Path(base + '.perf.json').read_text())
log = Path(base + '.log').read_text(errors='replace')
context = data['context']
actual = 'x'.join(map(str, context['back_buffer']))

def require(condition, message):
    if not condition:
        sys.exit(f'Rejected {base} — {message}')

require(actual == size, f'expected {size}, got {actual}')
require(context['map'] == level, 'unexpected level')
require(Path(base + '.png').is_file(), 'missing screenshot')
require('Failed to compile Material' not in log, 'material compilation failed')
if level == 'HarbourPlugin':
    require(any('.WaterInfoMeshComponent.StaticMesh = ' in line and not line.rstrip().endswith('None')
                for line in log.splitlines()), 'missing plugin surface mesh')
if '--performance' in sys.argv[5:]:
    require(' -SystemSettings=Performance ' in log, 'missing Boston Performance profile')
    for setting in ('r.Lumen.ScreenProbeGather.DownsampleFactor = "32"',
                    'r.Lumen.ScreenProbeGather.TracingOctahedronResolution = "4"',
                    'r.Lumen.TranslucencyVolume.Enable = "0"',
                    'r.Water.SingleLayer.Reflection = "1"',
                    'r.Water.SingleLayer.Reflection.DownsampleFactor = "1"'):
        require(setting in log, f'unverified Performance setting {setting}')
    if mode == 'hardware':
        require('r.Lumen.HardwareRayTracing = "1"' in log, 'hardware Lumen disabled')
require(float(context['cvars']['r.ScreenPercentage']) == 100, 'render scale changed')
for setting in ('r.SecondaryScreenPercentage.GameViewport = "100"',
                'r.DynamicRes.OperationMode = "0"', 'r.FullScreenMode = "1"', ' -fullscreen '):
    require(setting in log, f'unverified display setting {setting}')
state = 'enabled' if mode == 'hardware' else 'disabled'
require(f'LogRendererCore: Ray tracing is {state}' in log, f'ray tracing should be {state}')
require(data['seconds'] >= 9.9 and data['frames'] > 0, 'incomplete sample')
print(f"{level} {mode} {actual} @ 100%   {data['frames']/data['seconds']:.1f} fps   "
      f"GPU {data['gpu_ms']['avg']:.2f} ms   p95 frame {data['frame_ms']['p95']:.2f} ms")
