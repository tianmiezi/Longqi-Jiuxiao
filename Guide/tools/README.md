# 怎样用一段飞行比较两个版本

最初，我们尝试用旧版头显与电脑的耗时比推算下一版。对 Neo3 0.20，全程预计 29.95 FPS，实测约 42.61 FPS。单看穿云，预计 22.44，实测约 51.60。这组偏差给出的经验很直接。换了云层算法、眼缓冲和飞行路线，原来的折算关系就可能失效。[历史估计](../lab/docs/Neo3-020.csv)和[原始分段统计](../lab/docs/Neo3-phases.csv)保留了缺失项。

现在把两个问题分开。电脑可以很快找出哪段变慢。要估计目标头显可能慢多少，还要在同一台设备上积累配对路线。

## 从一段真实记录开始

用 Python 3.10 以上版本即可，统计脚本只用标准库。在本目录执行下列命令。样本来自 1.0.24 在 PICO 官方模拟器中同一次连续运行的第二段完整计时窗口。60 Hz 是此示例的比较预算。

```powershell
python -B flight_report.py report ../evidence/example.csv --platform emulator --build 1.0.24 --route full-loop --hz 60 --out my-sample.json
python -B -m unittest -v test_report.py
```

输入必须包含 `segment,dt_ms` 两列。每一行记录上一个阶段和随后的帧间隔，单位为毫秒。总帧率按有效间隔数除以总秒数计算。P95 把数据从小到大排列，在 `(n−1) × 0.95` 处线性插值。输出包含超出一个周期、两个周期及 100 毫秒的次数，另列最大的八个间隔及其前后场景。等于预算的帧不计入超限。

例如只看全程平均值，就很难找回从海里出来时那一下停顿。可先查 `largest_intervals`，按行号回到 CSV，再看周边几帧是否跨过了阶段边界。大于一个周期的帧间隔可能包含调度和等待，不能直接换算成掉帧。设备合成帧率与实际呈现间隔还需要单独测量。

## 在电脑上做迭代筛查

1. 固定路线、视角、渲染尺寸、动态档位、画质、启动方式和游戏时间步长。单独标记首次进入与再次飞过的状态。不要把录屏混入计时。
2. 前后版本交替运行。分段对比应用帧间隔和可取得的 CPU、GPU 时间。若只记录了帧间隔，就不要把全部差异解释成显卡耗时。
3. 单独检查最慢的区段和跨界时刻。相同平均帧率下，穿云时的一次长停顿仍然会影响骑乘。
4. 一旦改动眼缓冲、渲染器、云体算法、场景结构或设备散热条件，重新采集配对数据。每台头显和画质档位分开建组。

## 有配对数据后再试估计

每组先用 `report` 生成一条 `host` 和一条 `neo3` 或 `space-pro` 记录。组内构建标签、路线标识、目标刷新率要一致。路线标识应包含画质档、眼缓冲及冷暖状态。两组以上独立记录才可运行示例。以下文件名是格式示意，仓库没有用模拟器冒充 Space Pro 的配对数据。

```powershell
python -B flight_report.py estimate candidate.json --target space-pro --pair host-a.json device-a.json --pair host-b.json device-b.json --out estimate.json
```

对每个阶段，取配对头显 P95 与主机 P95 的比值。用比值的中位数乘候选主机 P95 得到参考量，用最小和最大比值形成已观察范围。最保守的已观察余量为目标周期减去范围上界。少于 120 帧或两秒的片段不参与换算。重复记录、目标设备不符、将测试记录混入样本，工具都会拒绝。

样本范围不是预测置信区间，不能据此承诺最低帧率。建议把一个完整的新构建留作盲测，按阶段公布预测与实测的绝对误差。如果误差大于一次改动带来的收益，就暂时只用电脑查找退化。不同芯片的标称算力比不能替代配对记录。

## 在本机复查连续飞行

[emulator_check.py](emulator_check.py) 只读取官方 PICO 模拟器正在运行的游戏、安装包摘要和记录。先按[构建维护](../build.md)启动一轮循环导览。新安装的模拟器可能会先显示手势授权对话框。按需要完成系统选择，若回到暂停菜单，请选「继续飞行」。看到导览已经在动，再开另一个终端执行下列命令。端口、工具路径应按本机修改，输出目录须为新目录。

```powershell
python -B emulator_check.py --adb E:\DVR\Sdk\platform-tools\adb.exe --port 5580 --code 124 --out D:\Flight\Run24 --seconds 1810
```

脚本核对设备类型和应用版本，计算已安装 APK 的 SHA-256，再开始计时。每隔约 8.5 秒检查游戏是否仍在前台、进程是否相同、飞行日志是否前进。每轮结束保存原始 CSV。最后一轮没有飞完的部分只参与前台和进程检查，不用来计算帧间隔。每一次读取都有超时。程序退出、失焦、连续三次日志停滞或出现指定错误时，测试会失败。

完整运行结束后，可以用 [audit_session.py](audit_session.py) 汇总各段原始记录。实际安装包的摘要由 [verify_release.py](verify_release.py) 生成。`--out` 指向尚不存在的新目录。运行被提前中止时，缺少结束标记和最终摘要，不能把片段当成完整记录。

```powershell
python -B audit_session.py D:\Flight\Run24 --expect ../evidence/1.0.24/space.json --out D:\Flight\Report24
```

以上用 1.0.24 演示。对 1.0.25 使用 `--code 125`，将预期清单改为 `../evidence/space.json`。比对 `summary.json` 的 `apk_sha256` 与对应的[安装包清单](../evidence/space.json)，再对 `lap-*.csv` 运行本页的分段统计。这里使用模拟器自动导览，输入延迟、姿态稳定性、眩晕感受和头显发热仍需实际佩戴检查。

## 校验材料与发行包

- [verify_release.py](verify_release.py) 读取干净检出目录与分发 APK，按 Git 树顺序核对构建文件并生成摘要。对每个相对路径拼接一个零字节和文件 SHA-256 的原始字节，再对全部结果做 SHA-256。统计 Build、Config、Content、Plugins、Source 及 WildCape.uproject。先核验检出文件与 Git 记录一致，再核验分发 APK。结果不能单独证明二者具有可复现的字节级构建关系。
- [count_content.py](count_content.py) 按本次两个版本的菜单代码对照可选地点及对应编号，排除导览和翻页。树形从 APK 中读取，检查 CRC、索引边界及其与检出文件的字节一致性。此脚本只支持本次菜单结构，结构变更后需要重新审查。
- [rock_match.py](rock_match.py) 依赖 Space 仓库内的二进制读取器及 Windows 版 UnrealPak。将 APK 内五张最高层纹理与已存的 Android 记录比对。旧 Windows 对照来自同源烘焙实验，工具只在 Android 端字节一致时列出其参考值。

```powershell
python -B verify_release.py D:\Flight\Branch D:\Flight\Delivery\Longqi-Space-1.0.25-arm64.apk --expect ../evidence/space.json
python -B verify_release.py D:\Neo\Project D:\Neo\Delivery\Longqi-Complete-arm64.apk --expect ../evidence/neo.json
python -B rock_match.py D:\Flight\Delivery\Longqi-Space-1.0.25-arm64.apk --unrealpak E:\DVR\UE57\Engine\Binaries\Win64\UnrealPak.exe --temp F:\FlightTemp --report surfaces.json
python -B count_content.py D:\Flight\Branch D:\Flight\Delivery\Longqi-Space-1.0.25-arm64.apk --unrealpak E:\DVR\UE57\Engine\Binaries\Win64\UnrealPak.exe --temp F:\FlightTemp
python -B count_content.py D:\Neo\Project D:\Neo\Delivery\Longqi-Complete-arm64.apk --unrealpak E:\DVR\UE57\Engine\Binaries\Win64\UnrealPak.exe --temp F:\FlightTemp
```

如果能在 Space Pro 上实际飞一遍，欢迎按[设备反馈说明](../lab/docs/设备反馈.md)提供脱敏数据。反馈将用于后续工具校准，参赛包和已提交版本保持不变。

[返回项目首页](../README.md)
