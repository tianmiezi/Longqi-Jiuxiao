# 长躯生物的运动控制

![PC 版龙首侧前方实机画面](proof/v2/Profile-UE5.png)

[游戏实录](proof/v2/PC-flight.mp4)　[第一人称](proof/v2/PC-eyes.mp4)　[十组动作的离线回放](proof/v2/Longqi-Studies.mp4)　[数据来源与拟合误差](fit/README.md)

## 动作设计

龙从水面钻出来的时候，头和尾巴之间隔了几十米。如果只根据龙头的位置决定整条身体应该游泳还是飞行，头刚离开水面，尾巴便跟着切换。玩家看到的是一次突然上跳。把切换时间拉长，只会把全身同时改变姿势的过程放慢。

我们把水面判断交给每一个关节。用一个已知条件的例子检查，龙身长 74 米，龙头从水面以上 10 米处沿斜线下潜，水平速度为每秒 18 米，垂直速度为每秒 9 米。关闭主动摆动，水面保持水平。头、中段和尾端的入水时刻分别为 1.12、2.95 和 4.79 秒。三处读数的间隔与半个身长除以沿程速度相符。

转弯可以用同一个思路处理。记录龙头走过的折线，向后量出各关节到头部的距离。在这条基准线上叠加身体自身的运动。向上翻越时，上一节的上方向沿曲线依次传递，避免经过竖直方向时左右突然对调。最后约束相邻关节的角度，再按固定间距重建位置。因此急弯中允许身体略微偏离龙头走过的线。

盘身的处理有所不同。早期方案让整条脊柱同时增加曲率。头虽然停着，尾尖却能在短时间内扫过很长的弧线。改为从尾梢开始，限制每秒有多长的身体卷进来。重新起飞时，把盘好的姿态记成一段已有轨迹。头部先离开，尾段仍沿着原来的曲线移动。

## 回放索引

| 片段起点 | 动作 | 观察位置 |
|---|---|---|
| 00:00 | 抬首 | 头部锚点及前颈 |
| 00:03 | 贴地游走 | 平面内的弯曲如何向后传递 |
| 00:06 | 侧绕 | 侧向弯曲和局部抬起的先后关系 |
| 00:09 | 游泳 | 中段和尾段的横向摆幅 |
| 00:12 | 滑翔 | 水平与垂直方向的波动频率 |
| 00:15 | 掉头 | 前身折返时，后半身仍在向前 |
| 00:19 | 纵向回旋 | 翻过最高点时背腹方向是否连续 |
| 00:23 | 盘身与起飞 | 收拢由尾端开始，释放由前段开始 |
| 00:29 | 左右甩尾 | 从腰部向尾梢传递的两次脉冲 |
| 00:33 | 入水与出水 | 直线标出平均水位，实际判断另计小幅起伏 |

动画由游戏工程导出的龙身和鬃毛重新绑定生成。龙身 655,014 个三角面，鬃毛 131,288 个。示意片用 75 个脊柱骨骼和 4 个四肢骨骼驱动原网格，爪部收放单独编排。模型颜色来自原始顶点色，眼睛和光照在 Blender 内重建。引擎材质、流体、脚掌接触和自碰撞均未在此复现。镜头有跟随和缩放，不宜从画面像素反推世界速度。

## 接口

[LongBody.hpp](include/LongBody.hpp) 只依赖 C++17 标准库。控制器在角色存续期间保存运动历史。输入为模拟头部锚点的世界位置，单位米。头显单独转动时，视线可以改变，轨迹无需跟着改变。

```cpp
#include "LongBody.hpp"
using namespace longbody;
struct Mount {
    Controller body;
    void begin() { body.reset({0,0,10}, {1,0,-.5}); }
    void tick(V head, double dt, bool fire) {
        if (fire) body.flick(-1.); // 仅在触发沿调用一次
        Drive d{head,dt,false,1.,Gait::Auto,0.};
        if (body.update(d, [](V p){ return p.z; }) == Result::invalid) return;
        auto hind = body.socket(46.75);
        auto tip = body.socket(body.settings().length);
        // 读取 hind、tip 的 p、forward、up 和 wet，转换到目标骨骼空间。
    }
};
```

- 使用 X 前、Y 右、Z 上的局部基准。若 UE 工程使用厘米，传入前换算成米。原点变化时保持输入连续。传送和换图可显式 reset。
- Auto 依据各点的有符号水面高度混合滑翔和游泳。Glide、Swim、Crawl、Sidewind、Watch 可单独指定。Legacy 保留第一版轨迹偏移公式。Drive 的最后两个字段为动作类型和侧倾弧度。rollAt 返回传至指定关节的倾角。
- 盘起时固定模拟头部锚点并将 coil 设为 true。重新移动即可退出。甩尾的左右由 flick 的正负号决定。前颈 9 米的最大曲率为 0.079 弧度每米，身体其余部分逐渐放宽到 0.204。
- 默认 149 个关节，间隔 0.5 米。extraTail 从原始弧长 49 米处开始生效。挂点以原始弧长查询，前后爪分别在 6.5 和 46.75 米。configure 会清空历史，不宜逐帧调用。
- 轨迹回放器提供十条样例输入，见 [Director.hpp](examples/Director.hpp)。控制器按头部位置计算姿态，不能替代角色导航和碰撞系统。

## 构建与复核

在本目录运行。多配置生成器的可执行文件一般位于 build/Release。

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/poses.exe poses.bin
```

两组测试共 44 项检查。[第一组](proof/v2/baseline.txt)覆盖基础几何、转弯、过水和加长尾段。[第二组](proof/v2/verification.txt)覆盖新增动作、侧倾与模式切换。以相同头部轨迹重放，甩尾前后尾尖位置的最大差值为 10.40 米，距头 9 米的挂点差异低于测试容差。30 Hz 与 120 Hz 的比较只针对各路线结束时的姿态。

动作文件按帧、关节排列。每个关节记录 8 个小端 float32 数值，依次是位置三分量、上方向三分量、入水权重及侧倾角。每秒解算 120 次，每五步输出一帧，37 秒共 888 帧。

如有项目原始网格，将 XRMakeCommandlet 导出的 Dragon.bin 和 Mane.bin 放在同一个目录。以下命令以 Blender 5.3 为例。输出目录须为新目录。公开工具包不包含这两个网格文件。

```powershell
blender -b --factory-startup --python-exit-code 1 -P examples/dragon.py -- XRExport review --motion poses.bin
blender -b review/Longqi.blend --python-exit-code 1 -P examples/render.py -o '//film/f_' -a
ffmpeg -n -framerate 24 -start_number 1 -i review/film/f_%04d.png -vf "ass=examples/shot-list.ass" -c:v libx264 -crf 15 -pix_fmt yuv420p motion.mp4
```

研究数据、三篇文献、拟合步骤及限制见[取样说明](fit/README.md)。
