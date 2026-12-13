#!/usr/bin/env python3
"""Build a static browser release with the activated Emscripten SDK."""
import argparse
import hashlib
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXPORTS = [
    '_vn_' + name
    for name in (
        'init', 'reset', 'turn', 'step', 'pause', 'undo', 'finish',
        'auto', 'restore_score', 'clear_scores', 'state', 'error',
    )
]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=ROOT / 'build-web')
    args = parser.parse_args()
    compiler = shutil.which('em++') or shutil.which('em++.bat')
    if not compiler:
        parser.error('em++ not found. Activate Emscripten first (see Docs/WEB.md).')
    out = args.out.resolve()
    if out == ROOT or out == ROOT / 'Web' or out in ROOT.parents:
        parser.error('Choose a separate build output folder.')
    out.mkdir(parents=True, exist_ok=True)
    import json
    command = [
        compiler,
        '-std=c++17',
        '-O2',
        '-fexceptions',
        '-Wall',
        '-Wextra',
        '-Wpedantic',
        '-I' + str(ROOT / 'Headers'),
        *[
            str(ROOT / 'Sources' / name)
            for name in (
                'Game.cpp', 'Snake.cpp', 'GridMap.cpp',
                'Pathfinding.cpp', 'WebBridge.cpp',
            )
        ],
        '--no-entry',
        '-sMODULARIZE=1',
        '-sEXPORT_ES6=1',
        '-sENVIRONMENT=web,node',
        '-sALLOW_MEMORY_GROWTH=1',
        '-sFILESYSTEM=0',
        '-sEXPORTED_FUNCTIONS=' + json.dumps(EXPORTS, separators=(',', ':')),
        '-sEXPORTED_RUNTIME_METHODS=["UTF8ToString"]',
        '-o',
        str(out / 'engine.mjs'),
    ]
    subprocess.run(command, check=True)
    for path in (ROOT / 'Web').iterdir():
        if path.is_file():
            shutil.copy2(path, out / path.name)
    shutil.copy2(ROOT / 'CREDITS.md', out / 'CREDITS.md')
    fingerprint = hashlib.sha256()
    for path in sorted(out.iterdir()):
        if path.is_file() and path.name != 'sw.js':
            fingerprint.update(path.name.encode())
            fingerprint.update(path.read_bytes())
    sw = out / 'sw.js'
    sw.write_text(sw.read_text().replace('__BUILD_ID__', fingerprint.hexdigest()[:16]), encoding='utf-8')
    print(f'Web build: {out}\nServe with: python -m http.server 8000 --directory "{out}"')

if __name__ == '__main__':
    main()
