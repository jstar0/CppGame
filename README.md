# 九州仙途

《2024 年夏·程序设计基础实践》21 组的修仙 MUD 与卡牌游戏。你是小错峰唯一的关门弟子，带着一张请帖下山，在汉字地图里寻路、问话、学功法。斗法时看对手的下一招，再决定是多打一张牌，还是留灵力护身。

**[下载 v2.0 Windows x64 完整包](https://github.com/jstar0/CppGame/releases/download/v2.0/Jiuzhou-v2.0-Windows-x64.zip)**　·　[发行说明](https://github.com/jstar0/CppGame/releases/tag/v2.0)　·　[游戏手册](V2.0/README.md)

Windows 完整解压，进入 `V2.0`，双击 `Game.exe`。请把 `data` 和程序放在一起。新版无需管理员权限，存档写在 `save` 中。终端至少需要 80 列 × 24 行，推荐 101 列 × 42 行。

在 **macOS 和 Linux** 上，按下方的[构建步骤](#从源码构建)编译，在终端运行 `./build/V2.0/Game`。

![沈停舟在上方出剑，玩家在下方选择土阵壁](V2.0/docs/战斗预览-小窗口.png)

## 从哪里开始

- **初次游玩**　标题按 `1` 开始，输入姓名并验灵。按 `G` 找主线，按 `M` 找木人练牌，按 `H` 查操作。也可以按 `/` 输入 `看`、`去 师父` 或 `出 铸铁`。
- **直接玩第三章《春风不度》**　标题按两次 `3`，选择白龙案的证词，取名后用 `A / D` 换灵根。试章与正篇分别存档。
- **导入一代进度**　把旧版的 `save.data` 复制到 `V2.0/save/legacy.data`，在标题按 `4`。一代没有完整任务记录，导入时会根据落点推断进度。请保留原存档。
- **调整场景**　标题按 `5` 打开终端编辑器，按 `B` 选择地图组件，按 `P` 换战斗形象。回车绑定，按 `Q` 校验并保存。

二代包含序章和三章主线、31 间房、65 张可收集功法、13 种灵根与 32 名对手。金系叠攻势，土系叠守势。牌框底边列出灵根加成，绿色数字已经算入加成。

| 想了解的内容 | 入口 |
| --- | --- |
| 灵根、境界和构筑 | [小错峰弟子手册](V2.0/docs/小错峰弟子手册.md) · [功法图鉴](V2.0/docs/功法图鉴.md) |
| 战斗画面与人物 | [白龙战](V2.0/docs/战斗预览.png) · [斗法小像](V2.0/docs/斗法小像.png) |
| 完整剧情与分支，含剧透 | [第三章独立文稿](V2.0/docs/第三章%20春风不度.md) · [行路图与分支](V2.0/docs/行路图与分支.md) |
| 地图、人物绑定和构建 | [场景编辑与构建](V2.0/docs/场景编辑与构建.md) |

## 从源码构建

### macOS 和 Linux

使用 CMake 3.16 以上和支持 C++17 的编译器。macOS 可使用 Xcode Command Line Tools 和 Homebrew 的 `cmake`。Debian / Ubuntu 可安装 `build-essential cmake python3`。Python 3 仅用于终端交互测试。进入仓库根目录运行以下命令。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
(cd build && ctest --output-on-failure)
./build/V2.0/Game
```

程序从自身所在目录读取 `data`、写入 `save`。需要移动游戏时请一起复制。运行 `./build/V2.0/Game --preview battle small` 可以在非交互环境查看战斗画面。

### Windows

Windows 下使用 C++17。装有 MinGW-w64 g++ 时，可以直接运行 [V2.0/build.cmd](V2.0/build.cmd)，通过测试后会在 `V2.0` 内生成 `Game.exe`。也可以从仓库根目录构建二代。

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG"
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
.\build\V2.0\Game.exe
```

### 自动构建

[GitHub Actions](https://github.com/jstar0/CppGame/actions/workflows/cmake-single-platform.yml)在 Windows、macOS 和 Ubuntu 上构建并测试二代。Windows 下载包名为 `game-build`。macOS 和 Linux 请按系统和架构选择 `game-系统-架构`，解压下载包后运行 `tar -xzf Jiuzhou.tar.gz`，再执行 `./Jiuzhou/Game`。

## 课程原版

一代的 `src`、`include` 和 `assets` 保留在仓库根目录。可下载 [v1.0](https://github.com/jstar0/CppGame/releases/tag/v1.0)，或配置 CMake 时指定 `-DCPPGAME_LEGACY=ON` 并使用单独的构建目录。一代程序使用 `assets`。非 CMake 版本见 [non-cmake 分支](https://github.com/jstar0/CppGame/tree/non-cmake)。

欢迎提交问题和拉取请求。原作由《2024 年夏·程序设计基础实践》21 组版权所有，请勿抄袭或滥用。二代使用的第三方 JSON 库附有 [MIT 许可](V2.0/vendor/json.LICENSE.txt)。
