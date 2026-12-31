"""原作地图与标题字的一次性转录，输出到 build 供比对，不会覆盖游戏素材。"""
import json
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
# 课程交接包保留 V1.0 目录，GitHub 仓库的一代代码则位于根目录的 src 下。
old = root.parent / "V1.0"
scene_file = old / "startscene.cpp"
if not scene_file.is_file():
    old = root.parent
    scene_file = old / "src/startscene.cpp"
if not scene_file.is_file() or not (old / "assets/maps").is_dir():
    raise SystemExit("需要一代的地图和标题源文件，请在完整仓库或课程工程目录中运行。")
out = root / "build"
out.mkdir(exist_ok=True)
layout = {}
for f in sorted((old / 'assets/maps').glob('*/*.mapdata')):
    n = int(f.name.split('-')[0])
    # 12 与 13 是广场、长生湖的旧演出副本。
    if n in (12, 13):
        continue
    cells = [['.'] * 25 for _ in range(23)]
    for line in f.read_text(encoding='gbk').splitlines():
        kind, name, *_ = line.split(',') + ['']
        if kind not in ('OL', 'WL', 'ML'):
            continue
        for a, b in re.findall(r'\((\d+),(\d+)\)', line):
            x, y = int(a) // 2, int(b)
            if x >= 25 or y >= 23:
                continue
            glyph = name or '界'
            if glyph == '柱' and ',red,' in line:
                glyph = '朱'
            cells[y][x] = glyph
    layout[n] = [''.join(row) for row in cells]
(out / 'v1-maps.json').write_text(json.dumps(layout, ensure_ascii=False, indent=2), encoding='utf-8')
art = [[' '] * 101 for _ in range(36)]
scene = scene_file.read_text(encoding='utf-8')
for name, symbol in [('groupedLOGO', '#'), ('groupedText_1', '*'), ('groupedText_2', '*')]:
    section = scene.split(name + ' = {', 1)[1].split('};', 1)[0]
    for pixels, x, y in re.findall(r'\{"( +)", (\d+), (\d+)\}', section):
        for col in range(int(x), min(101, int(x)+len(pixels))):
            art[int(y)][col] = symbol
(out / 'v1-logo.txt').write_text('\n'.join(''.join(r).rstrip() for r in art), encoding='utf-8')
