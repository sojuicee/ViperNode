#!/usr/bin/env python3
"""Check release metadata, attribution, favicon and offline asset references."""
from html.parser import HTMLParser
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]
WEB = ROOT / 'Web'


class Page(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links = []
        self.text = []

    def handle_starttag(self, tag, attrs):
        if tag in ('link', 'a'):
            self.links.append(dict(attrs))

    def handle_data(self, data):
        self.text.append(data)


class WebReleaseTests(unittest.TestCase):
    def test_metadata_and_attribution(self):
        version = re.search(
            r'project\(ViperNode VERSION ([\d.]+)',
            (ROOT / 'CMakeLists.txt').read_text(),
        ).group(1)
        page = Page()
        page.feed((WEB / 'index.html').read_text())
        self.assertIn(f'ViperNode v{version} · created by @joshoucreates_', page.text)
        self.assertIn(f'v{version}', page.text)
        self.assertTrue(any(
            link.get('href') == 'https://github.com/SmartBoy-BR/ConsoleSnake'
            for link in page.links
        ))
        self.assertIn(f'ViperNode-v{version}-${{key}}.zip', (WEB / 'install.mjs').read_text())
        self.assertIn(f'{version}-__BUILD_ID__', (WEB / 'sw.js').read_text())
        self.assertIn(f'ViperNode-v{version}-windows.zip', (ROOT / '.github/workflows/build.yml').read_text())

    def test_favicon_and_cache(self):
        page = Page()
        page.feed((WEB / 'index.html').read_text())
        self.assertTrue(any(
            link.get('rel') == 'icon' and link.get('href') == 'favicon.ico'
            for link in page.links
        ))
        icon = (WEB / 'favicon.ico').read_bytes()
        self.assertEqual(icon[:4], b'\x00\x00\x01\x00')
        self.assertIn('"./favicon.ico"', (WEB / 'sw.js').read_text())
        source = (WEB / 'sw.js').read_text()
        files = re.search(r'const FILES = \[(.*?)\]', source, re.S).group(1)
        for name in re.findall(r'"\./([^"\n]*)"', files):
            if name not in ('', 'engine.mjs', 'engine.wasm', 'CREDITS.md'):
                self.assertTrue((WEB / name).is_file(), name)


if __name__ == '__main__':
    unittest.main()
