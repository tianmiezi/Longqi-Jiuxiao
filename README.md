# 与龙游

《与龙游》是一款以中国龙为坐骑的第一人称 VR 飞行游戏。玩家通过双手握角控制飞行，头部转动独立控制视线。支持单人离线游玩、自由飞行和自动导览。

## 实机操作演示

| [手势操作 · 07:36](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) | [手柄操作 · 06:15](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) |
| :--- | :--- |
| [![手势飞行，从湖底跃出水面，越过山脊，俯望云海](Guide/media/flight-hands.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) | [![手柄飞行，穿过云层，潜入海中，飞越冰川](Guide/media/flight-pad.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) |
| 双手半握龙角，同抬或同压控制升降。压低一侧转弯，前推加速，后收减速。 | 倾转手腕或拨动摇杆改变方向，扣下扳机加速。按 A 或 X 校准，按 B 或 Y 打开菜单。 |

两段均为头显内的第一人称录屏。点击画面下载带声音的完整演示，也可以查看[视频分段说明](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-gameplay)。

## 游戏设计

- 飞行时，龙头决定航向，躯干与尾部沿运动轨迹依次跟随。
- 水系、地形和动物活动提供方向线索，飞行界面不设常驻导航箭头。
- 支持裸手、单手柄与双手柄。Neo3 双手柄可配合专门设计的 3D 打印握架，握架为可选原型。

## 安装与操作

| 目标设备 | 分支 | 版本 | 安装包 |
| --- | --- | --- | --- |
| PICO Space Pro | [space-pro](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/space-pro) | 1.0.25 | [下载](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Space-1.0.25-arm64.apk) |
| PICO Neo3 | [main](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/main) | 0.35 | [下载](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Complete-arm64.apk) |

按设备选择一个 APK 安装，资源已内置。使用裸手操作前，请在头显中开启手部追踪。

Android ARM64 · Vulkan · Unreal Engine 5.7.4 · PICO OpenXR 6.0.0。两个版本均为开发构建，尚未完成最终包的头显实测。

[操作说明](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/play.md) · [构建说明](Setup/README.md) · [开发记录与工具](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/README.md) · [版本与验证](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/validation.md) · [发布页](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-neo-0.35-space-1.0.25)

## 游戏画面

<sub>Space 1.0.23 · PICO 官方模拟器</sub>

<img src="Guide/media/forest.png" width="49%" alt="林地"> <img src="Guide/media/reef.png" width="49%" alt="珊瑚礁">

<img src="Guide/media/gate.png" width="49%" alt="玉璧"> <img src="Guide/media/orbit.png" width="49%" alt="高空">

<img src="Guide/media/earth.png" width="49%" alt="远望地球"> <img src="Guide/media/moon.png" width="49%" alt="月球">

## 双手柄握架

<img src="Guide/media/horn-rig.png" width="60%" alt="Neo3 双手柄握架设计图">

<sub>Neo3 双手柄握架设计图，尚待实物验证。</sub>
