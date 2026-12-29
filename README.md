# 大富翁 Richman 9.0

[![Windows 构建](https://github.com/EggFine/Richman/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/EggFine/Richman/actions/workflows/desktop.yml)
[![最新版本](https://img.shields.io/github/v/release/EggFine/Richman)](https://github.com/EggFine/Richman/releases/latest)
[English](README.en.md)

和朋友在同一局域网里买地、收租、炒股，或独自挑战 AI。Windows 桌面版用 [bEngine](https://github.com/EggFine/bEngine) 绘制可操作的 3D 微缩城市，支持 2 至 8 个席位、4 张地图和 2 种赛制。

**[下载 Windows x64 版](https://github.com/EggFine/Richman/releases/latest/download/Richman-win64.zip)**

[版本说明与 SHA-256 校验文件](https://github.com/EggFine/Richman/releases/latest) | [在线游玩 v5 网页遗产版](https://eggfine.github.io/Richman/) | [遗产版源码](Web/)

![海湾都市圈的外环和四条内街](Docs/City.png)

## 9.0 大交通时代

**第一次玩，选「海湾都市圈」**。掷出 5 步，在第一个路口走主路可以经过地铁站和机场，拐进南湾内街则会经过商圈。看清两条路的落点、地价和预计收支，再点击选项或按数字键。后续遇到岔口还能重新选路。

| 岔路与落点 | 地铁穿过隧道 |
| --- | --- |
| ![策略俯视中的两条候选路线](Docs/Junction.png) | ![车站发车](Docs/Metro.png) |
| ![飞离南湾](Docs/Air.png) | ![沿海渡轮](Docs/Ferry.png) |

按 **Y** 打开交通中心。每回合可以搭乘一次公共交通。地铁通常花 $300 和一步，渡轮花 $200 用完余步。经过机场取得登机资格，下次掷骰前可以买票飞往另一机场，落地再掷骰。

港口可接四种限时货单。想靠客流赚钱，可以在掷骰前竞拍七天经营权，或在同一区域经营工厂和商场。每三天留意交通快报，台风、施工和油价都会影响下一程。

[查看线路、货单、经营权和地图码图解](Docs/Transit.md) | [9.0 版本说明](Docs/Releases/v9.0.0.md)

## 滨水街区与城市图鉴

在主菜单按 **B** 打开「城市图鉴」。拖动旋转模型，按左右键换款式，Tab 切换座驾和地产，W 切换昼夜。建筑还可以逐级预览。

| 阿柴的海湾跑车 | 挑高门厅与临街阳台 |
| --- | --- |
| ![座驾图鉴](Docs/Driver.png) | ![酒店图鉴](Docs/Hotel.png) |

八个角色各有坐姿、表情与座驾。住宅、商场、酒店、银行、工厂和地标分别有独立门面、楼层和屋顶。升级时保留已有楼层。沿街可以看到拱桥、河岸、街灯、长椅、树池与行人，夜幕降临后窗户亮起。

按 **F8** 或在设置中切换标准与精细。标准档优先保持流畅，精细档提高城市渲染分辨率，并在支持的 D3D11 设备上开启四倍多重采样。软件渲染使用简化光照和投影。画质与镜头选择只保存在本机。

## 在城市里玩完一局

按 **C** 在电影跟随、自由视角和策略俯视之间切换。三种镜头共用同一座 3D 城市，联机时每台电脑可以独立选择。桌面版旧 2D 棋盘已移除，旧视角偏好会自动转成策略俯视。

| 城市操作 | 用法 |
| --- | --- |
| 旋转、平移、缩放 | 左键拖动、右键拖动、滚轮。方向键也可以旋转和缩放 |
| 跟随和复位 | X 切换跟随与自由镜头，Home 恢复初始视角 |
| 查看地块 | 点中地块，再点浮出的标签查看详细信息 |
| 切换天气 | W 在自动昼夜、晴天、夜景、阵雨和飘雪间切换 |
| 经营与交易 | B 进商店，D 改造，T 提议交易。可在棋盘下方直接购地或升级 |

行棋时，镜头会跟车沿路移动。掷骰时有碰撞和回弹，停稳后显示总步数与目的地。网络对局由房主确定骰点，动画会停在相应点数上。买地与改造会出现施工、扬尘与阵营旗帜。城市中央的楼群和港口帆船也会随对局天数变化。

<table>
  <tr><td width="50%"><img src="Docs/CityDice.png" alt="3D 骰盘"><br><sub>骰盘与目的地</sub></td><td width="50%"><img src="Docs/CityDrive.png" alt="车辆沿道路行驶"><br><sub>镜头跟车移动</sub></td></tr>
  <tr><td><img src="Docs/CityRail.png" alt="神州高铁的钟楼车站"><br><sub>神州高铁</sub></td><td><img src="Docs/CityIsland.png" alt="海岛假日的灯塔"><br><sub>海岛假日</sub></td></tr>
</table>

## 开始游戏

解压 Windows x64 版后运行 `Richman.exe`，请保留同级的 `Assets` 文件夹。主菜单可以开始单人游戏、加入局域网、查看玩法或调整设置。有未结束的单机存档时，「继续游戏」会显示当前地图和天数。单机对局中按 Esc 可以暂停并返回主菜单。

![主菜单](Docs/Menu.png)

## 经营模式

新局默认启用经营模式和角色特性。在选图页可关闭特性，原有三张地图还可关闭交通或选择原版规则。原版规则下，放弃购买就结束本回合。旧存档继续沿用原来的玩法。

- **密封拍卖**　放弃购买无主城市后，全体在局玩家都有一次出价机会，起拍价是地价的 60%。只有中标者付钱。同价由行动者的下一席起依次优先，出价顺序不影响结果。按 P 可弃标。
- **交易**　掷骰前按 T，每回合可发一次提案。双方可各提供一处未抵押、未停业的地产，还可用现金或一件道具补差。正数表示你付款，负数表示你收款。对方可以对现金补差还价一次。还价后由发起人确认，双方同意才会交割。
- **道具**　按 B 购买遥控骰、路障、折租卡、免租卡、出狱卡、停业卡或收购卡。遥控骰可指定 2 到 12 步，路障拦下第一个经过的对手。每回合掷骰前可主动使用一次，出狱卡和租金减免单独处理。
- **经营**　按 D 为地产选择住宅、商场、酒店、银行、工厂或地标。商场从过路客获得营业额，酒店加租，银行和工厂产生每日收入。持有同侧两处未抵押且正常营业的地产，租金提高 25%，地标可再提高 25%。
- **市场与角色**　每五天更新一次市况。点棋盘上方的快报查看当前影响。每个席位的特性不同，按 Tab 可以查看全部角色的加成。

<table>
  <tr>
    <td width="50%"><img src="Docs/Auction.png" alt="密封拍卖的出价与封标状态"><br><sub>密封拍卖</sub></td>
    <td width="50%"><img src="Docs/Deal.png" alt="两名玩家交换地产"><br><sub>玩家之间的交易</sub></td>
  </tr>
  <tr>
    <td><img src="Docs/Shop.png" alt="道具商店选择遥控骰步数"><br><sub>道具商店</sub></td>
    <td><img src="Docs/Business.png" alt="改造地产"><br><sub>改造地产</sub></td>
  </tr>
</table>

## AI 与难度

开局页可选「轻松」「标准」「挑战」。经营模式下，电脑按席位形成不同偏好。猫老板更看重股票，小青蛙倾向于连片经营，紫兔善用路障和停业卡，橘虎偏爱升级，胖达保留较多现金，小桃喜欢彩票，棕熊会争夺相邻地产。标准与挑战难度会计算接下来两枚骰子落到各处的租金风险，留出现金，并可能主动提出交易。AI 看不到未来的掷骰结果，也不会读取别人的密封报价。

## 路线与回放

在开局页点击「编辑地图」。可以交换城市，调整四条支路的出口和弯度，在区内移动站点，修改起始资金、工资和线路方向。四张底图单独保存。复制地图码后，朋友可以在同一张底图导入。联机开局由房主同步。详见[路线编辑](Docs/Transit.md#编辑和分享路线)。

单机中或主菜单按 **V**，查看当前或最近一局单机回放。离开房间后，在主菜单按 **J** 看上一次联机记录。空格播放或暂停，拖动进度条定位，方向键逐步查看，F 切换 0.5 到 4 倍速，回放时也可按 C 切换镜头，Esc 回到原来的进度。回放读取状态快照，不会二次结算。联机只记录本机收到的公开信息，未公开的出价和重连凭据不会写入回放。

## v5 网页遗产版

[直接打开网页](https://eggfine.github.io/Richman/)即可继续游玩原来的 React 版本。源码、锁文件和运行说明保存在 [Web/](Web/README_CHS.md)。网页沿用浏览器本地存档，和桌面版的单机存档互相独立。GitHub Pages 单独部署遗产版。

## 音乐与音效

主菜单、经典环线、神州高铁和海岛假日各有一首原创循环曲。海湾都市圈沿用海岛假日的海滨配乐。切换场景时配乐淡入淡出，30 个音效分别提示操作、交易、掷骰、移动、特殊格与胜负。游戏设置里可分别调整「背景音乐」和「操作与事件」音量，按 **M** 切换总静音。详见[曲目与音效清单](Docs/Audio.md)。

## 回合节奏

按 F、点击棋盘右上角的速度按钮，或在游戏设置里切换节奏。默认是「舒缓」。每次换人都会展示行动者的名字、头像和当前位置。AI 处理股票和房产后，先显示资金变化，再掷骰。点击对局记录可查看逐笔交易。

| 节奏 | 行为 |
| --- | --- |
| 舒缓 | 换人后 AI 先亮相 2.15 秒。掷骰用时 1.55 秒，点数与目的地显示 1.85 秒，再以每格 0.34 秒移动。抵达后另停 1.15 秒。AI 考虑购置 2.35 秒，结算显示 2.55 秒。 |
| 常规 | 以舒缓模式的 1.5 倍速度播放 |
| 快速 | 以舒缓模式的 2.7 倍速度播放 |
| 单步 | 自动播放掷骰和走格动画。亮相、交易、骰点、抵达、AI 购置和结算会等到按空格或点击「下一步」才继续。 |

在自动播放模式也可按空格跳过当前等待。按 I 或在设置里开启「AI 简看」可加快电脑的常规行动，保留购置、重要事件和结算时间。联机对局由房主切换节奏和推进单步，其他玩家仍需自己决定是否买地、升级或交易。

![骰点与目的地](Docs/Turn.png)

## 地图和赛制

| 地图 | 格数 | 玩法 |
| --- | ---: | --- |
| 海湾都市圈 | 64 | 四区、48 格外环、16 格内街。六座地铁站、三座机场、四座港口 |
| 经典环线 | 28 | 经典城市、地产、卡牌和特殊格 |
| 神州高铁 | 40 | 快线连接对站，银行按现金发放利息，保险可以抵租 |
| 海岛假日 | 36 | 沿海城市和岛屿，快线、加速格、路桥费和聚宝盆 |

**经典赛**中，玩家破产会出局，房产回到市场，最后留下的一名玩家获胜。**限时赛**最多进行 30 天。到期按现金、股票市值和房产出售净额之和排名，同分时席位靠前者优先。只剩一人会提前结算。点击玩家区或按 Tab 可查看排行。

## 局域网

1. 所有人运行相同的 9.0 版。房主按 N，选地图、赛制、玩法和总席位数，可设置最多 8 位数字的房间码。创建房间后，等待朋友加入。
2. 客机可以点「发现局域网房间」选择地址，或手动输入房主 IPv4。有房间码时先填写，再加入或旁观。最多 8 个玩家席位，另支持最多 8 个只读观众。
3. 至少两名真人连接后可开局，未坐满的席位由 AI 补齐。开局后可加入观战，新玩家不能替换 AI。
4. 房主负责掷骰、计时、结算和同步。选路、接单、拍卖、交易和付租选择设有 45 秒时限。超时会走主路、跳过货单、弃标、拒绝交易或优先使用减免。打开菜单时联机时钟仍在走。
5. 按 N 可以离开房间。断线后 AI 临时接管，房主仍在且对局未结束时，同一游戏进程可用「重连原座位」恢复控制。房主退出则联机结束，所有人返回各自的单机进度。

使用 TCP 28463 直连，UDP 28464 发现房间。若广播受限可直接填 IPv4。房间码用于区分房间，传输未加密，适合可信局域网。游戏不修改防火墙。

<table>
  <tr>
    <td width="50%"><img src="Docs/Tour.png" alt="神州高铁八人棋盘"><br><sub>神州高铁，八人限时赛</sub></td>
    <td width="50%"><img src="Docs/Islands.png" alt="海岛假日六人棋盘"><br><sub>海岛假日，六人经典赛</sub></td>
  </tr>
</table>

## 快捷键与规则

| 操作 | 按键 |
| --- | --- |
| 道具 / 交易 / 经营 | B / T / D |
| 交通中心 / 路线和货单选择 | Y / 数字键 |
| 切换镜头 / AI 简看 | C / I |
| 单机回放 / 联机回放（主菜单） | V / J |
| 地图与联机 / 资产排行 | N / Tab |
| 掷骰、继续、买地、升级、确认卡牌 | 空格或 Enter |
| 放弃买地或升级 / 使用出狱卡 | P / K |
| 股票 / 资产 / 彩票 | S / A / L |
| 对局记录 / 翻页 | H / 左右方向键或滚轮 |
| 切换语言 / 总静音 / 回合节奏 | G / M / F |
| 设置、返回 / 全屏 | Esc / F11 或 Alt + Enter |
| 按当前配置重开单机对局，需确认 | R |

- 默认每人初始 $15,000，经过起点发 $2,000。点任意格查看规则或旋转中的建筑模型。无主城市显示地价，有主城市显示租金。再次停在自己的城市可以按界面显示的费用升级，每次租金变为三倍，最高五级。
- 抵押可得地价的 50%，期间免租，赎回需 60%。出售按地价乘以（等级 + 1）的 80% 结算，已抵押的房产会扣除赎回费。欠款时可卖股、抵押或卖房。
- 每天刷新 12 只股票的报价。双人经典环线的经典赛沿用原版日历，在一号位完成回合后换日。其余对局在所有在局玩家完成一轮后换日。
- 彩票每注 $300，从 1 至 10 选三个不同号码，每七天开奖。中一个返 $300，两个得 $1,500，三个赢得奖池。
- 命运与机会卡各 18 张。收付款卡对其余在局玩家逐一生效。探监不受罚，被捕暂停两回合，出狱卡可提前离开。免费停车休息一回合。
- 在神州高铁和海岛假日，关闭交通网络时快线直达对站，越过起点仍发工资。开启交通后快线格不再自动跳转，可在标记的站点自行换乘。加速再走三格。保险可以累积。原版规则自动抵租，经营模式可选择使用。银行利息为现金的 10%，最低 $300，最高 $2,000。路桥费 $600 进入公共奖池，停在聚宝盆领走累计费用和 $500。

单机进度自动保存到 `%APPDATA%\bEngine\Richman\game.sav`，可读取第 1 至 5 版旧存档。启用交通的对局写入第 6 版，关闭交通时写入第 5 版。若打算退回旧版，请先备份存档。镜头偏好保存在同目录的 `view.txt`。单机和联机回放分别为同目录的 `game.replay` 与 `lan.replay`，每份上限 32 MiB。设置保存在同目录的 `settings.txt`。行走途中退出可能重播移动，骰子结果保留。联机不覆盖单机存档。使用 `Richman.exe --guest` 可临时开局，跳过存档读写。

## 构建与测试

需要 C++23、Windows SDK、CMake 3.28 或更新版、Ninja 和 Git。已配置 MSVC x64 的终端可直接运行 `Run.cmd` 或 `Run.cmd debug`。首次配置会下载缺失的依赖。

CMake 默认从 GitHub 直接获取 [bEngine `bf46fdd`](https://github.com/EggFine/bEngine/commit/bf46fddf54134f869d3aff46312b64116250bc40)。若要联调本地引擎，配置时传入 `-DBENGINE_ROOT=D:/path/to/bEngine`。传入 `-DBENGINE_ROOT=` 可恢复默认依赖。

[Harbor.cpp](Source/Harbor.cpp) 使用 `bEngine::Assets` 在准备棋盘时加载 [Harbor.glb](Assets/Harbor.glb) 和水上飞机。模型库由 [Blender 脚本](Tools/Harbor.py) 制作，包含 78 个独立部件及对应的远景版本，其中交通新增 14 组。参见[8.4 美术与验证记录](Docs/VisualPlan.md)。

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --install out/build/release --prefix out/Richman-win64
.\out\Richman-win64\Richman.exe
```

- [Director.cpp](Source/Director.cpp) 用 `bEngine::Scene3D` 跟踪行棋和拾取地块。[City.cpp](Source/City.cpp) 处理三维棋盘操作，镜头设置独立于规则和联机状态。
- [Models.cpp](Source/Models.cpp) 用 `be::Mesh` 建模。[Table.cpp](Source/Table.cpp) 和 [Effects.cpp](Source/Effects.cpp) 组合 2D 画布、3D 模型、过渡和粒子。启用 `BENGINE_MIXED`，用 `Renderer2D::render3D` 渲染小型网格视图。Windows 在 SDL 的 D3D11 驱动下可直接渲染到画布纹理，其他环境回退到 CPU 深度缓冲。静止模型缓存为图层，旋转的骰子、卡牌和建筑按姿态更新，无需 Vulkan SDK。
- [Catalog.hpp](Source/Catalog.hpp) 定义地图、股票和卡牌。[Game.cpp](Source/Game.cpp) 管理规则和 AI，[Save.cpp](Source/Save.cpp) 负责存档。[Market.cpp](Source/Market.cpp) 管理拍卖、交易和经营。[Playback.cpp](Source/Playback.cpp) 使用 `bEngine::Playback` 编排动画与回放。[Lan.cpp](Source/Lan.cpp) 用 `bEngine::Network` 收发操作、完整状态和增量更新。
- [Tests](Tests/) 包含规则、八端回环联机、音频循环与混音、界面交互和启动测试。`out\build\release\bin\TableTests.exe out/shots` 导出实机截图。末尾加 `--small` 检查缩放，或运行 `TableTests.exe out/reel --reel` 导出 30 fps 演示帧。替换为 `--market-reel` 或 `--city-reel` 可录制经营模式或 3D 演示与同帧立体声。`TableTests.exe --campaign` 用四张地图验证不同人数和难度的完整对局。
- [Traffic.cpp](Source/Traffic.cpp) 基于 [bEngine::Routes](https://github.com/EggFine/bEngine/blob/bf46fddf54134f869d3aff46312b64116250bc40/Docs/Transit.md) 创建有向路网。[TransitScene.cpp](Source/TransitScene.cpp) 负责行车路径、站台、列车、航班和渡轮。[TransitView.cpp](Source/TransitView.cpp) 提供选路、交通中心和地图编辑。运行 `CorridorTests.exe out/transport` 导出交通实机画面，追加 `--reel` 可录制 30 fps 演示帧与立体声。

## 发布

[桌面版工作流](.github/workflows/desktop.yml) 在 Windows x64 上编译并运行 CTest，随后打包、解压，分别启动主菜单与 3D 城市。推送与 CMake 版本一致的 `vX.Y.Z` 标签后，工作流会校验 ZIP 并发布 GitHub Release。各版本的说明位于 [Docs/Releases](Docs/Releases/)。

## 素材与许可

主菜单和棋盘海滨插画由内置 imagegen 工具生成，[美术记录](Tools/Art.md) 保留了提示词。角色座驾和街区建筑为本项目原创 Blender 模型，适用仓库的 [LICENSE](LICENSE)。骰子、列车和海岛由代码生成。水上飞机 [Skyliner.gltf](Assets/Skyliner.gltf) 是为本项目制作的原创低多边形模型，采用仓库的 [LICENSE](LICENSE)。配乐与音效由 OpenAI Sound 生成并剪辑混音。图标源文件为 [Pieces.cjs](Tools/Pieces.cjs)。标题字由 [Wordmark.cjs](Tools/Wordmark.cjs) 生成。重建标题和图标需要 `@resvg/resvg-js@2.6.2`。

修改文字后，可安装 Python 的 fontTools，运行 `python Tools/Font.py path/to/NotoSansSC.ttf` 重建字形子集。脚本使用本地 bEngine 的 `Tools/SubsetFont.py`，引擎不在同级时设置环境变量 `BENGINE_ROOT`。

原仓库 [LICENSE](LICENSE) 保持不变。字体附有 [OFL](Assets/Noto-OFL.txt)。引擎及其依赖的许可和声明由安装步骤复制到 `Licenses`。
