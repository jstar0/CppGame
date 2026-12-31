"""从演出稿导出第三章。此脚本只生成本地文稿，不访问 Notion。"""
from pathlib import Path
import json
import re

base = Path(__file__).resolve().parents[1]
story = (base / "data/story-3.txt").read_text(encoding="utf-8")
parts = re.split(r"^\[(\w+)]\s*$", story, flags=re.M)
scenes = {key: body.strip().replace("|", "\n").splitlines()
          for key, body in zip(parts[1::2], parts[2::2])}
foes = {a["id"]: a for a in json.loads((base / "data/enemies.json").read_text(encoding="utf-8"))}
lines = []
used = set()


def say(key, lead=""):
    if lead:
        lines.append(lead)
    used.add(key)
    for s in scenes[key]:
        if s:
            lines.append(s.replace("{灵根}", "（玩家灵根）").replace("{名}", "（玩家姓名）"))


def battle(key, foe, name, ending):
    lines.extend([name, "开战："])
    say(key)
    say(ending, "结束：" + foes[foe]["loss"] + "/")


scenes["frost"][0] = "**第三章 春风不度**"
say("frost")
say("pleaLetter", "（若第二章选择为白龙求情）")
say("chargeLetter", "（若第二章选择细数白龙的罪行）")
say("wharf", "（抵达北津渡）")
say("wallNote", "（调查渡口的缆绳）")
lines.extend(["小怪：", "雪魈", "寒鸦", "巡河纸人"])
say("pharmacy", "NPC：回春堂的温小满")
say("stock")
lines.append("精英怪：")
battle("abacus", "counter", "报数仙官（大算盘）", "abacusWin")
battle("turtle", "turtle", "负碑老鼋（支线）", "turtleWin")
say("gong", "支线：寻回铜锣")
say("oldRecord", "（若已取得铜锣与旧闸拓片）")
lines.extend(["boss：", "守闸人沈停舟", "开战："])
say("keeper")
say("breach", "结束：" + foes["keeper"]["loss"] + "/")
say("altBreach", "（若已取得铜锣与旧闸拓片）")
lines.append("借出灵根，请沈停舟封江/温小满开故道，十八条新船引洪（需完成两条支线）")
say("bait", "（选择借出灵根）")
say("plain", "（废灵根）")
say("empty", "（空灵根）")
say("bright", "（其余灵根）")
say("baitFight")
say("gate", "（选择打开故道）")
say("signalGood")
lines.append("趁水势未涨，自己马上敲锣/等最后过关的温大有亲自来敲")
say("signalBad", "（自己敲锣）")
say("signalRight", "（等温大有）")
say("channelFight")
lines.extend(["（boss进入二阶段，凌潮冰蛟）", "结束：" + foes["flood"]["loss"] + "/"])
say("farewell", "（借出灵根）")
say("return", "（打开故道）")
say("lossCount")
say("soup", "战斗结束，回到回春堂：")
say("guest", "（若打开故道）")
say("absent", "（若借出灵根）")
say("letter", "（临行前）")
say("after")
lines.append("按E键继续")
assert set(scenes) - used == {"trial", "ascended"}, "还有未编入文稿的演出"
out = base / "docs/第三章 春风不度.md"
out.write_text("\n\n".join(lines) + "\n", encoding="utf-8")
print(f"{len(lines)} blocks / {sum(len(x) for x in lines)} characters")
