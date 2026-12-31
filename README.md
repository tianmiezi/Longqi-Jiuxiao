# 与龙游

## 下载游戏 · PICO 一体机

**[PICO Space Pro　下载 APK ↓](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Space-1.0.25-arm64.apk)**　1.0.25 · 1.85 GB

**[PICO Neo3　下载 APK ↓](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Complete-arm64.apk)**　0.35 · 1.71 GB

按头显型号选择一个安装包，游戏资源已内置。[安装与操作](#安装与操作) · [发行页](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-neo-0.35-space-1.0.25) · [校验文件](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/SHA256SUMS.txt)

《与龙游》以东方龙的第一人称视角呈现漫游天地之乐。玩家通过双手握角控制飞行，视线与航向相互独立。游戏支持单人离线游玩、自由飞行和自动导览。

[开发纪实与模型对照](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/development.md) · [自研工具](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/YuLongYou-Tools.zip) · [游戏原图](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/YuLongYou-Images.zip)

## 实机操作演示

| [手柄操作 · 07:36](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) | [手势操作 · 06:15](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) |
| :--- | :--- |
| [![手柄飞行，从湖底跃出水面，越过山脊，俯望云海](Guide/media/flight-pad.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) | [![手势飞行，双手握角穿云、飞越冰川、潜入海中](Guide/media/flight-hands.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) |
| 倾转手腕或拨动摇杆改变方向，扣下扳机加速。按 A 或 X 校准，按 B 或 Y 打开菜单。 | 双手半握龙角，压低一侧转弯，双手同抬或同压控制升降。前推加速，后收减速。 |

两段均为头显内的第一人称录屏。点击画面下载带声音的完整演示，也可以查看[视频分段说明](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-gameplay)。

## 项目特色

- **龙的视角。** 视点位于龙首两角之间。躯干沿航迹逐段跟随，飞行、转向及出入水时保留各部位的运动时差。
- **地貌与生态。** 场景包括丘陵、冰川、湿地、花田、洞穴、水下龙宫、云端、近地太空和月面。水系、植被与动物活动为玩家自主选线提供线索。
- **配乐与音效。** 《远岫》《逐潮》《云门》随飞行区域过渡。风声、水流、林间掠过声和鲸声随速度、距离及所处介质改变。
- **握角控制。** 支持手部追踪、单手柄和双手柄。另为两支 Neo3 手柄设计了固定握距的 3D 打印连接架。

## 安装与操作

| 目标设备 | 分支 | 版本 | 安装包 |
| --- | --- | --- | --- |
| PICO Space Pro | [space-pro](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/space-pro) | 1.0.25 | [下载](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Space-1.0.25-arm64.apk) |
| PICO Neo3 | [main](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/main) | 0.35 | [下载](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-neo-0.35-space-1.0.25/Longqi-Complete-arm64.apk) |

使用裸手操作前，请在头显中开启手部追踪。

Android ARM64 · Vulkan · Unreal Engine 5.7.4 · PICO OpenXR 6.0.0。两个版本均为开发构建，尚未完成最终包的头显实测。

[操作说明](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/play.md) · [构建说明](Setup/README.md) · [开发记录与工具](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/README.md) · [版本与验证](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/validation.md) · [发布页](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-neo-0.35-space-1.0.25)

## 游戏画面

<sub>Space 1.0.23 · PICO 官方模拟器</sub>

<img src="Guide/media/forest.png" width="49%" alt="林地"> <img src="Guide/media/reef.png" width="49%" alt="珊瑚礁">

<img src="Guide/media/gate.png" width="49%" alt="玉璧"> <img src="Guide/media/orbit.png" width="49%" alt="高空">

## 双手柄握架

<img src="Guide/media/horn-rig.png" width="60%" alt="Neo3 双手柄握架设计图">

<sub>Neo3 双手柄握架设计图，尚待实物验证。</sub>

## 飞行建议

第一次玩，建议先用手柄飞一会儿。等转弯、升降、加减速都顺手了，再换手势试试。

肩膀放松，别耸着。手肘弯到差不多 90°，小臂往前平伸，两手像握着一对龙角那样轻轻合拢就行。

用手势飞，沉浸感会强很多。嫌慢的话，可以去「设置」里把手势速度调快一档。别急着拉满，飞太快容易晕 3D。觉得不舒服就停下来歇一会儿。

## 版权与使用

© 2026 《与龙游》项目作者。欢迎下载 APK，在个人头显上安装体验。

本项目保留原创代码、美术、音频及其他原创内容的相关权利。仓库公开展示不代表授予开源许可、商业使用或再分发许可。法律另有规定、GitHub 服务条款允许的使用，以及已授予 PICO 的权利不受影响。

第三方内容和依赖遵循各自的许可与署名要求，详见[资料与来源](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/space-pro/Guide/sources.md)。
