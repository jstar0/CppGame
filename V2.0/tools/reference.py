"""依据静态地图、事件绑定、商店和卡牌表导出两本随游戏发布的查阅手册。"""
from collections import Counter, defaultdict
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def load(name):
    return json.loads((ROOT / "data" / f"{name}.json").read_text(encoding="utf-8"))


def write(name, lines):
    destination = ROOT / "docs" / (name + ".md")
    destination.write_text("\n".join(lines).rstrip("\n") + "\n", encoding="utf-8")


deck = load("cards")
rooms = {r["id"]: r for r in load("maps")}
bindings = {int(k): v for k, v in load("bindings").items()}
events = {e["id"]: e for e in load("events")}
loc = {eid: rid for rid, row in bindings.items() for _, _, eid in row}
assert set(loc) == set(events)
sources = defaultdict(list)
stock = defaultdict(list)
for cid, count in Counter(deck["starter"]).items():
    sources[cid].append(f"初始 ×{count}")
for key, e in events.items():
    name = rooms[loc[key]]["name"]
    for step in e["steps"]:
        for cid in step.get("give", {}).get("cards", []):
            why = {"plea": "求情", "charge": "陈罪"}.get(step.get("if"))
            sources[cid].append(f"{name}·{e['label']}" + (f"（{why}）" if why else ""))
        for cid in step.get("draft", []):
            sources[cid].append(f"{name}·{e['label']}择牌")
        for cid, price, count in step.get("shop", []):
            if key == "afterShop":
                stock[cid] = [price, count]
            elif cid >= 0:
                sources[cid].append(f"{e['label']} {price}石")
lines = ["# 九州功法图鉴", "",
         "下表按稳定牌号排列。费用和效果为基础数值，牌面会再计入灵根、攻势、体力、环境及相生。双属性的第一个字是主属性。",
         "", "金系叠攻势，二品金灵根把本次获得的攻势翻倍，一品变为三倍。土系叠守势，二品土灵根在本次获得的守势上加 5，一品加 10。兼修功法按对应属性分别加成。牌框底边的青字标出灵根加成，绿色数字已算入这份加成。",
         "", "入手处按默认地图列出。前三章结束后，北津书坊另售全部功法，每种三本。实际回复和抽牌还会受到体力、手牌与牌堆上限约束。",
         "", "星数对应牌框颜色。一星白，二星青，三星紫，四星金。混乱为战斗中临时掺入的杂念，不列入可收集功法。", ""]
cards = [c for c in deck["cards"] if c["id"] != 99]
assert {c["id"] for c in cards} == set(range(65))
for a, b, title in [(0, 29, "旧传功法"), (30, 39, "补录与入门功法"), (40, 48, "东海卷"), (49, 64, "北津卷")]:
    lines.extend([f"## {title}", "", "| 号 | 功法 | 属性 | 费 | 星 | 练法 | 基础效果 | 三章内的入手处 | 书坊价 |",
                  "| ---: | --- | --- | ---: | ---: | --- | --- | --- | ---: |"])
    for c in cards:
        idx = c["id"]
        if not a <= idx <= b:
            continue
        assert idx in stock and stock[idx][1] == 3
        source = "、".join(dict.fromkeys(sources[idx])) or "仅书坊"
        lines.append(f"| {idx} | {c['name']} | {c['element']} | {c['cost']} | {c['rarity']} | {c['style']} | "
                     f"{c['desc']} | {source} | {stock[idx][0]} |")
    lines.append("")
write("功法图鉴", lines)

lines = ["# 行路图与分支", "", "**含三章剧透。** 首次游玩时可先用 G 推进主线，或按 M 挑一个感兴趣的去处。以下方位按默认布局列出。地图上北下南、左西右东。符号“—”表示这一边没有出口。", "",
         "主线寻路会自动经过普通房间和常驻楼梯，到剧情、战斗或选择时停下。手动找路时，碰到人或物就会交互。门外地形不通时，沿边缘换个位置试试。", ""]
headings = ["序章  小错峰", "第一章  太平盛世", "第二章  大洋迷踪", "第三章  春风不度"]
notes = [
    ["去木人那里可先听师父讲相生，打一场没有惩罚的练习。找师父领请帖便会离开小错峰。"],
    ["广场找年轻修士，离开接待室前先打破牢门。由长生湖往西，穿过西舍一层往北进藏经阁，上楼打夜磨子。拿到腰牌后回广场向西进主殿，战胜浊浪居士，找“东行”离开。",
     "支线里，牢房铁门后的修士会送烈焰连弹。藏经阁二楼的宝箱要等夜磨子离开才能开。广场往东可以购物或免费调息。",
     "两栋宿舍的楼梯通往各自二层，藏经阁有独立的上楼口。选 M 找二楼目标时会自动经过正确的楼梯。"],
    ["滨海商港找话事人，再登仙舟。请夏思瑾解毒，去甲板查看风浪。水宫外的虾兵、水牢的蟹将各有半面鳞符。取得两半后可进入龙宫内殿。",
     "海底向西去珊瑚市找泉眼调息，向东可到沉船找药包。漏拿药包不会卡住主线。珊瑚市和流灯窟各有两场可选的精英战。",
     "白龙分两场，第二场重新洗牌并清空攻势。战后张长老问话时自动留下“白龙案证词”存档。求情会在下一章获得断流，陈述罪行则获得绞索。回到仙舟后找“北行”。"],
    ["北津渡找船夫，往西把药送到回春堂。喝过姜汤再去钟楼找报数仙官，取得铜销。验灵台往北经闭春关到闸心。闭春关的火盆可以调息。",
     "第一条路可以直接见沈停舟。借出灵根时，冰蛟一战暂时失去先天功法加成，五行相生仍然可用。战后归还灵根。",
     "第二条路要先在钟楼找烙饼摊取铜锣，再去故道找负碑老鼋取拓片，两件事次序可换。即使已打完沈停舟，仍可在第一次抉择按 B 回头补齐，再回来接着选。",
     "打开故道时，拓片上写着第三声锣应交给谁。时机正确可多得两回合余温，提前敲锣仍能继续。闸心的选择前会自动留下“闭春关抉择”存档。",
     "冰蛟过后，前往北津初晴的回春堂看尾声。按回车回到地图，可以去药庐调息、书坊补牌、问道台迎战心魔。"],
]
for chapter in range(4):
    lines.extend(["## " + headings[chapter], ""])
    for text in notes[chapter]:
        lines.extend([text, ""])
    lines.extend(["| 房间 | 北 | 南 | 西 | 东 | 交互点 |", "| --- | --- | --- | --- | --- | --- |"])
    for rid, r in rooms.items():
        if r["chapter"] != chapter:
            continue
        ways = [rooms[n]["name"] if n >= 0 else "—" for n in r["exits"]]
        labels = [events[key]["label"] for _, _, key in bindings[rid]]
        cells = [r["name"], *ways, "、".join(labels) or "—"]
        lines.append("| " + " | ".join(cells) + " |")
    lines.append("")
write("行路图与分支", lines)
print(f"{len(cards)} cards, {len(rooms)} rooms, {len(loc)} components")
