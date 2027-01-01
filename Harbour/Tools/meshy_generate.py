#!/usr/bin/env python3
"""Submit isolated architectural studio concepts to Meshy.ai Image-to-3D API and download GLB assets.
Reads `meshy-ai-key` from the workspace `.env` file (never printed or logged).
"""
import argparse
import base64
import json
import os
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path


def load_meshy_key() -> str:
    candidates = [
        Path.cwd() / '.env',
        Path(__file__).resolve().parents[2] / '.env',
        Path('/Users/labeaaa/Developer/cartyx-rpg/.env'),
    ]
    for path in candidates:
        if path.exists():
            for raw in path.read_text(encoding='utf-8').splitlines():
                line = raw.strip()
                if not line or line.startswith('#') or '=' not in line:
                    continue
                k, v = line.split('=', 1)
                if 'MESHY' in k.upper():
                    return v.strip().strip('"').strip("'")
    raise RuntimeError('Missing meshy-ai-key in .env')


def api_request(key: str, method: str, url: str, payload=None):
    headers = {
        'Authorization': f'Bearer {key}',
        'User-Agent': 'CartyxRPG/1.0',
    }
    data = None
    if payload is not None:
        headers['Content-Type'] = 'application/json'
        data = json.dumps(payload).encode('utf-8')
    req = urllib.request.Request(url, data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=45) as resp:
            return resp.status, json.loads(resp.read().decode('utf-8'))
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode('utf-8', errors='replace')


def submit_image_to_3d(key: str, img_path: Path, polycount: int) -> str:
    mime = 'image/png' if img_path.suffix.lower() == '.png' else 'image/jpeg'
    b64 = base64.b64encode(img_path.read_bytes()).decode('ascii')
    data_uri = f'data:{mime};base64,{b64}'

    base_payload = {
        'image_url': data_uri,
        'enable_pbr': True,
        'should_texture': True,
        'should_remesh': True,
        'topology': 'triangle',
        'target_polycount': polycount,
    }
    # Prefer latest Meshy model; gracefully fallback if endpoint expects default omitted
    for ai_model in ('latest', None):
        payload = dict(base_payload)
        if ai_model:
            payload['ai_model'] = ai_model
        code, body = api_request(key, 'POST', 'https://api.meshy.ai/openapi/v1/image-to-3d', payload)
        if code in (200, 201, 202) and isinstance(body, dict) and body.get('result'):
            return body['result']
        print(f'  Attempt ai_model={ai_model} returned HTTP {code}: {str(body)[:220]}', flush=True)
    raise RuntimeError(f'Failed to submit {img_path.name} to Meshy Image-to-3D')


def download_file(url: str, dst: Path):
    req = urllib.request.Request(url, headers={'User-Agent': 'CartyxRPG/1.0'})
    with urllib.request.urlopen(req, timeout=120) as r, open(dst, 'wb') as f:
        while True:
            chunk = r.read(65536)
            if not chunk:
                break
            f.write(chunk)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out-dir', required=True, help='Output folder for downloaded GLB + metadata')
    ap.add_argument('--polycount', type=int, default=80000)
    ap.add_argument('jobs', nargs='+', help='name=path/to/image.jpg pairs')
    args = ap.parse_args()

    key = load_meshy_key()
    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)

    code, bal = api_request(key, 'GET', 'https://api.meshy.ai/openapi/v2/balance')
    print(f'Starting Meshy balance ({code}): {bal.get("balance") if isinstance(bal, dict) else bal}', flush=True)

    tasks = {}
    for spec in args.jobs:
        name, path_str = spec.split('=', 1)
        img_path = Path(path_str)
        assert img_path.exists(), f'Missing image: {img_path}'
        glb_path = out_dir / f'{name}.glb'
        if glb_path.exists() and glb_path.stat().st_size > 10000:
            print(f'SKIP {name}: already exists ({glb_path.stat().st_size} bytes)', flush=True)
            continue
        tid = submit_image_to_3d(key, img_path, args.polycount)
        tasks[name] = tid
        print(f'SUBMITTED {name} -> task {tid}', flush=True)

    # Poll all submitted tasks concurrently
    pending = dict(tasks)
    results = {}
    while pending:
        time.sleep(10)
        for name, tid in list(pending.items()):
            code, data = api_request(key, 'GET', f'https://api.meshy.ai/openapi/v1/image-to-3d/{tid}')
            if code != 200 or not isinstance(data, dict):
                print(f'  POLL {name}: HTTP {code}', flush=True)
                continue
            status = data.get('status')
            prog = data.get('progress', 0)
            print(f'  {name}: {status} ({prog}%)', flush=True)
            if status == 'SUCCEEDED':
                glb_url = (data.get('model_urls') or {}).get('glb')
                thumb_url = data.get('thumbnail_url')
                assert glb_url, f'No GLB URL for {name}'
                glb_dst = out_dir / f'{name}.glb'
                download_file(glb_url, glb_dst)
                if thumb_url:
                    download_file(thumb_url, out_dir / f'{name}_preview.png')
                (out_dir / f'{name}.json').write_text(json.dumps({
                    'task_id': tid,
                    'status': status,
                    'glb_bytes': glb_dst.stat().st_size,
                    'polycount_target': args.polycount,
                }, indent=2))
                print(f'DOWNLOADED {name}.glb ({glb_dst.stat().st_size} bytes)', flush=True)
                results[name] = str(glb_dst)
                del pending[name]
            elif status in ('FAILED', 'CANCELED', 'EXPIRED'):
                print(f'FAILED {name}: {data.get("task_error")}', flush=True)
                del pending[name]

    code, bal2 = api_request(key, 'GET', 'https://api.meshy.ai/openapi/v2/balance')
    print(f'Remaining Meshy balance ({code}): {bal2.get("balance") if isinstance(bal2, dict) else bal2}', flush=True)
    print(f'COMPLETED {len(results)}/{len(tasks)} models', flush=True)


if __name__ == '__main__':
    main()
