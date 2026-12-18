# 旧版档案，供查阅

以下为 1.0.21 的本机测试记录。旧版本号、标题、目录与选景数量仅适用于当时的安装包。

# 龙御九霄 · Space Pro 景观分支

工程在 D:/Longqi-Space/Branch，分支为 space-pro，包名 com.longqi.jiuxiao.space。1.0.21 以 1.0.4 为基线，移入 Neo 0.23 至 0.29 已发布的岛屿、云海、天体、骑乘、手部与菜单更新。独立存放 APK、测试数据和构建记录。渲染路径为 Vulkan ES 3.1、OpenXR、移动多视图和 2× MSAA，移动 HDR 关闭。景观主要由离线烘焙、运行时着色和分段几何构成。未启用桌面 Lumen、Nanite 或 DLSS。

## 直接查看

`../Delivery/打开与查看.md` 列出本机入口和操纵方法。Play.cmd 打开菜单，Grove.cmd 前往密林，Reef.cmd 前往珊瑚礁，Tour.cmd 执行约 172 秒的自动飞行。选择地点可切换 18 个景点。河口编号 12。鹿群、鲸、海豚、海龟、蝠鲼、白鹭六个起点编号为 13 至 18。模拟器入口只接受指定端口且设备标识匹配的 PICO OS 6 虚拟设备。APK 使用本地开发签名，可以单独取用。

## 改动在哪里

- `Source/WildCape/JadeScenery.cpp` 按距离和飞行状态管理林带、近景树木、湖面与海床。林带使用成片的树冠和林隙分布，近处补模型与林下层。青岚起点编号为 11。
- `Space/Shaders/Valley.ush` 读取岛屿、地表光照和岩性数据。`Landmass.ush` 与 `Cliff.ush` 用岩层方向、三向采样、湿度、雪线与视距控制细节。高清岩石与积雪资源已经入包，原图哈希在 `OriginalSurfaces.json`。
- `SeaSounding.py` 从游戏内地形计算 64 个方向的岸线高度和颜色。水面按浪尖法线和视线在相邻方向之间插值，主湖、海面与冰湖共用光照方向。反射以远岸、天空与太阳为主，动态物体没有逐物镜像。Ocean22.ush 解码 Orogen 的水深信号，在深水、斜视和海床网格视距末端逐渐关闭透底，浅水仍能看见真实海床。
- `Clouds.ush` 沿双眼各自的射线在世界坐标内采样 64 层体积。侵蚀纹理随风移动，远云查询角度和高度图集。水下沿折射光方向累积光束，遇到场景深度停止。远处的云与轨道行星分别由 `Bank20.ush` 与 `Earth.ush` 衔接。
- `JadeBarrier25.inl`、`JadeColonies23.inl` 和 `JadeShoals23.inl` 等生成礁体、珊瑚和鱼群。静态石灰岩和珊瑚用 `SpaceReefExport.inl` 导出三角面，`ReefLight.py` 在珊瑚礁湖预计算遮光和接触阴影。鱼、海草和动态水光独立更新。SpaceLedge.inl 在石灰岩顶、迎光侧壁与沙道两侧放置不同尺度的骨架、管海绵、层叠的盘状珊瑚和随流摆动的绿藻。每块珊瑚礁的几何预算在生成前按可用岩丘分配。`ReefAudit.py` 核对沙道两侧各 35 段的静态近景面数。`Pigment.py` 在一张图集内生成九种鱼体色和珊瑚细节。鱼身用顶点色透明通道编码物种和背腹位置，UV1 仍供摆尾和避让使用。
- `ReinFlight.cpp`、`HornGrip26.h`、`Vambrace26.cpp` 处理头显、手柄、关节输入和手甲。`NeckSeat21.inl` 处理普通与减晕骑乘。游览模式在出水和穿云后按海拔渐进调整龙鞍，轨道视角下倾约 12 度，转入自主飞行时解除。减晕模式仍保持地平线，追踪输入独立。手柄技能仍可用，裸手握角控制飞行。双手分别显示和贴合，只有两手都握住时才接管移动。手势短时丢失清空方向与推力，双手持续丢失约 1.12 秒后转回备用控制。菜单图集由 `Captions.py` 和 `PilotMaterials.py` 生成。

- PoolMap.py 根据本岛地形区分海水和内陆湖面，结合上风向山坡的遮蔽程度与水深生成 T_SpaceShelf。该贴图由水面材质使用。海平面以下的内陆湖床也只显示一层水，消除了湿地中间穿插的海浪。迎风滩采用与网格位移一致的波相生成成排白沫。
- JadeFauna27.inl、JadeWild28.inl、JadeFlocks28.inl 和 Swim27.ush 复用鹿、鲸、海豚、海龟、蝠鲼和白鹭的几何与运动，按眼睛高度、距离和是否潜入水中裁剪。鹿蹄和身体下方的投影只在群落周围计算。菜单沿用 0.28 美术和图集索引，新增密林标签移到第 124 格，与“寻访生灵”分开。
- Clouds.ush 的 64 个高度切片与沿射线的采样步数是两个独立参数。近云基础步数按负载取 11、13 或 16，短路径提前结束。主岛升空时，远云、近云和行星的云系分别过渡。SpacePlate.inl 为开发包提供固定时刻的开关对照，正常入口不启用这条测试路径。

- Android 和负责烘焙的 Win64 编辑器都启用 PICO OpenXR 6.0.0。若仅在 Android 上启用插件，即使烘焙正常结束，运行时也会缺失 FPICOCubemapPS 全局着色器。插件来自本机单独安装的 SDK，暂存于已忽略的 Plugins/PICOOpenXR，未放入 Git。UE 5.7 弃用 xr.MobileLDRDynamicResolution。PICO 编辑器会在烘焙时根据属性元数据重新写入旧键，SetupSDK.ps1 先校验原版头文件，再只在工程内的副本将这个绑定改成 xr.MobilePrimaryScalingMode。当前固定眼缓冲，关闭动态分辨率。CheckGlobals.py 读取实际 APK 中的全局着色器映射。手部由 UE OpenXR 拿关节数据，手柄在 IMC_Longqi 中保留通用映射并接入 PICO 映射。沿用 Space 系统提供的刷新率。Android 录屏不包含真实手部追踪数据。
- `SpaceIceBake.inl` 从同一份冰川数据构造近景、远景和水面倒影四个静态网格。运行时预加载，过高度或视距门限时只切换显示。开发测试开关 `-LegacyIce` 保留原有运行时构造路径，便于同包比较。安卓端在切换时输出 SPACE_ICE 标记。IceAudit.py 统计该段函数的游戏线程用时，另读连续帧间隔和同机位截图。若有回退或安装包哈希不匹配，不输出结论。

## 穿云与同源核验

从 1.0.18 开始，近云采样密度在高度、仰角和路径长度变化时连续调整。最后一段按剩余路径长度加权。Transition.py 对照旧版 1.0.17 的边界与相邻行，统计在桌面 UE 预览使用固定 94° 相机时视线 z 分量经过 0.08 的差值。BoundarySheet.ps1 同时装入两个独立 APK 拍摄的云塔画面。ReleaseDiff.py 校验 Neo 0.29 与 0.28 的游戏代码、互动资产、景观资产和设备回退配置。

## 重建

在 Branch 目录用 PowerShell 7.4 或更高版本执行。使用 `E:/DVR` 下的 UE57、Sdk、Index/Java.txt 和分支外的本地签名。虚拟设备在 `../Kit`。使用本机现成 Python 和脚本所需的图像、数值库。每轮用新标签，发布新包时同时递增 DefaultEngine.ini 内的 StoreVersion 和 VersionDisplayName。已签入的 uasset 可以直接打包，只有修改对应的几何、贴图或着色器时才需要重新烘焙。

```powershell
./Space/SetupSDK.ps1
./Space/Build.ps1 -Mode Editor -Tag Candidate -Jobs 3
# 当冰川模型变化时，先重编编辑器，再生成静态网格
./Space/IceBake.ps1 -Tag Candidate
# 当海岸或珊瑚位置发生变化时
python -B Space/SeaSounding.py
python -B Space/Pigment.py
python -B Space/PoolMap.py
./Space/Flight.ps1 -Tag Shelf1 -Site 10 -Frames 128 -Hold -ExportReef -Mono -Width 1152 -Height 640
python -B Space/ReefLight.py Shelf1
# 可选对比，FansExport 为本机保存的 1.0.6 静态几何
python -B Space/ReefAudit.py FansExport Shelf1
./Space/Bake.ps1 -Tag Candidate -Reimport 'SeaSounding,CoralLight,Livery26,SpaceShelf'
# 仅菜单或手甲材质改变时
./Space/PilotBake.ps1 -Tag Candidate
# 生产 Android 包并生成本机入口
./Space/Build.ps1 -Mode Package -Tag Candidate -Jobs 3
./Space/Stage.ps1 -Tag Candidate
$apk=(Get-Content ../Delivery/release.json -Raw|ConvertFrom-Json).apk
python -B Space/CheckGlobals.py "../Delivery/$apk" Candidate
```

只改 .ush 时，按需运行 `./Space/Bake.ps1 -Tag SkyTest -Passes 'sky,terrain,inland'`。可选 volume（仅云体）、terrain、rock、leaves、water、inland、reef、basin、sky、orb、wild27。生成 UE 自定义材质后再测试。河网与冰川的重建入口为 Rivers.py 和 Glacier.py，后者需要 PC 工程的 Seracs.geom 与冰原高度图。

## 比对

1.0.4 参考工程在 `../Reference104`，对应 `space-pro-v1.0.4`。以下脚本要求先有该版本的编辑器构建。以同一台电脑、相同位置、姿态、档位和模拟步长逐项测试。FastCores 只约束本次测试进程。建议串行执行，避免其他图形负载干扰测量。每组实验分配新的标签。启动游戏、画质截图、计时、录屏分别执行。

```powershell
$groups='Reef,Grove,Cumulus,Surf,Granite,A,Eyes,EyesB,B,HighEyes,HighEyesB,Live'
./Space/Trial.ps1 -Tag Evaluation -Only $groups -FastCores
$focus='Reef,Grove,Cumulus,Surf,Granite'
./Space/Trial.ps1 -Tag Reverse -Only $focus -FastCores -ReverseFocus
python -B Space/Parity.py Reverse --only $focus
./Space/RideChecks.ps1 -Tag Controls -Only 'StagMenu,WhaleMenu,PodMenu,TurtleMenu,MantaMenu,EgretMenu,Menu27,Motion27,Spine27,Hands,EstuaryMenu,ForestMenu,ReefMenu,Seat,Calm,Turn'
./Space/Habitats.ps1 -Tag Wildlife
./Space/Survey.ps1 -Tag Comparison
./Space/FinalViews.ps1 -Tag Images -WithReference -Old Vista -Resume
./Space/Sheet.ps1 -PCOnly -Old Vista -New Images -Ride Controls -Previous Summit
./Space/Flight.ps1 -Tag ImagesCut -Site 1 -Mono -Shots -Column -Neutral -Grade 2 -Hz 72 -Frames 1007 -Width 1440 -Height 810 -NoDeck
./Space/Flight.ps1 -Tag NeoCol -Source ((Resolve-Path ../Reference028).Path) -Site 1 -Mono -Shots -Column -Neutral -Grade 2 -Hz 72 -Frames 1007 -Width 1440 -Height 810
python -B Space/NeoColumns.py --neo NeoCol --space ImagesColumn --out Emu1
./Space/Plates.ps1 -Tag Emu1 -NoSound
python -B Space/TextureAudit.py Emu1 --runtime ../Proof/Emu1/Plates/Plates.log
python -B Space/AtlasQuality.py Emu1
python -B Space/Lineage.py Emu1 --runtime --source ../Reference028 --inputs ../Trace/Merge28/shader
./Space/Measure.ps1 -Tag Emu1 -NoSound
python -B Space/CloudAudit.py Emu1 --pc Images --android Emu1
./Space/Inspect.ps1 -Tag Emu1 -NoSound
./Space/Proof.ps1 -Tag Emu1
./Space/Measure.ps1 -Tag Emu2 -NoSound
./Space/Measure.ps1 -Tag EmuLegacy -NoSound -LegacyIce
./Space/SiteTrials.ps1 -Tag Emu1 -Windows 8 -NoSound
./Space/Measure.ps1 -Tag Emu3 -NoSound
python -B Space/MemoryCheck.py --tag Emu1 --more Emu3
python -B Space/CloudEntry.py Emu1 Emu2 Emu3
python -B Space/Parity.py Evaluation --only $groups --emu S4 S4Warm Emu1 Emu2 Emu3
python -B Space/GradeBands.py Emu1 Emu2 Emu3
python -B Space/Headroom.py --pc Evaluation --runs Emu1,Emu2,Emu3 --reserve .20
python -B Space/BurstAudit.py --tag Evaluation
python -B Space/Report.py --pc Evaluation --ride Controls --runs Emu1,Emu2,Emu3 --sites Emu1 --second Reverse
# 如果已有 ReefAudit 的同版结果，可以加参数 --reef Shelf1 保存逐段对照
```

A/B、Eyes/EyesB、HighEyes/HighEyesB 各自调换运行顺序。第一组为 2304 × 1268，另两组为 3072 × 1536，最后一组使用高画质档。Pooled.csv 直接合并两次的帧时间样本求分位数。Focus.csv 也合并了按相反顺序跑的两个定点样本。Sheet.ps1 的可选参数 Previous 用于和已有 1.0.6 机位对照，Summit 为本机旧数据标签。编辑器专用 Match104 只在配对航线复现旧版的速度与骑乘视角，Live 使用当前版本的真实速度。桌面 D3D12 ES3.1 立体预览用于比较相对开销，固定 72 Hz 模拟步长与实测帧率是两个量。模拟器内的 Android 帧间隔由应用记录。SiteTrials 对 18 个地点各取八段互不重叠的 120 帧窗口，首段单列。FreeSummary 内的后续帧率按各窗口时间合并，窗口日志来自 XR_NEO_FLIGHT。PICO OS 6 以 Pico XRRuntime 运行工程。手部测试使用合成关节轨迹。三者都不能替代 Space Pro 真机的追踪、双眼舒适度与长时温度测试。

录制时保持本机模拟器已启动。图像与视频输出至分支外的 Delivery，Android 录屏只截取本游戏。请按实际飞行速度核对 Highlights.ps1 的镜头时间。

```powershell
./Space/Record.ps1 -Tag Emu1 -Scene Tour -Seconds 177
foreach($scene in 'Reef','Glacier','Ocean','Lake','Marsh','Valley','Spring','Orbit','Grove','Estuary','Stag','Whale','Pod','Turtle','Manta','Egret','Waterfall'){
    ./Space/Record.ps1 -Tag Emu1 -Scene $scene -Seconds 8
}
./Space/Highlights.ps1 -Tag Emu1
./Space/Sheet.ps1 -Android Emu1 -MobileOnly
```

## 核对交付包

TextureAudit、AtlasQuality 和运行日志使用同一个已安装版本。传入 release.json 中的 tag。先用 PackageMips 核验 IoStore 内 48 张贴图的第 0 层，然后用 RockDetail 检查四张同源 4K 材质中细节密集的区域。

```powershell
$mark=(Get-Content ../Delivery/release.json -Raw|ConvertFrom-Json).tag
python -B Space/PackageMips.py $mark
python -B Space/RockDetail.py $mark
```

## 指标范围

相同 PC 源图只在 TextureAudit 中计分。它读取 Android 烘焙后的最高分辨率有效载荷，以 UE 自带的 ASTC 解码器还原，按 8 × 8 窗口统计 RGBA 各通道的 SSIM。AtlasQuality 另行比较移动图集和各自的 TGA 输入，排除常量通道。两个统计分母不同，均不能当作游戏整体观感百分比。Plates.ps1 在录制前校验模拟器上 base.apk 的 SHA-256。Lineage 检查 Neo 来源，手部代码只统一宏名与换行。NeoColumns 检查固定机位，CloudAudit 检查同一版本开关近云后的差异。

Headroom 从单次完整飞行的帧序列逐帧滑动，分开列出包含和跳过首 120 帧的最慢 120 帧、最慢 1 秒与最慢 5 秒。模拟器的等待时间保留原值。PC 的余量列把吞吐乘以 0.80。Reserve 中的增益是相对 Neo 0.22 真机的假设有效吞吐，按相同航段的配对成本平移。推算不能替代设备实测，尤其不能据此承诺真机最低帧率。

1.0.13 将 Android 的纹理流送池上限从 1024 MiB 调为 1280 MiB。游戏不主动占满上限。开发包每 120 帧在测试和记录模式下采样一次 IStreamingManager 的 GetMemoryOverBudget。MemoryCheck.py 交叉检查日志与顶部红字。streaming_required_bytes 是可流送部分的需求，rhi_textures_mib 是 RHI 的固定纹理和流送纹理计数合计，两者都不代表整个应用内存。纹理池包含游戏之外的引擎资源。

GradeBands.py 按 XR_BUDGET22 和 XR_FINISH 事件统计各档实际持续秒数。BurstAudit.py 单独读取三次 Neo 0.22 头显帧间隔，保留每次实测最慢 5 秒的工作组合，按与全程相同的校准比例做压力推演。该窗口固定在旧设备的时间轴上，估算的是重复这一段工作时的处理能力。新设备上的最低帧率必须另测。


## 跨平台材质检查

桌面工程在上次打包后更新过资产。为避免把旧 Windows 版本和新 Android 版本混作一组，脚本将当前桌面端的五个共用 uasset 复制到本分支外的独立烘焙目录，Windows 和 Android 两侧分别核对源资产和安装包摘要。它不修改桌面工程。下面的命令会启动一次本地 Windows Cook 并解包 APK，不要和性能测试并行执行。

~~~powershell
./Space/WindowsProof.ps1 -Tag S21
python -B Space/DesktopGrade.py S21
~~~

WindowsPair.csv 比较最高层，WindowsMips.csv 按层级保留两边的格式、原始载荷哈希、误差和分通道 SSIM。低于 8 像素的层级只比较绝对误差。不要把这些指标换算成整体画面的相似度。

## 完整桌面场景与移动预览

首批水面参考图的文件名带有 iso_sand 前缀，会触发 PC 拍摄程序隐藏 Habitat 层，保留作排查用途。正式对照另用独立摄影工程。IslandPC.ps1 只复制桌面工程的配置、内容与原生编辑器模块，重用原始镜头参数，另补 12 个低空、海洋与云层镜头。PC 和移动预览都拿掉了骑乘前景。两者均以 1600 × 900 固定镜头输出。Android 设备截图和移动预览必须分开标注。

~~~powershell
./Space/IslandPC.ps1 -Tag WitnessRepeat -StageOnly
./Space/IslandPC.ps1 -Tag WitnessRepeat
./Space/IslandStudy.ps1 -Tag WitnessRepeat -Resume
~~~

原始审核记录在 Analysis/Witness21。复查现有图片使用 IslandStudy.ps1 -Tag Witness21 -Review。IslandBoard.ps1 和 FieldGuide.ps1 会重写交付目录中的对照图，需要输出正式图时再调用。FieldGuide.ps1 比较两个安卓包的观兽点，读取两份应用的启动日志，核对六处位置与朝向。

## 同一进程内换景

主岛、海底和轨道入口均使用 XR_World。选择目的地时保留 OpenXR 的双眼缓冲、输入模式和已加载的全岛地形，重新放置龙并重设水下状态、倾角与预测方向。每次从菜单跳到地表或水下，首次显示前只同步补齐眼前最关键的一块地形。水帘洞的顶壁位于格子 (22,3)，与入口所在格不同。普通飞行只在已就绪的异步任务中按视线和距离排序，每帧上传次数保持原上限。

正式入口先显示启程菜单。直接计时启用 -XRDirect，启动和资源初始化会进入前 120 帧。Measure.ps1 的 -FromPanel 选项仅在本地 5580 模拟器测试进程中启用 Android.EnableHardwareKeyboard，核对焦点和菜单后发确认键，并从解除暂停开始计时。关节回放走另一条测试路径。CabinPlayback.ps1 在手指识别前输入动作样本，随后由游戏内逻辑选择菜单。VisitStops.ps1 连续选择 19 处目的地，仅检查换景与画面，不能用来证明手势识别准确率。

## 复查本版记录

所有证明文件都留在分支外。使用已有记录检查时在 Branch 下运行以下命令，不会启动模拟器。重新录制需使用新标签，避免混用不同 APK。VolumeSlices.py 还会读取当前的 ASTC 烘焙缓存，校验最高层与签名包内的哈希吻合。

~~~powershell
python -B Space/CabinAudit.py S21
python -B Space/TravelAudit.py S21
python -B Space/PanelStart.py S21
python -B Space/EyeScale.py S21Native S21Control S21NativeRepeat
python -B Space/Repeatability.py S21
python -B Space/SpikeContext.py S21
python -B Space/VolumeSlices.py S21
python -B Space/GraphicsBudget.py Dawnwing
python -B Space/ScaleSpots.py Dawnwing
~~~

ResolutionSites.csv 中，S21 是首测。S21Native 与 S21Control 先后使用模拟器每眼 1920 和 1536 的缓冲。重新启动模拟器后，S21Fresh、S21FreshNative、S21Return 依次以 1536、1920、1536 重跑，其中最后一次只复测蝠鲼和海豚。重启前后均使用默认动态档位策略。PC 端另用 ScaleSpots.ps1 在林地和蝠鲼水域固定镜头和仿真步长。保守档和高画质档分别按每眼 1536、1920、1920、1536 顺序测试。PC 实测 GPU 时间只说明主机在该工作量下的余量。
