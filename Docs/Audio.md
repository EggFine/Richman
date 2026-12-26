# Richman 8.1 音乐和音效

主菜单和每张地图都有一首独立的原创器乐曲。音乐与音效原始素材通过 OpenAI Sound 生成。音轨经节拍对齐、接缝处理和响度调整后导出为 48 kHz 立体声 Ogg Vorbis。短音效经过切分、去除前后留白、调整音高与音量，部分事件叠加了两段声音，成品为 48 kHz 单声道 PCM WAV。

| 使用场景 | 曲目 | 时长 | 编配 |
| --- | --- | ---: | --- |
| 主菜单、开局准备 | [晨光码头](../Assets/Marina.ogg) | 47.94 秒 | 颤音琴、钢琴和拨弦的轻快应答 |
| 经典环线 | [街角咖啡馆](../Assets/Arcade.ogg) | 79.95 秒 | 吉他、电钢琴、刷鼓和低音提琴 |
| 神州高铁 | [下一站晴天](../Assets/Express.ogg) | 63.40 秒 | 电贝斯、节奏吉他和明亮的拨弦 |
| 海岛假日 | [浅湾午后](../Assets/Lagoon.ogg) | 70 秒 | 尼龙弦吉他、马林巴和轻打击乐 |

## 操作

在设置中点击色条或加减按钮，分别调节「背景音乐」与「操作与事件」。每档 10%，降到 0% 即可单独关闭一路。按 M 或点击扬声器切换总静音，不改变原有音量。设置保存在本机，旧版偏好文件会保留语言、静音和速度。

## 30 个音效

| 类别 | 文件名（位于 Assets，扩展名为 .wav） |
| --- | --- |
| 点击、打开、返回、选择和入房 | Tap、Open、Back、Select、Join |
| 换人、摇骰、碰撞、走格和抵达 | Turn、Roll、Land、Step、Arrive |
| 翻牌、买票和机选 | Flip、Ticket、Shuffle |
| 收款、发薪、付款和成交 | Coin、Collect、Pay、Trade |
| 购置和升级 | Build、Upgrade |
| 免租、入狱、钥匙 | Shield、Jail、Key |
| 快线、渡轮、加速、传送 | Train、Ferry、Boost、Magic |
| 债务、中奖、胜利和落败 | Debt、Prize、Win、Loss |

## 播放和验证

[Sound.cpp](../Source/Sound.cpp) 用 bEngine 的 Mixer 同时播放多路声音。音乐通过流式解码循环播放，换曲有 0.86 秒的交叉淡化。静态菜单不重复打开音乐文件。开奖、债务和胜负界面会压低音乐。短音效进入游戏前载入，设备回调无需读取 WAV。联机时以房主确认的操作结果为准，音效不会消耗游戏随机数。

[SoundTests](../Tests/Sound.cpp) 通过离线混音检查四首曲子的循环点、切换重叠、缓冲区供给、音效非静音、独立音量和总静音。[TableTests](../Tests/Table.cpp) 的 `--reel` 参数会在画面帧旁导出 `audio.f32le`，每帧 1,600 个立体声采样，帧率 30 fps。可在导出目录内执行以下命令生成带声音的预览。

```powershell
ffmpeg -framerate 30 -i %d.png -f f32le -ar 48000 -ac 2 -i audio.f32le -c:v libx264 -pix_fmt yuv420p -c:a aac -shortest Richman.mp4
```
