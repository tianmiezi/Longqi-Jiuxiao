# 版本和验证记录

本次发布保留两套独立的安卓工程。安装任意一套即可。以下表格用来核对文件，性能记录按实际采集版本单列。

| 项目 | Neo | Space |
| --- | --- | --- |
| 目标 | PICO Neo3 | PICO Space Pro |
| 分支 | [main](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/2f3ac8f337c6ea08641f498861be96d2b891acce) | [space-pro](https://github.com/tianmiezi/Longqi-Jiuxiao/tree/space-pro) |
| 版本名与内部编号 | 0.35，35 | 1.0.25，125 |
| Android 包名 | `com.longqi.jiuxiao.complete` | `com.longqi.jiuxiao.space` |
| 字节数 | 1,706,271,155 | 1,851,902,169 |
| 构建输入文件数 | 17,904 | 17,921 |
| 选景入口 | 27 | 28 |
| 文件清单 | [Neo 工程摘要](evidence/neo.json) | [Space 工程摘要](evidence/space.json) |

[GitHub Release](https://github.com/tianmiezi/Longqi-Jiuxiao/releases/tag/yulongyou-neo-0.35-space-1.0.25) 附两个 APK、原图压缩包、`release.json` 和 `SHA256SUMS.txt`。两份安装包为 Android ARM64 Development 构建。APK 内置资源。Neo 以构建时的源码提交为准。主分支后续增加的文档不参与打包。发布页自动提供的源码压缩包只跟随标签所指向的提交。

| 文件 | SHA-256 |
| --- | --- |
| `Longqi-Complete-arm64.apk` | `ed830534c25ede6ad34257747884f02e9b4d59cb1305b2a3f48053c1c3554ca1` |
| `Longqi-Space-1.0.25-arm64.apk` | `c0f1f523bd100546b7b34c3c9859007bf9ab66527452beb2e14f7621a6c073ca` |

内容计数按这两个工程的菜单入口列出。导览、上一级和「更多地点」不计。两套工程均需另备 PICO OpenXR 6.0.0 插件，具体见[构建说明](build.md)。

### 哪些材料可以说明这次发布

- 最终交付按文件、构建记录、包名、版本号、签名与 Git 提交对应。发布前未另开新一轮头显试飞。已有的头显与模拟器记录只说明其标注版本的观察结果。
- [Neo 0.34 与 Space 1.0.24 的包信息](evidence/1.0.24/android.json)中分别保存了签名指纹及与各自早期版本的对比。该轮亦核过[两项 OpenXR 着色器](evidence/1.0.24/shaders.json)和[五张地表纹理](evidence/1.0.24/Surface-24.json)。[Neo 树形与菜单](evidence/1.0.24/content-neo.json)和[Space 树形与菜单](evidence/1.0.24/content-space.json)给出两版本的对应编号。每个文件中的 56 个树形是模型变体数量。
- [Neo 0.33 的桌面移动预览](evidence/neo-desktop-033.json)包含海面、龙宫、月面和远眺。无实体头显。较早的 Neo3 记录保存在[设备数据表](lab/docs/Neo3-phases.csv)里。尚无本次参赛包在 PICO 4 Ultra、Space Pro 或 Neo3 上连续运行半小时的完整记录。

### Space 安卓包在官方模拟器中的表现

使用 PICO 官方模拟器的 OpenXR 运行环境，双眼缓冲各 1,536 × 1,536。每约 8.5 秒观察一次前台状态和飞行记录，应用自行保存帧间隔。完整计时段可包含重新开始导览的开销。表中数据仅对已写完的 CSV 合并计算，停表时尚未写完的最后一段未计入帧率。

| 版本 | 观测时长 | 间隔条数 | 平均 FPS | P95 | P99 | 最长间隔 | 大于 100 ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.0.23 | 30 分 12 秒 | 99,734 | 58.78 | 18.37 ms | 25.03 ms | 473.68 ms | 36 |
| 1.0.24 | 15 分 46 秒，提前停止 | 54,539 | 58.47 | 19.91 ms | 26.53 ms | 196.79 ms | 5 |

**1.0.23**　同一进程中有 9 次完整导览结束标记，210 个观察点均保持前台且飞行记录在推进。另有九个月面起点及其他四处选景的逐点检查。逐点截图来自单独启动的场景，不计入连续时长。[连续记录](evidence/1.0.23/continuous.json) · [前台观察](evidence/1.0.23/heartbeat.csv) · [分段统计](evidence/1.0.23/performance.json) · [各段摘要](evidence/1.0.23/windows.json)

**1.0.24**　首次启动时手势权限提示中断了导览。模拟器保持手势未授权，在菜单选「继续飞行」，观察从恢复后开始。110 个观察点均在前台且日志推进，共收集 5 份完整 CSV。5 次超过 100 毫秒的间隔中，4 次出现在重新开始导览时，1 次在主岛。按要求提前结束，所以本次没有完整的 30 分钟结论。[部分记录](evidence/1.0.24/partial.json) · [前台观察](evidence/1.0.24/heartbeat.csv) · [原始采样](evidence/1.0.24)

这两组记录的授权状态、启动过程和采样时长有差异。不能据此断定后一版更流畅。60 Hz 只是计算超时次数的参考。帧间隔包含调度与等待，无法直接换算为头显实际呈现帧率，也无法推出 Space Pro 的最低帧率或发热水平。

### 复核路径

[分段统计工具](tools/README.md)可直接读取[示例](evidence/example.csv)，生成与[保存的报告](evidence/example.json)相同格式的结果。工具还包含对不同硬件进行配对测量的办法。若有同设备、同路线、同档位的记录，欢迎按[设备反馈说明](lab/docs/设备反馈.md)提供脱敏摘要。

[作品说明](introduction.md) · [操作说明](play.md) · [开发记录](development.md) · [返回首页](README.md)
