# 蛇类运动数据的取样、拟合与适用范围

## 一、滑翔时的两组波

从俯视图上看，飞蛇的身体主要向左右弯曲。把同一时刻的侧视图拿来比较，上下起伏并不和水平摆动同步。Yeaton 等人通过三维重建发现，飞蛇滑翔时同时存在水平波与垂直波，二者频率约为 1 比 2。[1]

本实验关心两个问题。第一，在一个摆动周期内，身体各段的方向改变多少。第二，若以个体为单位把一条蛇留在拟合之外，从另两条蛇估计的幅度能否解释它的动作。

### 数据与划分

原始资料来自 Socha 实验室公开的[实验数据目录](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/tree/master/Experiments/Data)。每份轨迹对应一次滑翔。采用作者已经补点的 Qualisys 文件，标称采样率 179 Hz，仍有少量缺测。下表的缺测数按“某一帧中的某个标记点至少缺一个坐标”计数。

| 记录 | 个体 | 帧数 | 标记点数 | 缺测点次 | 用途 |
|---|---:|---:|---:|---:|---|
| [205_81](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/blob/master/Experiments/Data/Raw%20Qualisys%20output/205_81_filled.tsv) | 81 | 266 | 15 | 18 | 估计幅度 |
| [308_91](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/blob/master/Experiments/Data/Raw%20Qualisys%20output/308_91_filled.tsv) | 91 | 268 | 15 | 47 | 估计幅度 |
| [605_95](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/blob/master/Experiments/Data/Raw%20Qualisys%20output/605_95_filled.tsv) | 95 | 244 | 14 | 54 | 留出比较 |

另取作者的 [36 次滑翔汇总表](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes/blob/master/Experiments/Data/COD_36_paper_trial.csv)，去掉个体 95 的全部记录。其余 26 次试验中，垂直与水平时间频率之比的中位数为 2.037，空间频率之比为 1.908，水平波每吻肛长约 1.352 个周期。各次试验等权，同一个体的重复记录会影响中位数。

### 计算方法

用相邻标记点的三维差向量表示身体局部方向。水平角由水平面投影计算，仰角由垂直分量和水平投影长度计算。去除缺测段，展开角度，在每一段分别拟合

```math
q(t)=b_0+b_1t+a\sin(-2\pi f t)+b\cos(-2\pi f t),\qquad A=\sqrt{a^2+b^2}.
```

频率 f 直接采用该次试验汇总表中的 f_theta 或 f_psi。拟合保留常数项和线性趋势。用相邻点距离的时间中位数构造归一化弧长，再将局部角幅 A 插值到九个等距位置。两条拟合记录在各位置取均值。对照方法则用所有位置的平均幅度描述整条身体。

| 角幅平均绝对误差 | 全身使用同一值 | 分九个位置估计 |
|---|---:|---:|
| 水平 | 35.97° | 30.78° |
| 垂直 | 4.74° | 4.25° |

结果以个体 95 的九个位置计算。计算它的参考角幅时已经知道该次试验的频率，所以这个检验只针对幅度随身体位置的变化。它不能检验未知动物的频率、飞行路线或完整三维姿态。两条训练记录中，垂直分量扣除趋势后的逐段拟合优度中位数约为 0.38 和 0.15，单个谐波能解释的变化有限。不同个体的标记间距也不完全一致。

### 从实验数据到游戏动作

龙的主方向来自玩家给定的轨迹。沿轨迹建立局部坐标架，再把水平与垂直摆动叠加到切向上。控制器采用上述频率比和分段角幅，将局部方向的初始相位错开四分之一周期。拟合的角幅乘以可调增益，默认空中增益为 0.255。前颈另有限弯条件。这几项调整服务于观察尺度和操控，不能用来推算真实动物在放大后的运动。

## 二、游泳与侧绕

Fosseries 等人比较了七种蛇的游泳运动，表 2 给出了头部、身体中段及尾部的横向摆幅。[2] 我们取其中的 Natrix helvetica、Natrix tessellata、Laticauda saintgironsi 和 Aipysurus laevis，按物种等权取中位数。三处摆幅依次为 0.0445、0.083、0.124 倍吻肛长，波长中位数为 0.69 倍吻肛长。控制器只取相对变化作为方向摆动的权重。论文测量的是横向位移，游戏输出的是受弯曲约束的方向角，两者不可直接等同。

侧绕采用 Astley 等人所述的正交双波关系，水平与垂直分量同频，相位相差四分之一周期。[3] 侧绕镜头用来检查身体抬起与落下的先后关系。未拟合响尾蛇逐帧数据，也没有求解地面摩擦和接触点锁定。抬首、盘身、甩尾、翻越与龙爪动作均为动画设计。

## 复核

将表中的三份 TSV 和 COD_36_paper_trial.csv 放在同一文件夹，安装 NumPy 后执行下列命令。文件名中的 filled 需保留。脚本只读本地输入，生成一个新的结果文件。

```powershell
python -B fit.py data reproduced.json
```

[拟合程序](fit.py)　[九点系数、各记录摘要和 TSV 校验值](coefficients.json)

## 参考文献

[1] Yeaton I. J., Ross S. D., Baumgardner G. A., Socha J. J. (2020). [Undulation enables gliding in flying snakes](https://doi.org/10.1038/s41567-020-0935-4). *Nature Physics*, 16, 974–982. [作者公开的数据与代码](https://github.com/TheSochaLab/Undulation-enables-gliding-in-flying-snakes)。

[2] Fosseries G. 等 (2025). [Intraspecific and interspecific variations in the swimming characteristics of snakes according to their lifestyle](https://doi.org/10.24272/j.issn.2095-8137.2025.113). *Zoological Research*, 46(6), 1339–1350. [表 2](https://www.zoores.ac.cn/en/article/pdf/preview/10.24272/j.issn.2095-8137.2025.113.pdf#page=5)。

[3] Astley H. C. 等 (2015). [Modulation of orthogonal body waves enables high maneuverability in sidewinding locomotion](https://pubmed.ncbi.nlm.nih.gov/25831489/). *Proceedings of the National Academy of Sciences*. [研究组提供的全文](https://crablab.gatech.edu/pages/publications/pdf/1418965112.full.pdf)。
