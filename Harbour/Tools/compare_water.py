"""Archive four verified Mac captures together with an offline comparison viewer."""
from pathlib import Path
import json
import shutil
import sys

run = sys.argv[1]
out = Path('Results') / (run + '-water')
out.mkdir(parents=True, exist_ok=True)
reference = None
stats = {}
evidence = []
for mode in ['hardware', 'software']:
    stats[mode] = {}
    for variant, level in [('custom','HarbourWater'), ('plugin','HarbourPlugin')]:
        name = f'{run}-{level}-{mode}'
        source = Path('Saved/Agent') / name
        data = json.loads(source.with_suffix('.perf.json').read_text())
        context = data['context']
        settings = {k:context[k] for k in ('camera','back_buffer','scalability','cvars','build','feature_level','rhi')}
        if reference is None:
            reference = settings
        if settings != reference or level != context['map']:
            sys.exit('Inconsistent camera, level or render settings in '+name)
        metrics = dict(fps=round(data['frames']/data['seconds'],1),
                       gpu=round(data['gpu_ms']['avg'],2),p95=round(data['frame_ms']['p95'],2))
        stats[mode][variant] = metrics
        for suffix in ('.png','.perf.json'):
            shutil.copyfile(source.with_suffix(suffix),out / (variant+'-'+mode+suffix))
        evidence.append(name)
        evidence.extend(line for line in source.with_suffix('.log').read_text(errors='replace').splitlines()
                        if any(key in line for key in ['LogInit: OS:', 'LogRendererCore: Ray tracing is',
                               'r.ScreenPercentage =', 'r.DynamicRes.OperationMode =', 'r.FullScreenMode =',
                               'r.SecondaryScreenPercentage.GameViewport =', 'r.Lumen.HardwareRayTracing =',
                               'WaterInfoMeshComponent.StaticMesh =', 'LogAgentCapture: Display: Agent perf']))
(out/'render-paths.txt').write_text('\n'.join(evidence)+'\n')
page = Path(__file__).with_name('water_viewer.html').read_text()
size = ' × '.join(map(str,reference['back_buffer']))
(out/'index.html').write_text(page.replace('BENCHMARK_DATA',json.dumps(stats)).replace('PIXEL_SIZE',size))
print((out/'index.html').resolve())
