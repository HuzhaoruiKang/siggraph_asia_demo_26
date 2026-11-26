# PneuStep · SIGGRAPH Asia 2026 Demo

从 [GitHub Releases](https://github.com/HuzhaoruiKang/siggraph_asia_demo_26/releases) 的 v2 发布页下载 `siggraph_asia_demo_26-v2-unity-project.zip`。解压后，在 Unity Hub 中添加 `PneuStep_Demo_Unity` 文件夹，用 **Unity 6000.0.69f1** 打开。直接下载 ZIP 即可，无需 Git LFS。

## 在哪里改视角

1. 退出 **Play Mode**。在 Unity 的 **Project → Assets → PneuStep → Scenes** 中打开对应场景。
2. 在 **Hierarchy** 里选中下表的对象。串口和视角都在这个对象的 **Inspector** 里。
3. 修改后保存场景。三个场景分别保存各自的设置。

| 场景 | Hierarchy 对象 | 默认 Eye Height（米） | 默认 XR Eye Offset（X, Y, Z，米） |
| --- | --- | ---: | --- |
| `01_Beach` 海滩 | `Keyboard and XR preview` | 1.60 | `(0, -0.22, 0)` |
| `02_Meadow_River` 草地与过河 | `Keyboard and XR preview` | 1.60 | `(0, 0, 0)` |
| `03_Drive` 驾驶 | 展开 `02 Parked Xiaomi SU7`，选择 `Driver preview` | 1.15 | `(0, -0.015, 0.30)` |

## Arduino 串口怎么改

回到 Unity，在上表对应对象的 **Inspector → Haptic Serial** 里修改：

| 字段 | 用途 | 工程默认值 |
| --- | --- | --- |
| **Left Port** | 左脚 Arduino 的 COM 号 | `COM8` |
| **Right Port** | 右脚 Arduino 的 COM 号 | `COM9` |
| **Baud Rate** | 波特率，需和 Arduino 程序一致 | `115200` |

换电脑或 COM 号变化后，退出 Play Mode，按实际编号更新三个场景并保存。

## 手柄、脚和串口怎么对应

走路时，**右手柄迈左脚，左手柄迈右脚**。落脚指令发到实际迈出那只脚的端口。场景二拿着鱼食或鸭食时，移动手柄不会触发迈步，右手扳机仍可撒食。放回袋子或撒完后恢复摆臂行走。

| 触发事件 | 指令 | 发送到 |
| --- | --- | --- |
| 场景一：螃蟹在右足弓下出现 | `grab` | 只发右脚，默认 `COM9` |
| 场景一：前三次海浪触脚 | `ocean` | 左右脚每次各发一条，默认 `COM8` 和 `COM9` |
| 场景三：按下点火按钮 | `engine` | 只发右脚，默认 `COM9` |

Windows 下按 **Play** 会自动尝试打开两个串口。
- `OPEN COM9` 表示串口打开成功。
- `TX COM9 -> engine` 表示 Unity 已向该串口写出指令。
- `PREVIEW COM9 -> engine` 表示这条指令只显示在 Console。没有接 Arduino 时，仍可用键盘调试。

在 **Game** 视图按 **F8** 可切换串口实发和 Console 预览。按 **F4** 可进入键盘预览，交替按 **← / →** 走路，按住 **Shift** 再按方向键可迈大步。

## Quest 视角怎么改

在同一个对象的 **Inspector → Scene Preview** 里调整。

- **Eye Height** 是桌面和头显共用的基础视角高度。
- **XR Eye Offset** 只调整头显视角，单位是米。`X` 增大往右，`Y` 增大往上，`Z` 增大往前。

例如，驾驶视角太靠后，可以把 `03_Drive` 的 **XR Eye Offset → Z** 从 `0.30` 改为 `0.35`，将视角向前移 5 厘米。保存场景后，坐在实际体验位置，戴上头显重新进入 Play Mode 检查。

# Haptic rendering

| Scene | Haptic Rendering |
|-------|------------------|
| Grass | 100 Hz vibration |
| Sand | 5 Hz vibration |
| Stone | Static force |
| Ocean | Static force-based moving sensation |
| Starting Engine | 50 Hz vibration |
| Crossing River | Static force |
