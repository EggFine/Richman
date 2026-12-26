# 大富翁 Richman 8.1

[![Windows 构建](https://github.com/EggFine/Richman/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/EggFine/Richman/actions/workflows/desktop.yml)
[![最新版本](https://img.shields.io/github/v/release/EggFine/Richman)](https://github.com/EggFine/Richman/releases/latest)
[English](README.en.md)

和朋友在同一局域网里买地、收租、炒股，或独自挑战 AI。Windows 桌面版用 [bEngine](https://github.com/EggFine/bEngine) 绘制 3D 骰子和棋子，支持 2 至 8 个席位、3 张地图和 2 种赛制。

**[下载 Windows x64 版](https://github.com/EggFine/Richman/releases/latest/download/Richman-win64.zip)**

[版本说明与 SHA-256 校验文件](https://github.com/EggFine/Richman/releases/latest) | [在线游玩 v5 网页遗产版](https://eggfine.github.io/Richman/) | [遗产版源码](Web/)

![主菜单](Docs/Menu.png)

## 开始游戏

解压 Windows x64 版后运行 `Richman.exe`，请保留同级的 `Assets` 文件夹。主菜单可以开始单人游戏、加入局域网、查看玩法或调整设置。有未结束的单机存档时，「继续游戏」会显示当前地图和天数。单机对局中按 Esc 可以暂停并返回主菜单。

## v5 网页遗产版

[直接打开网页](https://eggfine.github.io/Richman/)即可继续游玩原来的 React 版本。源码、锁文件和运行说明保存在 [Web/](Web/README_CHS.md)。网页沿用浏览器本地存档，和桌面版的单机存档互相独立。GitHub Pages 单独部署遗产版。

## 音乐与音效

主菜单、经典环线、神州高铁和海岛假日各有一首原创循环曲。切换场景时配乐淡入淡出，30 个音效分别提示操作、交易、掷骰、移动、特殊格与胜负。游戏设置里可分别调整「背景音乐」和「操作与事件」音量，按 **M** 切换总静音。详见[曲目与音效清单](Docs/Audio.md)。

## 回合节奏

按 F、点击棋盘右上角的速度按钮，或在游戏设置里切换节奏。默认是「舒缓」。每次换人都会展示行动者的名字、头像和当前位置。AI 处理股票和房产后，先显示资金变化，再掷骰。点击对局记录可查看逐笔交易。

| 节奏 | 行为 |
| --- | --- |
| 舒缓 | 换人后 AI 先亮相 2.15 秒。掷骰用时 1.55 秒，点数与目的地显示 1.85 秒，再以每格 0.34 秒移动。抵达后另停 1.15 秒。AI 考虑购置 2.35 秒，结算显示 2.55 秒。 |
| 常规 | 以舒缓模式的 1.5 倍速度播放 |
| 快速 | 以舒缓模式的 2.7 倍速度播放 |
| 单步 | 自动播放掷骰和走格动画。亮相、交易、骰点、抵达、AI 购置和结算会等到按空格或点击「下一步」才继续。 |

在自动播放模式也可按空格跳过当前等待。联机对局由房主切换节奏和推进单步，其他玩家仍需自己决定是否买地、升级或交易。

![骰点与目的地](Docs/Turn.png)

## 地图和赛制

| 地图 | 格数 | 玩法 |
| --- | ---: | --- |
| 经典环线 | 28 | 经典城市、地产、卡牌和特殊格 |
| 神州高铁 | 40 | 快线连接对站，银行按现金发放利息，保险可以抵租 |
| 海岛假日 | 36 | 沿海城市和岛屿，快线、加速格、路桥费和聚宝盆 |

**经典赛**中，玩家破产会出局，房产回到市场，最后留下的一名玩家获胜。**限时赛**最多进行 30 天。到期按现金、股票市值和房产出售净额之和排名，同分时席位靠前者优先。只剩一人会提前结算。点击玩家区或按 Tab 可查看排行。

## 局域网

1. 所有玩家运行相同的 8 版程序。房主按 N，选地图、总席位数和赛制，点击「创建局域网房间」。总席位包含房主。八人联机时选 8。
2. 其他玩家按 N，输入房主的局域网 IPv4 地址，按 Enter 或点击「加入房间」。多网卡机器请使用与客机在同一网络的地址。
3. 至少两名真人连接后，房主可开始。等希望参与的朋友全部加入再开局，剩余席位由 AI 补齐。开局后不接受新连接。
4. 房主负责掷骰、计时、结算和同步，只有轮到的玩家能操作。语言、音效分别设置，房主控制全局节奏。联机时打开菜单不会暂停房主的计时。
5. 按 N 可以离开房间。客机离开或超时后，由 AI 接管该席位，本局不能重连。房主退出则联机对局结束，所有人返回各自的单机进度。

使用 TCP 28463 直连。没有公网匹配、账号验证或链路加密，适合在可信局域网使用。若加入失败，检查 IPv4、版本、房间余量和主机的专用网络防火墙设置。游戏不修改防火墙。

<table>
  <tr>
    <td width="50%"><img src="Docs/Tour.png" alt="神州高铁八人棋盘"><br><sub>神州高铁，八人限时赛</sub></td>
    <td width="50%"><img src="Docs/Islands.png" alt="海岛假日六人棋盘"><br><sub>海岛假日，六人经典赛</sub></td>
  </tr>
</table>

## 快捷键与规则

| 操作 | 按键 |
| --- | --- |
| 地图与联机 / 资产排行 | N / Tab |
| 掷骰、继续、买地、升级、确认卡牌 | 空格或 Enter |
| 放弃买地或升级 / 使用出狱卡 | P / K |
| 股票 / 资产 / 彩票 | S / A / L |
| 对局记录 / 翻页 | H / 左右方向键或滚轮 |
| 切换语言 / 总静音 / 回合节奏 | G / M / F |
| 设置、返回 / 全屏 | Esc / F11 或 Alt + Enter |
| 按当前配置重开单机对局，需确认 | R |

- 每人初始 $15,000，经过起点发 $2,000。点任意格查看规则或旋转中的建筑模型。无主城市显示地价，有主城市显示租金。再次停在自己的城市可以按原价升级，每次租金变为三倍，最高五级。
- 抵押可得地价的 50%，期间免租，赎回需 60%。出售按地价与升级投入之和的 80% 结算，已抵押的房产会扣除赎回费。欠款时可卖股、抵押或卖房。
- 每天刷新 12 只股票的报价。双人经典环线的经典赛沿用原版日历，在一号位完成回合后换日。其余对局在所有在局玩家完成一轮后换日。
- 彩票每注 $300，从 1 至 10 选三个不同号码，每七天开奖。中一个返 $300，两个得 $1,500，三个赢得奖池。
- 命运与机会卡各 18 张。收付款卡对其余在局玩家逐一生效。探监不受罚，被捕暂停两回合，出狱卡可提前离开。免费停车休息一回合。
- 快线直达对站，越过起点仍发工资。加速再走三格。保险自动抵消一次租金，可以累积。银行利息为现金的 10%，最低 $300，最高 $2,000。路桥费 $600 进入公共奖池，停在聚宝盆领走累计费用和 $500。

单机进度自动保存到 `%APPDATA%\bEngine\Richman\game.sav`，兼容前两版的桌面存档，旧版的速度选项迁移时默认使用舒缓。设置保存在同目录的 `settings.txt`。行走途中退出可能重播移动，骰子结果保留。联机不覆盖单机存档。使用 `Richman.exe --guest` 可临时开局，跳过存档读写。

## 构建与测试

需要 C++23、Windows SDK、CMake 3.28 或更新版、Ninja 和 Git。已配置 MSVC x64 的终端可直接运行 `Run.cmd` 或 `Run.cmd debug`。首次配置会下载缺失的依赖。

CMake 默认从 GitHub 直接获取 [bEngine `f4f76ad`](https://github.com/EggFine/bEngine/commit/f4f76ade282d810a31fb0d6a68ba34e94970d9cf)。若要联调本地引擎，配置时传入 `-DBENGINE_ROOT=D:/path/to/bEngine`。传入 `-DBENGINE_ROOT=` 可恢复默认依赖。

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --install out/build/release --prefix out/Richman-win64
.\out\Richman-win64\Richman.exe
```

- [Models.cpp](Source/Models.cpp) 用 `be::Mesh` 建模。[Table.cpp](Source/Table.cpp) 和 [Effects.cpp](Source/Effects.cpp) 组合 2D 画布、3D 模型、过渡和粒子。启用 `BENGINE_MIXED`，用 `Renderer2D::render3D` 渲染小型网格视图。使用 CPU 深度缓冲，静止模型缓存为图层，旋转的骰子、卡牌和建筑按姿态更新，无需 Vulkan SDK。
- [Catalog.hpp](Source/Catalog.hpp) 定义地图、股票和卡牌。[Game.cpp](Source/Game.cpp) 管理规则和 AI，[Save.cpp](Source/Save.cpp) 负责存档。[Lan.cpp](Source/Lan.cpp) 负责 TCP 房间、操作校验和状态同步。
- [Tests](Tests/) 包含规则、八端回环联机、音频循环与混音、界面交互和启动测试。`out\build\release\bin\TableTests.exe out/shots` 导出实机截图。末尾加 `--small` 检查缩放，或运行 `TableTests.exe out/reel --reel` 导出 30 fps 演示帧。
- [Menu.cpp](Source/Menu.cpp) 负责主菜单和续局入口，[Turn.cpp](Source/Turn.cpp) 展示当前行动者、移动路径和回合结果。

## 发布

[桌面版工作流](.github/workflows/desktop.yml) 在 Windows x64 上编译并运行 CTest，随后打包、解压并启动游戏。推送与 CMake 版本一致的 `vX.Y.Z` 标签后，工作流会校验 ZIP 并发布 GitHub Release。各版本的说明位于 [Docs/Releases](Docs/Releases/)。

## 素材与许可

主菜单和棋盘海滨插画由内置 imagegen 工具生成，[美术记录](Tools/Art.md) 保留了提示词。角色、建筑、骰子、列车和海岛为代码生成的三维网格。配乐与音效由 OpenAI Sound 生成并剪辑混音。图标源文件为 [Pieces.cjs](Tools/Pieces.cjs)。标题字由 [Wordmark.cjs](Tools/Wordmark.cjs) 生成。重建标题和图标需要 `@resvg/resvg-js@2.6.2`。

修改文字后，可安装 Python 的 fontTools，运行 `python Tools/Font.py path/to/NotoSansSC.ttf` 重建字形子集。脚本使用本地 bEngine 的 `Tools/SubsetFont.py`，引擎不在同级时设置环境变量 `BENGINE_ROOT`。

原仓库 [LICENSE](LICENSE) 保持不变。字体附有 [OFL](Assets/Noto-OFL.txt)。引擎及其依赖的许可和声明由安装步骤复制到 `Licenses`。
