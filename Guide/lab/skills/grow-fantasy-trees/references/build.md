# 配方与执行方法

脚本只依赖 Blender 自带的 Python 与 NumPy。用 Blender 5.3.0 验证。示例从技能目录运行，PowerShell 可把 blender 换成实际程序的绝对路径，以 & 调用。工作目录可改，配方、脚本和输出路径一并调整。每次选新的输出目录。

```powershell
blender -b --factory-startup -t 3 --python-exit-code 1 -P scripts/grow.py -- assets/tidecomb.json out/tree-a
blender -b --factory-startup -t 2 --python-exit-code 1 -P scripts/check.py -- out/tree-a --output out/tree-a/check.json
```

已安装 NumPy 和 Pillow 时也可运行 `python -B scripts/check.py out/tree-a`。只迭代形状可在生成命令末尾加 `--views front` 或空的 `--views`。最终检查需要默认三视图。不要把原样例或原工程作为输出目录。

## 修改 assets/tidecomb.json 的副本

| 字段 | 影响 |
|---|---|
| height_m / wind_deg | 源模型总高度（米），整株绕 Z 的朝向（度）。透明卡边界会使导出网格包围盒略大 |
| seed / texture / sprays | 随机种子、贴图边长 256 至 2048 的二次幂、每簇叶扇数 2 至 32 |
| trunk | 按顺序填写 [x,y,z,半径]。局部 Z 向上，示例用接近百米的单位画骨架，最后统一缩放。主干从原点向上长，避免重合点和过急折返 |
| shelves[].base / knots | 从 0 开始的主干控制点编号，后接该侧枝自己的控制点，不要重复起点 |
| radius / depth / count | 每层分枝沿 X 的伸展、Y 的散布、末梢簇数量。总叶扇数是 count 求和乘 sprays |

脚本专门处理分层偏冠树形。更换整类叶形时改 `scripts/spray.py` 的 sprig，维持三角形、颜色和连接点的返回契约。调整根的造型和枝条分布时改 `scripts/grow.py` 的 construct。分支交界为相交曲面，适用于景观模型，未做封闭实体、风动骨骼和碰撞。

## 交付物和检查

- tree.blend 有高低两组。默认只显示 LOW，要查看 HIGH 时在大纲里切换集合可见性和渲染开关。tree.glb 仅含低模，内嵌四张图。
- fan_rgba 是从立体枝叶按局部正交方向逐三角形做深度测试投影得到的颜色与覆盖率。取最前表面法线，编码成 fan_n_gl。保留透明边外的 RGB 扩边，低模使用双面遮罩，阈值 0.45。树皮颜色和法线由周期高度函数生成，未做整树高模投射。法线约定为 +Y。导入采用相反约定的材质时检查绿色通道，避免重复翻转。
- mesh.json 记录展开实例后的三角面数和回读高度。三组 source 与 lod PNG 共用相机，lod 渲染来自实际重导入的 GLB。check.py 检查容器、切线、UV、贴图、非退化三角形、裁切与遮罩。按 alpha 至少 0.5 的像素计算交并比和面积漂移。示例阈值分别为 0.88、8%，可用 --min-iou 与 --max-area-drift 改动，先定验收目标再生成。
- 远处轮廓合格后再检查近距离与斜视。复核细节时关注叶簇根部浮空、重复扇形、交叉穿插和透明边的暗圈。没有做目标引擎检查时只报告 Blender 结果。
