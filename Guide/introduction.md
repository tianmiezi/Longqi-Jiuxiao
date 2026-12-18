# 项目介绍

《与龙游》以中国龙为第一人称的观察与行动主体，呈现漫游天地之乐。玩家通过双手握角控制飞行，视线与航向相互独立。游戏支持单人离线游玩、自由飞行和自动导览。

## 实机操作演示

| [手柄操作 · 07:36](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) | [手势操作 · 06:15](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) |
| :--- | :--- |
| [![手柄飞行，从湖底跃出水面，越过山脊，俯望云海](media/flight-pad.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Controllers.mp4) | [![手势飞行，双手握角穿云、飞越冰川、潜入海中](media/flight-hands.webp)](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/download/yulongyou-gameplay/YuLongYou-Hands.mp4) |
| 倾转手腕或拨动摇杆改变方向，扣下扳机加速。按 A 或 X 校准，按 B 或 Y 打开菜单。 | 双手半握龙角，压低一侧转弯，双手同抬或同压控制升降。前推加速，后收减速。 |

两段均为头显内的第一人称录屏。点击画面下载带声音的完整演示，也可以查看[视频分段说明](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-gameplay)。

## 项目特色

- **龙的视角。** 视点位于龙首两角之间。躯干沿航迹逐段跟随，飞行、转向及出入水时保留各部位的运动时差。
- **地貌与生态。** 丘陵、冰川、湿地、花田、洞穴与水下龙宫构成不同的探索环境。地表可连续飞至云端和近地太空，月面设独立飞行区域。水系、植被与动物活动为玩家自主选线提供线索。
- **配乐与音效。** 《远岫》《逐潮》《云门》随飞行区域过渡。风声、水流、林间掠过声和鲸声随速度、距离及所处介质改变。
- **握角控制。** 支持手部追踪、单手柄和双手柄。另为两支 Neo3 手柄设计了固定握距的 3D 打印连接架。

| 项目 | 设计与实现 |
| --- | --- |
| 创新 | 以幻想生物的身体尺度组织环境。龙头控制航向，躯干和尾部按节段跟随，转弯时保留身体摆动。 |
| 界面视觉 | 参考《蔑视》的环境引导方式，以水系、地形轮廓和动物活动提示方向。飞行时不显示固定路线标记。 |
| 交互体验 | 双手握角控制飞行，视线与航向独立。支持手势、单手柄和双手柄。另设计了连接两支 Neo3 手柄的打印握架，尚待实物验证。 |
| 功能设计 | 支持自由飞行、自动导览、速度调节、减晕骑乘、姿态校准和暂停。 |
| 完成度 | 已生成两套可独立安装的 Android 包。Neo 0.35 有 27 个出发选项，Space 1.0.25 有 28 个，均不计导览和菜单翻页。最终版本尚未完成头显实测。 |

[开发纪实](development.md) · [项目首页](../README.md) · [操作](play.md) · [版本与验证](validation.md)
