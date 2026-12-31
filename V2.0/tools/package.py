"""制作自包含的 Windows 发行包。用白名单，排除构建目录、所有个人存档和编辑草稿。"""
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile, ZIP_DEFLATED
import subprocess

root = Path(__file__).resolve().parents[1]
release = root.parent / "九州仙途-V2.0-TUI.zip"
staged = release.with_suffix(".zip.tmp")
payload = [root / name for name in ("Game.exe", "README.md", "build.cmd", "CMakeLists.txt", ".gitignore",
                                  "docs/封面预览.png", "docs/战斗预览.png", "docs/战斗预览-小窗口.png",
                                  "docs/斗法小像.png", "docs/沈停舟-三档形象.png")]
for folder, suffixes in {
    "data": {".json", ".txt"},
    "docs": {".md"},
    "src": {".hpp", ".cpp"},
    "tests": {".hpp", ".cpp", ".md"},
    "tools": {".py"},
    "vendor": {".hpp", ".txt"},
}.items():
    payload.extend(sorted(p for p in (root / folder).iterdir() if p.is_file() and p.suffix in suffixes))
with ZipFile(staged, "w", ZIP_DEFLATED, compresslevel=9) as archive:
    for path in payload:
        if path.is_symlink():
            raise RuntimeError(path)
        archive.write(path, "V2.0/" + path.relative_to(root).as_posix())

with TemporaryDirectory(prefix="九州仙途 发行检查 ") as tmp, ZipFile(staged) as archive:
    assert not archive.testzip()
    assert len(set(archive.namelist())) == len(payload)
    archive.extractall(tmp)
    game = Path(tmp) / "V2.0" / "Game.exe"
    for path in payload:
        assert path.read_bytes() == (game.parent / path.relative_to(root)).read_bytes()
    for args, expected in [
        (["--check"], "数据检查通过"), (["--preview", "map"], "西舍"),
        (["--preview", "title", "medium", "color"], "新的旅程"),
        (["--preview", "3", "small"], "北津渡"), (["--preview", "battle"], "牢门"),
        (["--preview", "battle", "white", "medium"], "白龙"),
        (["--preview", "battle", "keeper", "small", "color"], "万千冰剑"),
        (["--preview", "story"], "春风不度"),
    ]:
        result = subprocess.run([str(game), *args], cwd=tmp, capture_output=True, check=True, timeout=20)
        text = result.stdout.decode("utf-8")
        if expected not in text:
            raise RuntimeError(text[:300])
    assert not (game.parent / "save").exists()
staged.replace(release)
print(f"OK V2.0 TUI, {len(payload)} files, {release.stat().st_size} bytes")
