# 两个 Android 版本的构建与维护

| 分支 | 用途 | 入口 |
| --- | --- | --- |
| [main](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/2f3ac8f337c6ea08641f498861be96d2b891acce) | Neo 0.35 | [构建说明](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/main/Setup/README.md)与 Setup 脚本 |
| [space-pro](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/space-pro) | Space 1.0.25 | [Space](../Space/README.md) |

Neo 构建快照为 `2f3ac8f3`。主分支随后只更新说明文档和配图，构建输入未变。Space 使用独立包名和设备设置。发布时在 GitHub Release 的对照清单记录两个完整提交号。请按清单检出具体提交，避免日后分支前移影响复核。

## 共同依赖

Windows，PowerShell 7，UE 5.7.4 及 Android 平台组件，Visual Studio 2022 C++ 工具链，Android SDK 35、Build Tools 35.0.1、NDK 27.2.12479018、JDK 21。UE 与 PICO OpenXR 6.0.0 插件须另行准备，遵守相关许可。工程内含运行所需地图、二进制资产、动作数据、地形块和输入映射。第一次构建不需要重做植物、海床或月面贴图。

[插件对应的官方版本](https://github.com/Pico-Developer/PICO-Unreal-Integration-SDK/tree/85ad9be50bc822eb789d967bd24a7326457b5010)同时支持烘焙主机和 Android 运行端。Neo 的 `Setup/Prepare-Pico.ps1` 接受官方 ZIP。Space 的 `SetupSDK.ps1` 接受解压后直接含 `PICOOpenXR.uplugin` 的目录。两者各自核验并暂存工程副本，避免改写原 SDK。

## Neo 0.35

以该提交中 [README 的构建步骤](https://github.com/tianmiezi/Longqi-Jiuxiao/blob/2f3ac8f337c6ea08641f498861be96d2b891acce/README.md) 为准。脚本负责 Neo3 的交换链格式适配。模拟器上的格式编号和 Neo3 的硬件格式不能混作同一项验收条件。

## Space 1.0.25

建议将仓库检出到独立短路径，如 `D:\Flight\Branch`。路径使用英文字母、数字、短横线和下划线。构建器在同级目录建立 Cache、Trace、Builds 和 Delivery。示例中 `E:\DVR` 是本机已有的工具目录，下面有 `UE57\Engine` 与 `Sdk`，以及记录 JDK 根目录的纯文本文件 `Index\Java.txt`。路径不同可用 `-Dvr` 指到同结构的工具目录。

```powershell
Set-Location D:\Flight\Branch
pwsh -NoProfile -File Space/SetupSDK.ps1 -Source D:\SDK\PICOOpenXR
pwsh -NoProfile -File Space/Build.ps1 -Mode All -Tag Review25 -Jobs 4 -Dvr E:\DVR -ArchiveRoot F:\FlightBuilds
pwsh -NoProfile -File Space/Stage.ps1 -Tag Review25 -ArchiveRoot F:\FlightBuilds
```

清洁检出第一次用 `All`。修改 C++ 后先重编编辑器。已有正确的编辑器和烘焙缓存时，可用 `-Mode Package -Iterate` 做增量验证。归档包位于 `F:\FlightBuilds\Review25\Android_ASTC\WildCape-arm64.apk`。Stage 会核对成功标记和 SHA-256，按版本名复制到 Delivery。若该目录已有同版本不同内容的安装包，会拒绝覆盖。

构建脚本会检查 `FPICOCubemapPS` 和 `FDisplayMappingPixelShader` 两个全局着色器，并调用 Android 的 apksigner。发布工程不含私人签名材料。自行重编的 APK 会因签名、构建环境等因素产生不同的文件哈希。比对源码时使用构建输入清单，比对分发文件时使用发布包的 SHA-256。

## 官方模拟器

在工程同级的 `Kit` 目录准备 PICO OS 6 官方模拟器的 `swan_*` 安装目录，或自行启动该模拟器并指定相应 ADB 端口。下列脚本只接受 `pico_spaceos_emulator_x86_64`，不会向接入电脑的实体头显安装游戏。Play 在该模拟器内按版本号安装，启动前会停止该模拟器中上一次运行的同名应用。

```powershell
pwsh -NoProfile -File Space/Play.ps1 -InstallOnly
pwsh -NoProfile -File Space/Play.ps1 -Area 20 -Proof
pwsh -NoProfile -File Space/Play.ps1 -Area 27 -Proof
pwsh -NoProfile -File Space/Play.ps1 -Tour -Proof -LoopProof -NoSound
```

不带 Area 和 Tour 启动可从题字、菜单进入。最后一条开启循环，验收结束后从应用内退出。如系统授权页打断首次启动，先完成系统选择，再在暂停菜单选择「继续飞行」。[连续测试工具](tools/README.md#在本机复查连续飞行)从开始运动后计时。每次选点会重启本次演示，不能将逐点截图相加当作连续运行。导览的日志应依次出现 `XR_READY`、`XR_VIEWS`、连续增长的 `XR_NEO_FLIGHT`、`XR_FINISH` 和 `XR_CSV`。本次完整导览的阶段标志为 `steps=127`。逐帧 CSV 位于应用外部文件目录下的 `UnrealGame/WildCape/WildCape/Saved/XRFrames`。

| Space 起点编号 | 落点 |
| --- | --- |
| 0、1、2、3、4、5、6 | 主峰、内湖、雪山、云坪、海面、轨道、导览 |
| 7、8、9、10、11、12 | 湿地、温泉、岩洞、礁湖、密林、河口 |
| 13 至 18 | 鹿、鲸、海豚、海龟、蝠鲼、白鹭 |
| 19 | 龙宫 |
| 20 至 28 | 归望谷、平原、弯峡、盆地、断崖、撞击坑、西缘、远眺、爪痕 |

Neo 缺少单独的密林入口，河口及以后的对应编号比表中小 1。跨分支同步时按地点和菜单项核对。尤其要验证两种场景切换方向，以及暂停后手势速度、坐姿和头部朝向是否正确。

## 改动后先查哪里

- **入水与回转**。在 `DragonFlight.cpp`、`ReinFlight.cpp` 和 `HornGrip26.h` 分开检查导向、头部和手部输入。用同一段左右转弯复查前颈、尾随和镜头。
- **景物与换景**。`JadeScenery.cpp` 管理地形与水域，`JadeCourt32.cpp` 和 `JadeMoon33.cpp` 分别负责龙宫和月面。检查地形块到齐前的首帧，再检查第二次到访时的常驻资源。
- **材料**。项目直接使用 `Content/XRFlight` 中已经保存的资产。只改 .ush 文本不会改变安装包。具备开发机上的导出环境时，`Space/Bake.ps1 -Passes lunarsoil` 只重建月壤材质。完整离线生产还用到原始 PC 工程、字体和本地缓存，这些素材并不全部随安卓项目发布。
- **设备格式**。两个分支使用同一版 SDK，Neo3 专用格式修复留在 Neo 侧。不要从一个设备的日志推断另一台设备的可用格式。
- **验收**。建议将导览、自由飞行、观兽、龙宫和月面分别检查。先测稳定性后录屏。换开关或档位再跑时使用新标签，避免覆盖旧数据。

[操作说明](play.md) · [工具使用](tools/README.md) · [版本与验证](validation.md)
