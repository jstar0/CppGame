"""Exercise the real Unix terminal backend without touching player saves."""
import fcntl
import os
from pathlib import Path
import select
import shutil
import struct
import subprocess
import sys
import tempfile
import termios
import time


def resize(fd, columns, rows):
    fcntl.ioctl(fd, termios.TIOCSWINSZ, struct.pack("HHHH", rows, columns, 0, 0))


def expect(fd, text):
    deadline = time.monotonic() + 8
    output = bytearray()
    while text.encode() not in output:
        if not select.select([fd], [], [], max(0, deadline - time.monotonic()))[0]:
            raise RuntimeError(f"Missing {text!r}, last bytes: {output[-200:]!r}")
        output.extend(os.read(fd, 8192))


def exercise(game, root):
    folder = root / "游戏 2"
    folder.mkdir()
    shutil.copy2(game, folder / "Game")
    shutil.copytree(game.parent / "data", folder / "data")
    master, slave = os.openpty()
    try:
        original = termios.tcgetattr(slave)
        resize(slave, 60, 20)
        with subprocess.Popen(["Game"], cwd=root, env=dict(os.environ, PATH=str(folder)),
                              stdin=slave, stdout=slave) as child:
            try:
                expect(master, "请将终端放大")
                resize(slave, 80, 24)
                expect(master, "新的旅程")
                os.write(master, b"\x1b[B\x1bOA\r")
                expect(master, "留名")
                os.write(master, "青山\x7f云\r".encode())
                expect(master, "青云  把手")
                os.write(master, b"\x03")
                expect(master, "\x1b[?1049l")
                if child.wait(timeout=5) != 0:
                    raise RuntimeError("Game exited with an error")
            finally:
                if child.poll() is None:
                    child.kill()
        if termios.tcgetattr(slave) != original:
            raise RuntimeError("Terminal settings were not restored")
    finally:
        os.close(master)
        os.close(slave)


with tempfile.TemporaryDirectory() as directory:
    exercise(Path(sys.argv[1]).resolve(), Path(directory))
