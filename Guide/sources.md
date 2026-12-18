# 资料、图像和实验边界

## 作品与场景

- 开场文字取自《庄子·逍遥游》。白色行草由 OpenAI 图像生成工具生成，作者在 UE 材质中分行、错排和控制淡入淡出。[原图和生成提示](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/21512d9c403f8ee46df82d94243b06fc24071bac/Authoring/Verse34)与[材质代码](../Space/Shaders/Prologue34.ush)可分别查阅。

- [《蔑视》官方网站](https://scorn-game.com/)作为环境引导的创作参照。在本作里，水路、岩肩、林隙和光照承担方向提示。这里谈的是设计启发。
- 月面谷地、撞击坑和月海远景来自项目的程序化制作。月球上空的地球图像采用 [NASA Goddard Scientific Visualization Studio 第 3615 号项目](https://science.nasa.gov/svs/equirectangular-projected-earth-for-largest-3/)，Greg Shirah。Blue Marble 图像由 Reto Stöckli／NASA GSFC 制作，含 MODIS 和 Climate Prediction Center 云图资料。原文件为 `earth_noClouds-0330.jpg` 与 `flat_earth03.jpg`。本作自行处理了着色、云图与转速。NASA 未参与本作制作。
- [PICO Unreal Integration SDK](https://github.com/Pico-Developer/PICO-Unreal-Integration-SDK/tree/85ad9be50bc822eb789d967bd24a7326457b5010) 按原项目的许可另行获取。相关商标归其权利人所有。
- [PICO Space Program 中国区规则](https://spaceprogram-cn.picoxr.com/docs/pico-space-program-rules.pdf)用于核对赛道、提交材料和评审条件。项目中的测试记录不构成平台认证。

## 长躯控制

1. Yeaton I. J., Ross S. D., Baumgardner G. A. 与 Socha J. J. (2020). [Undulation enables gliding in flying snakes](https://doi.org/10.1038/s41567-020-0935-4). *Nature Physics*, 16, 974–982。参考滑翔时水平与垂直波的关系。[研究组实验目录](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/tree/master/Experiments/Data)提供三维轨迹。
2. Fosseries 等人的[蛇类游泳研究，表 2](https://www.zoores.ac.cn/en/article/pdf/preview/10.24272/j.issn.2095-8137.2025.113.pdf#page=5)。参照不同部位的横向摆动幅度。横向位移与游戏控制器的方向角具有不同量纲。
3. Astley H. C. 等 (2015). [Modulation of orthogonal body waves enables high maneuverability in sidewinding locomotion](https://pubmed.ncbi.nlm.nih.gov/25831489/). *PNAS*。用于侧绕实验的正交双波关系。

本项目的分组方法、记录编号、误差和未拟合的部分见[实验笔记](lab/long-body/fit/README.md)。没有随工程重发原始动物实验数据。

## 植物

受风后的外形参考[斯坦福大学托里松记录](https://trees.stanford.edu/ENCYC/PINtorrey.htm)，窄叶参考[佛罗里达大学罗汉松资料](https://gardeningsolutions.ifas.ufl.edu/mastergardener/resources/plantid/ornamentals/podocarpus/)，板根参考[史密森热带研究所的吉贝树图像](https://biogeodb.stri.si.edu/bioinformatics/dfm/metas/view/14497)。三类观察用于构思试验树，具体参数和人工判断见[植物实验](lab/docs/植物实验.md)。

## 图片怎么读

| 文件或目录 | 环境和用途 |
| --- | --- |
| `media/reef.png`、`forest.png`、`gate.png`、`orbit.png`、`earth.png`、`moon.png` | 1.0.23 安装包在 PICO OS 6 官方模拟器的应用画面，单眼输出 |
| `media/opening-034.png` | 0.34 在 UE 移动渲染预览中的行草题字 |
| `media/old-limb.png` | 1.0.22 的同机位对照，显示修正前的月缘 |
| `media/menu-neo.png`、`lunar-menu-neo.png` | 0.33 在 UE 桌面移动渲染路径的菜单检查 |
| `media/moon-windows.png`、`plain-windows.png` | Windows 独立月面场景，见[高速掠地](media/plain-windows.png)与[高空回望](media/moon-windows.png) |
| `media/horn-*.png` | 设计中的 Neo3 手柄连接架，Blender 结构展示 |
| `lab/long-body/proof/v2/` | PC 飞行与回望视频来自 UE，模型静帧和动作研究片来自 Blender，详见[实验首页](lab/README.md) |
| `lab/examples/tidecomb/concept.png` | 图像生成的风格参考，和实际导出的树模型分开存放 |


## 开发纪实的图示与数据

- 图 1 对照整体转向、沿航迹定位和局部摆动三种运动方式，计算方法见[姿态控制代码](../Source/WildCape/DragonFlight.cpp)。
- 图 2 的越肩原型与翻身回放、图 3 的两版龙首、图 7 的出水动作和图 8 的四肢姿态均为 Windows 端运行画面。图 4 使用独立龙角模型与 UE5 装配画面。
- 图 5 来自“潮梳松”示例的固定机位对照。图 10 为 PICO 官方模拟器单眼输出。
- 图 6 与图 9 使用 Windows 第一人称动作回放 71 的前 210 帧。[坐标表](evidence/crest71.csv)合并同帧的 `Track-71` 和 `Joints-71` 数据，世界坐标为龙首位置与相对采样坐标之和。采样编号 0 为头端，290 为中段，600 为尾尖。时间以首帧为零，步长 1/30 s。[制图程序](tools/movement_figures.py)使用 Matplotlib 和 NumPy，运行时接受中文字体路径作为首个可选参数。
- [原始桌面帧记录](evidence/desktop-20261214/)按首轮、六段、每段剔除前 30 帧的规则计算。帧率为帧间隔数除以总时间，P99 使用升序序列中向上取整的百分位次序。
- 配乐曲目、分区条件与循环区间依据工程音频库及[配乐实现](../Source/WildCape/FlightScore.inl)核对。[手势与手柄演示](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-gameplay)为经过剪辑的第一人称录屏，独立于性能采样。

仓库内的代码、美术、音乐、数据及所引用的软件各有其权利归属。附带实验源码和可复核数据，未在此授予项目整体的再发行许可。

[返回项目首页](README.md)
