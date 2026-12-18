# 与龙游 · 0.35

一款以中国龙为坐骑的 PICO 一体机沉浸式飞行作品。双手抓住龙角，沿湖谷、河道、珊瑚礁和云层飞到近地轨道。可从菜单选择六处观兽点、龙宫废墟和九个月面落点，也可开启导览。项目以游览和操控为主，没有战斗、联网、付费或账号要求。

## 运行评审包

使用随参赛材料提供的 Longqi-Complete-arm64.apk。包名 `com.longqi.jiuxiao.complete`，版本 0.35，versionCode 35，ARM64，Vulkan，ASTC，Development。资源内置在 APK 中。需要兼容的 PICO 头显，开发和测试目标为 Neo3，保留手柄输入。手势模式要求系统提供手部追踪并在头显设置中开启。运行不依赖电脑或外接支架。

坐稳后面向前方。开场题字淡出后出现主菜单。选择「选择地点 → 龙宫废墟 · 双龙玉璧」可从深海直接开始。沿正前方游过璧孔可进入水道，转身绕过玉台可看见残廊与鲸井。头部朝向控制菜单指针，捏合或停留可确认，手柄 A 或 X 也可确认。进入游戏后双手自然半握，虚拟手会自动握住龙首上的两只角。平稳保持，改变两手相对姿态即可操控。先松开双手，再在胸前翻起一只手掌短暂停留可唤回菜单，也可按 B 或 Y。在“设置 → 手势速度”中选择慢、中或快，选项会自动保存。中、快档在双手握稳后会立刻起步，手柄油门保持原样。建议初次体验先在“设置 → 骑乘与导览”中开启“减晕骑乘”，再用选择地点进入导览。全程保持视野内有足够光线，感到不适请停止体验。

在「选择地点 → 月面 · 月海」选择归望谷、长痕平原、东部弯峡、双环盆地、北部断崖、外环撞击坑、西缘高地、月球远眺或俯瞰爪痕。归望谷可近看月沟和地球。月球远眺以整个月盘为起点，向前飞可接近月面。沿用原有的双手握角或手柄，松手后可唤回菜单选回内湖。地球转速与地月视尺寸为观赏设计。

## 编译同一份项目

此仓库是本次 Android 构建输入的独立快照。使用 Windows、短的本地目录、PowerShell 7、UE 5.7.4 安装版及其 Android 平台文件、Visual Studio 2022 的 C++ 工具链。使用已配置的 Android SDK 35、Build Tools 35.0.1、NDK 27.2.12479018 和 JDK 21。UE、官方 PICO 插件、个人密钥和缓存不在 Git 中。首次烘焙需要引擎和 Android 工具链可用。

1. 将工程检出到本地，例如 `D:\LQ`。确认已取得二进制资产，未用文本过滤器改写。远景数据共 17,482 个文件，已包含材质、地图、手势与控制器映射、模型和配乐，构建不需重新生成这些资源。
2. 取得 [PICO 官方 UE 插件指定版本 ZIP](https://codeload.github.com/Pico-Developer/PICO-Unreal-Integration-SDK/zip/85ad9be50bc822eb789d967bd24a7326457b5010)，约 427 MB。遵守 [SDK 原仓库](https://github.com/Pico-Developer/PICO-Unreal-Integration-SDK/tree/85ad9be50bc822eb789d967bd24a7326457b5010) 所附许可。归档 SHA-256 为 `4645fa6d704327d771df07860b6ea63505595af97f866ddc06cd68339fe4f4e7`。准备脚本解包 UE 5.7 所用 PICOOpenXR 6.0.0，核对文件后调用 `Setup/NeoFormat30.ps1`。它只修改本项目内 SDK 副本的格式枚举逻辑，原始压缩包不变。
3. 在仓库根目录执行下列命令，示例路径按本机安装位置替换。

```powershell
pwsh -NoProfile -File .\Setup\Prepare-Pico.ps1 -Archive 'D:\SDK\PicoUnreal600.zip'
pwsh -NoProfile -File .\Setup\Build-Pico.ps1 -Engine 'D:\Epic\UE_5.7' -CheckOnly
pwsh -NoProfile -File .\Setup\Build-Pico.ps1 -Engine 'D:\Epic\UE_5.7'
```

检查模式核对引擎版本、插件描述、地图和数据，并不执行编译。第三行先编译 Win64 编辑器目标，再调用 RunUAT 构建 Android ASTC，默认输出在 `Saved/Release`。如构建机尚未配置 SDK，请先按 UE Android 环境要求完成 Turnkey 配置。请勿在同一引擎中重复安装同名插件。个人开发签名由本地构建环境提供，重新打包的签名、时间戳和文件摘要可能不同，测试覆盖安装请使用同一签名。

## 结构及版本说明

- `WildCape.uproject` 与 `Config` 固定 Android 平台插件、渲染、输入和打包设置。默认启动地图为 `/Game/XR/XR_World`。另有三张内部测试地图。
- `Source/WildCape` 包含自由飞行、骑乘镜头、手势、菜单、动物、地形流送、音乐和轨道体验。`Plugins/LongqiOpenXR` 为本项目的 OpenXR 扩展。
- `Content/XRAtlas`、`XRFar`、`XRSkin` 和 `Survey/FlightAudio` 为运行数据。`XRKit` 已带 PICO 输入映射，`XRFlight` 已带运行材质。历史编辑器离线导出器中可见本机路径，构建和运行均使用已提交数据。
- `Authoring` 仅供查阅部分材质源码与动物纹理算法，运行和编译均以已保存的 UE 资产为准。`graphs.py` 是在材质生成环境内执行的片段。
- 0.35 修复从月面外环撞击坑升高后俯视时的方块遮挡和远处放射状拉伸，保留原来的飞行与镜头设置。
- 0.34 开场使用纯黑底白色行草「乘云气，御飞龙，而游乎四海之外。」上下句向左、右错开。题字底稿由内置 ImageGen 生成，笔画分区、排版和淡入淡出由 UE 材质与游戏代码控制。见 Authoring/Verse34。
- 0.33 加入可骑龙飞行的月面、九个出发点、随时间转动的地球和独立的云层，并将海底宫殿的地点名称更新为「龙宫废墟」。
- 0.32 更名为《与龙游》，增加黑底白字开场和可自由游览的海底龙宫。龙宫在原地图按区域载入，烘焙遮光和实时焦散共同照亮双龙玉璧、残廊和鲸井。调整多个高度的云场密度，降低海上和冰川附近的近处遮蔽。
- 0.31 新增手势速度三档，默认慢档保留原先的起步方式。云层改为按每只眼睛的场景深度截止采样，减少冰壁和山脊上方的透云。保留 0.30 的启动修复。
- 0.30 修复 Neo3 在创建双眼画面时退出的问题。PICO Neo 3 机型保留运行时提供的 Vulkan 格式列表，允许 UE 选择 BGRA8 sRGB。项目恢复 Adreno 6xx Vulkan 设备配置，保留官方加载器、输入、双眼多视图和注视点渲染。其他机型仍按官方插件的格式筛选逻辑处理。
- 在 Neo3 上验证时，请先佩戴头显并进入可定位环境。冷启动后在游戏日志检查 `XR_BOOT30`、`XR_CHAIN30 format=50` 且 `result=0`、`XR_VIEWS` 和 `XR_RECENTER`。选择开始游戏后确认 `XR_CHOICE` 和持续更新的 `XR_NEO_FLIGHT`。72 Hz 是会话刷新率，游戏实际帧率见 `app_fps`。
- 0.29 修正 Android 默认设备配置继承的 Vulkan 禁用标记。即使系统只匹配到 Android_Default，也会选用包内自带的 Vulkan ES 3.1 着色器。Neo3 的专用配置和眼缓冲比例不变。插件同时在 Win64 烘焙主机和 Android 运行端加载，以便把 PICO 全局着色器一并写入包内。请保留两端的启用名单。
- 0.28 在 0.27 的手势抓角、转向增稳与起步、龙身跟随、河床和月面动态基础上细化鹿、鲸、海豚，增加绿海龟、蝠鲼和白鹭。按距离切换网格，仅激活附近栖息地。新增观兽选择与循环导览入口，Android 接入 PICOOpenXR 6.0.0。

本快照只包含参赛项目。相关代码、美术、音乐和第三方依赖的许可范围以各自权利人授权为准。

## 月面资料来源

月面地形与撞击坑由程序生成。地球图像来自 [NASA Goddard Scientific Visualization Studio 项目 3615](https://science.nasa.gov/svs/equirectangular-projected-earth-for-largest-3/)，Greg Shirah。Blue Marble 由 Reto Stöckli / NASA GSFC 制作，数据含 MODIS 及 Climate Prediction Center 云图。使用的原图为 earth_noClouds-0330.jpg、flat_earth03.jpg。NASA 未参与本作制作。
