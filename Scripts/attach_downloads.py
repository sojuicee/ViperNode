#!/usr/bin/env python3
"""Attach existing native ZIPs to a compiled static site and update its download index."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import zipfile


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--site', type=Path, default=Path('build-web'))
    p.add_argument('--packages', type=Path, default=Path('native-packages'))
    a = p.parse_args()
    if not all(((a.site / name).is_file() for name in ('engine.wasm', 'engine.mjs', 'sw.js', 'downloads.json'))):
        p.error('Build the web edition first.')
    target = a.site / 'downloads'
    target.mkdir(exist_ok=True)
    entries = {}
    for platform, binary in [('windows', 'ViperNode.exe'), ('macos', 'ViperNode.command')]:
        name = f'ViperNode-v1.4.1-{platform}.zip'
        src = a.packages / name
        if not src.is_file():
            continue
        with zipfile.ZipFile(src) as archive:
            if archive.testzip() or not {binary, 'START_HERE.txt', 'CREDITS.md'}.issubset(archive.namelist()):
                raise ValueError(f'Invalid native package: {src}')
        shutil.copy2(src, target / name)
        entries[platform] = name
    (a.site / 'downloads.json').write_text(json.dumps(entries) + '\n', encoding='utf-8')
    sw = a.site / 'sw.js'
    # Update the service worker version when download availability changes.
    digest = hashlib.sha256()
    for file in sorted(a.site.iterdir()):
        if file.is_file() and file.name != 'sw.js':
            digest.update(file.name.encode())
            digest.update(file.read_bytes())
    import re
    sw.write_text(re.sub('1\\.4\\.1-[0-9a-f]{16}', '1.4.1-' + digest.hexdigest()[:16], sw.read_text()), encoding='utf-8')
    print('Attached native downloads:', ', '.join(entries) or 'none')

if __name__ == '__main__':
    main()
