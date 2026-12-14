#!/usr/bin/env python3
"""Test the compiled WebAssembly app in Chromium with Playwright."""
import argparse
import functools
import http.server
from pathlib import Path
import threading
from playwright.sync_api import sync_playwright, expect
ROOT = Path(__file__).resolve().parents[1]


def assert_no_horizontal_overflow(page):
    dimensions = page.evaluate("""() => {
        const root = document.documentElement;
        const arena = document.querySelector('.arena').getBoundingClientRect();
        const panel = document.querySelector('.game-panel').getBoundingClientRect();
        return {
            scrollWidth: root.scrollWidth,
            clientWidth: root.clientWidth,
            innerWidth: window.innerWidth,
            arenaWidth: arena.width,
            panelWidth: panel.width,
            arenaRight: arena.right,
            panelRight: panel.right
        };
    }""")
    viewport_width = page.viewport_size['width']
    # Mobile browsers can enlarge innerWidth to fit overflowing content.
    # Compare against the actual configured viewport, not the enlarged width.
    assert dimensions['scrollWidth'] <= min(viewport_width, dimensions['clientWidth']), (
        f'Horizontal overflow at {viewport_width}px: {dimensions}'
    )
    assert dimensions['arenaRight'] <= dimensions['panelRight'], (
        f'Game arena exceeds its panel at {viewport_width}px: {dimensions}'
    )


def test(directory, chromium, screenshots, webkit=False):

    class Handler(http.server.SimpleHTTPRequestHandler):
        extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, '.mjs': 'text/javascript', '.wasm': 'application/wasm'}

        def log_message(self, *_):
            pass
    server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(Handler, directory=str(directory)))
    thread = threading.Thread(target=server.serve_forever, daemon=True)
    thread.start()
    url = f'http://127.0.0.1:{server.server_port}/'
    try:
        with sync_playwright() as pw:
            browser = pw.chromium.launch(executable_path=chromium, args=['--no-sandbox'])
            page = browser.new_page(viewport={'width': 1440, 'height': 1000}, device_scale_factor=1)
            errors = []
            page.on('pageerror', lambda error: errors.append(str(error)))
            page.goto(url)
            expect(page.locator('#overlay-title')).to_have_text('Ready to play?', timeout=15000)
            expect(page.locator('#engine-status')).to_contain_text('ready')
            if screenshots:
                screenshots.mkdir(parents=True, exist_ok=True)
                page.screenshot(path=str(screenshots / 'desktop.png'), full_page=True)
            page.locator('#overlay-primary').click()
            expect(page.locator('#overlay')).to_be_hidden()
            expect(page.locator('#undo-count')).not_to_have_text('0', timeout=4000)
            page.keyboard.press('p')
            expect(page.locator('#overlay-title')).to_have_text('Paused')
            page.keyboard.press('u')
            expect(page.locator('#mode')).to_have_text('Practice round')
            page.locator('#overlay-primary').click()
            expect(page.locator('#overlay')).to_be_hidden()
            page.keyboard.press('r')
            expect(page.locator('#mode')).to_have_text('Ranked round')
            expect(page.locator('#undo-count')).not_to_have_text('0', timeout=4000)
            page.keyboard.press('ArrowUp')
            expect(page.locator('#overlay-title')).to_have_text('Game over', timeout=7000)
            page.locator('#finish').click()
            expect(page.locator('#leaderboard li')).to_have_count(1)
            expect(page.locator('#undo')).to_be_disabled()
            page.locator('#overlay-primary').click()
            expect(page.locator('#overlay')).to_be_hidden()
            page.keyboard.press('p')
            expect(page.locator('#overlay-title')).to_have_text('Paused')
            assert not errors, errors
            page.locator('#theme').select_option('midnight')
            expect(page.locator('html')).to_have_attribute('data-theme', 'midnight')
            page.locator('#auto').click()
            expect(page.locator('#mode')).to_have_text('Practice round')
            expect(page.locator('#auto')).to_have_attribute('aria-pressed', 'true')
            page.reload()
            expect(page.locator('#overlay-title')).to_have_text('Ready to play?', timeout=15000)
            expect(page.locator('#leaderboard li')).to_have_count(1)
            expect(page.locator('#theme')).to_have_value('midnight')
            expect(page.locator('#offline-status')).to_contain_text('cached', timeout=20000)
            page.context.set_offline(True)
            page.reload()
            expect(page.locator('#overlay-title')).to_have_text('Ready to play?', timeout=15000)
            page.context.set_offline(False)
            assert not errors, errors
            page.close()
            mobile = browser.new_page(viewport={'width': 390, 'height': 844}, device_scale_factor=1, has_touch=True, is_mobile=True)
            mobile.goto(url)
            expect(mobile.locator('#overlay-title')).to_have_text('Ready to play?', timeout=15000)
            assert_no_horizontal_overflow(mobile)
            mobile.set_viewport_size({'width': 320, 'height': 700})
            assert_no_horizontal_overflow(mobile)
            mobile.set_viewport_size({'width': 390, 'height': 844})
            assert_no_horizontal_overflow(mobile)
            if screenshots:
                mobile.screenshot(path=str(screenshots / 'mobile.png'), full_page=True)
            mobile.locator('#overlay-primary').tap()
            expect(mobile.locator('#overlay')).to_be_hidden()
            expect(mobile.locator('[data-dir="0"]')).to_be_visible()
            mobile.locator('[data-dir="0"]').tap()
            expect(mobile.locator('#undo-count')).not_to_have_text('0', timeout=4000)
            mobile.locator('#pause').tap()
            expect(mobile.locator('#overlay-title')).to_have_text('Paused')
            assert_no_horizontal_overflow(mobile)
            mobile.close()
            browser.close()
            if webkit:
                safari = pw.webkit.launch()
                phone = safari.new_page(**pw.devices['iPhone 13'])
                phone.goto(url)
                expect(phone.locator('#overlay-title')).to_have_text('Ready to play?', timeout=20000)
                assert_no_horizontal_overflow(phone)
                phone.locator('#overlay-primary').tap()
                phone.locator('[data-dir="0"]').tap()
                phone.locator('#pause').tap()
                expect(phone.locator('#overlay-title')).to_have_text('Paused')
                assert_no_horizontal_overflow(phone)
                safari.close()
    finally:
        server.shutdown()
        server.server_close()
        thread.join()
    print('Desktop/mobile browser controls, pause, undo, ranked completion, leaderboard and responsive layout passed.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--directory', type=Path, default=ROOT / 'build-web')
    parser.add_argument('--chromium', default=None)
    parser.add_argument('--screenshots', type=Path)
    parser.add_argument('--webkit', action='store_true')
    args = parser.parse_args()
    if not (args.directory / 'engine.wasm').is_file():
        parser.error('Build the WebAssembly engine first.')
    test(args.directory, args.chromium, args.screenshots, args.webkit)

if __name__ == '__main__':
    main()
