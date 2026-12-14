#!/usr/bin/env python3
"""Optional interactive integration test; requires Python 3 and POSIX PTYs."""
import fcntl
import os
import pty
import select
import signal
import struct
import subprocess
import sys
import termios
import time


def run(binary, signal_exit=False):
    master, slave = pty.openpty()
    fcntl.ioctl(slave, termios.TIOCSWINSZ, struct.pack('HHHH', 14, 80, 0, 0))
    original = termios.tcgetattr(slave)
    proc = subprocess.Popen([binary], stdin=slave, stdout=slave, stderr=slave)
    pending = b''

    def expect(marker, timeout=5):
        nonlocal pending
        deadline = time.monotonic() + timeout
        while marker not in pending:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise AssertionError(f'Missing {marker!r}: {pending[-800:]!r}')
            if select.select([master], [], [], remaining)[0]:
                pending += os.read(master, 65536)
        pending = pending.split(marker, 1)[1]

    try:
        expect(b'VIPERNODE v1.4.2')
        expect(b'Start game')
        expect(b'Based on ConsoleSnake by SmartBoy-BR')
        active = termios.tcgetattr(slave)
        assert not (active[3] & (termios.ICANON | termios.ECHO)), 'Game input mode not enabled'
        if signal_exit:
            proc.send_signal(signal.SIGINT)
        else:
            os.write(master, b'\r')
            expect(b'VIPERNODE')
            expect(b'Score 0 | Best 0 | Level 1')
            os.write(master, b'p')
            expect(b'PAUSED')
            time.sleep(0.35)
            os.write(master, b'r')
            expect(b'Score 0 | Best 0 | Level 1')
            # Head moves right once; test undo and resume.
            time.sleep(0.36)
            os.write(master, b'u')
            expect(b'Practice')
            expect(b'PAUSED')
            os.write(master, b'r')
            expect(b'Score 0 | Best 0 | Level 1')
            # Head moves right once; turn up off the center portal.
            time.sleep(0.36)
            os.write(master, b'\x1b[')
            time.sleep(0.02)
            os.write(master, b'A')
            expect(b'GAME OVER', 4)
            os.write(master, b'\r')
            expect(b'Start game')
            os.write(master, b's\r')
            expect(b'SESSION LEADERBOARD')
            expect(b'1. ')
            os.write(master, b'\r')
            expect(b'Start game')
            os.write(master, b's\r')
        # Drain PTY output before waiting: TCSAFLUSH can block until the
        # terminal reader consumes pending output (notably on macOS).
        expect(b'\x1b[?1049l')
        assert proc.wait(timeout=4) == 0
        restored = termios.tcgetattr(slave)
        names = ('iflag', 'oflag', 'cflag', 'lflag', 'ispeed', 'ospeed', 'cc')
        differences = [
            f'{name}: {before!r} -> {after!r}'
            for name, before, after in zip(names, original, restored)
            if before != after
        ]
        assert not differences, 'Terminal mode not restored: ' + '; '.join(differences)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
        os.close(master)
        os.close(slave)


if __name__ == '__main__':
    binary = sys.argv[1] if len(sys.argv) > 1 else './build/ViperNode'
    run(binary)
    run(binary, signal_exit=True)
    print('Interactive menu, movement, pause, undo, restart, game over, leaderboard, quit, signal and terminal restoration passed.')
