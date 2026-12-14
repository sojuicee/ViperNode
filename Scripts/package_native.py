#!/usr/bin/env python3
"""Package a tested native console executable. No download is advertised without a ZIP."""
import argparse
from pathlib import Path
import zipfile
ROOT = Path(__file__).resolve().parents[1]
VERSION = '1.4.2'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('platform', choices=['windows', 'macos'])
    p.add_argument('executable', type=Path)
    p.add_argument('--out', type=Path, default=ROOT / 'native-packages')
    a = p.parse_args()
    if not a.executable.is_file():
        p.error('Native executable not found.')
    with a.executable.open('rb') as stream:
        magic = stream.read(4)
    if a.platform == 'windows' and (not magic.startswith(b'MZ')):
        p.error('Expected a Windows PE executable.')
    if a.platform == 'macos' and magic not in (b'\xca\xfe\xba\xbe', b'\xca\xfe\xba\xbf'):
        p.error('Expected a macOS universal Mach-O executable.')
    a.out.mkdir(parents=True, exist_ok=True)
    dest = a.out / f'ViperNode-v{VERSION}-{a.platform}.zip'
    with zipfile.ZipFile(dest, 'w', zipfile.ZIP_DEFLATED) as archive:
        if a.platform == 'windows':
            archive.write(a.executable, 'ViperNode.exe')
            text = 'Extract the ZIP and double-click ViperNode.exe. Windows 10/11 x64. No compiler required. This is an unsigned console build.\n'
        else:
            binary = zipfile.ZipInfo('ViperNode.command')
            binary.create_system = 3
            binary.external_attr = 33261 << 16
            binary.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(binary, a.executable.read_bytes())
            text = 'Extract the ZIP and open ViperNode.command in Terminal. Universal Intel/Apple Silicon console build. No compiler required. Unsigned and unnotarized. macOS may block execution; obtain a signed/notarized release for general distribution.\n'
        archive.writestr('START_HERE.txt', text + 'Controls: WASD/arrows, P pause, U undo, R restart, Q quit. See CREDITS.md.\n')
        archive.write(ROOT / 'CREDITS.md', 'CREDITS.md')
    print(dest)

if __name__ == '__main__':
    main()
