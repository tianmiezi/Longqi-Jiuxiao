# -*- coding: utf-8 -*-
"""Write the local Chinese evidence note from signed build metadata and measured rows."""
from pathlib import Path
import csv,json,math,statistics,hashlib,re
from Compare import root
from Headroom import load
from Report import sha
import argparse
def destination():
    arg=argparse.ArgumentParser()
    arg.add_argument('--milestone',type=int,default=0)
    choice=arg.parse_args()
    return root/'Delivery' if not choice.milestone else root/'Builds/Milestones'/('%d-Delivery'%choice.milestone)
target=destination() if __name__=='__main__' else root/'Delivery'
data=target/'性能数据'
def read(k):return load(data/(k+'.csv'))
def number(k,v):return float(k[v])
def fmt(x,n=2):return f'{x:.{n}f}'
def table(names,rows):
    def line(row):return '| '+' | '.join(map(str,row))+' |'
    return '\n'.join([line(names),line(['---']*len(names)),*(line(row) for row in rows)])
def one(rows,**conditions):
    found=[r for r in rows if all(r[k]==v for k,v in conditions.items())]
    assert len(found)==1,(conditions,len(found))
    return found[0]
def save(p,s):
    (target/p).write_text(s.rstrip()+'\n',encoding='utf8')
def verify():
    meta=json.loads((target/'release.json').read_text('utf-8-sig'))
    observed=json.loads((data/'Installed.json').read_text('utf-8-sig'))
    assert meta['sha256']==observed['sha256'].upper()==sha(target/meta['apk'])
    assert meta['version']==observed['version']=='1.0.21'
    return meta
def keyframes():
    timing=read('Pacing')
    runs=[r for r in timing if r['device']=='PICO-Emulator' and r['skip']=='0']
    assert len(runs)==3
    labels=['首轮','第二轮','切换 18 个起点后']
    grade=read('GradeBands')
    flight=[]
    for nm,r in zip(labels,runs):
        after=one(timing,tag=r['tag'],skip='120')
        row=one(grade,run=r['tag'])
        assert number(row,'target_hz')==60.
        flight.append([nm,r['intervals'],fmt(number(r,'fps')),fmt(number(r,'p95_ms')),fmt(number(r,'p99_ms')),fmt(number(r,'min5s_fps'),1),fmt(number(after,'min5s_fps'),1),fmt(number(after,'min1s_fps'),0),fmt(number(after,'max_ms'),1),fmt(number(row,'full_pct'),1)+'%'])
    overall=table(['全程计时','间隔数','平均 FPS','P95 毫秒','P99 毫秒','最慢 5 秒 FPS','首段后最低 5 秒 FPS','首段后最低 1 秒 FPS','首段后最长帧 毫秒','高画质时间占比'],flight)
    entry=read('CloudEntry')
    assert {e['tag'] for e in entry}=={r['tag'] for r in runs}
    events=read('Hitches')
    firsts=[]
    for name,r in zip(labels,runs):
        h=[e for e in events if e['run']==r['tag']]
        large=[e for e in h if number(e,'dt_ms')>100]
        if len(large)<10:
            desc='、'.join(f"第 {e['frame']} 帧 {float(e['dt_ms']):.1f} 毫秒" for e in large) or '无'
        else:desc='共 %d 次，见逐帧记录'%len(large)
        firsts.append(f"- {name}超过 100 毫秒的间隔为{desc}。")
    peaks='、'.join(fmt(number(one(entry,tag=r['tag']),'interval_ms'),1) for r in runs)
    ice=read('IceBudget')
    baseline=one(ice,method='baseline')
    active=[one(ice,tag=r['tag']) for r in runs]
    pic=read('IcePixels')
    assert len(pic)==9 and all(d['method']=='prebuilt' for d in active)
    assert all(abs(number(x,'worst_first_second_ms')-number(one(entry,tag=x['tag']),'interval_ms'))<.01 for x in active)
    cpu='、'.join(fmt(number(t,'function_ms'),3) for t in active)
    paragraph=f"""
## 进入云层时的冰川切换

同一安装包额外执行一次旧版冰川构造路径。沿相同航线升至约 {number(baseline,'switch_height_m'):.0f} 米，旧路径在游戏线程中构造并提交冰川网格，函数耗时 {number(baseline,'function_ms'):.3f} 毫秒。新版把网格预先烘焙，飞行时只切换显示。三次函数耗时分别为 {cpu} 毫秒。

从云层段开始算，第一秒内最慢的单帧，旧路径为 {number(baseline,'worst_first_second_ms'):.1f} 毫秒，新路径三次分别为 {peaks} 毫秒。函数计时和整帧间隔有重叠，不能相加。前者只计游戏线程的局部耗时，不能用于推算单独的体积云 GPU 开销。旧路径只有一个同包对照样本。

远近三个视点各取三帧，在相同的桌面移动预览中比较旧网格和预烘焙网格。九组画面的平均绝对差最高为 {max(number(v,'rgb_mae_255') for v in pic):.3f} / 255。

[切换计时](性能数据/IceBudget.csv)　[画面对比](性能数据/IcePixels.csv)　[对照逐帧数据](性能数据/IceLegacyFrames.csv)　[入云记录](性能数据/CloudEntry.csv)"""
    firsts.append(paragraph)
    return overall,'\n'.join(firsts),timing
def desktop_cook():
    win=read('WindowsPair')
    stack=read('WindowsMips')
    assert len(win)==5 and len(stack)==53
    items=[entry for entry in win if entry['android_format']=='PF_ASTC_4x4']
    assert len(items)==4 and all(q['mip_count']=='13' and q['pc_format']=='PF_BC7' for q in items)
    def score(q,column='SSIM8'):
        return 100*statistics.mean(number(r,column) for r in q)
    ready=table(['纹理','Windows / Android','Windows 对安卓包','Windows 对原始文件','安卓包对原始文件'],
        [[r['texture'],r['pc_format'][3:]+' / '+r['android_format'][3:],*[fmt(100*number(r,k))+'%' for k in ('SSIM8','pc_source_SSIM8','android_source_SSIM8')]] for r in win])
    ladder=[]
    for level in range(10):
        size=str(4096>>level)
        layer=[r for r in stack if r['mip']==str(level) and r['width']==size]
        assert len(layer)==4 and all(r['height']==size for r in layer)
        weak=min(layer,key=lambda r:number(r,'SSIM8'))
        ladder.append([level,size,fmt(score(layer))+'%',fmt(100*number(weak,'SSIM8'))+'%',weak['texture']])
    curve=table(['Mip','边长（像素）','平均 SSIM','最低单图','最低单图名称'],ladder)
    cliffs=[r for r in items if r['texture'] in ('T_Schist','T_FirnThreads')]
    terrain=[r for r in items if r['texture']!='T_SinterGrit']
    return f"""## Windows 版和安卓安装包的直接比较

四张共用的 4K 岩石和礁床材质，在最高分辨率层的 Windows 与 Android 解码结果之间，平均结构相似度（SSIM）为 **{score(items):.2f}%**。主山体用到的三张为 {score(terrain):.2f}%，独立崖壁用到的两张为 {score(cliffs):.2f}%。这些百分数只适用于对应的材质通道。

{ready}

Windows 一侧直接取自当前桌面工程的五个原始资产，另建空白工程，复用 UE 5.7 Windows 烘焙配置和桌面 DX12 / SM6 目标，保留资产本身的压缩、色彩空间、层级和流送设置。复制前后核对 SHA-256。旧版已打包的 Windows 游戏早于这批资产，未用于比较。Android 一侧从已安装并核对的 APK 解出对应的 IoStore 数据。先校验解码器，再按原始像素顺序比较，未做缩放或锐化。

### 远处山壁使用的较低层级

四张 4K 图各取 13 级，加上单层地形共核验 53 对数据。最低的 4、2、1 像素级别无法覆盖 8 × 8 窗口，仅核对尺寸、哈希和绝对误差。远处细节还取决于屏幕采样、雾、材质过滤和几何简化，同一个层级没有固定的观看距离。

{curve}

[Windows 输入校验](性能数据/WindowsInputs.csv)　[平台间对照](性能数据/WindowsPair.csv)　[逐层核验](性能数据/WindowsMips.csv)

"""


def geo():
    stats=read('TextureAudit')
    rt=read('RuntimeTextures')
    raw=read('AtlasQuality')
    names=read('PCImports')
    assert sum(int(n['compared']) for n in names)==5
    assert len(stats)==5 and len(raw)==43 and len(rt)==48
    assert all(a['mips']==a['resident'] and int(a['bias'])==0 for a in rt)
    assert all(float(a['pixel_fraction'])==1 for a in stats)
    astc=[r for r in stats if r['format']=='PF_ASTC_4x4']
    assert len(astc)==4
    hashes=read('PackageMips')
    resolution=read('RockDetail')
    samples=read('RockTiles')
    assert len(hashes)==48 and len(resolution)==4 and len(samples)==1024
    assert {r['texture'] for r in resolution}=={r['texture'] for r in astc}
    dense=100*statistics.mean(number(r,'ssim_dense_quarter') for r in resolution)
    poor=100*min(number(r,'ssim_min') for r in resolution)
    distribution=table(['地质图','高细节区域均值','全部小块的第 5 百分位','最低单块'],
        [[r['texture'],*[fmt(100*number(r,k))+'%' for k in ['ssim_dense_quarter','ssim_p05','ssim_min']]] for r in resolution])
    material=table(['地表数据','安卓尺寸','最高层格式','SSIM','平均绝对误差 / 255'],
            [[r['texture'],r['Space_width']+' × '+r['Space_height'],r['format'].removeprefix('PF_'),fmt(100*number(r,'SSIM8'))+'%',fmt(number(r,'MAE'))] for r in stats])
    lines=[]
    for code,title in [('cloud','云体和天气'),('forest','树林和草地'),('water','水域和礁光'),('land','地貌和岸线'),('sky','星球与天空'),('interaction','手部、菜单和角色')]:
        y=[r for r in raw if r['group']==code]
        sim=[number(r,'SSIM8')*100 for r in y]
        lines.append([title,len(y),fmt(statistics.mean(sim))+'%',fmt(min(sim))+'%'])
    mobile=table(['各自的移动端原稿','张数','平均 SSIM','最低 SSIM'],lines)
    cloud=read('CloudAudit')
    left=[r for r in cloud if r['device']=='PICO-Emulator']
    assert len(left)==11
    diff=table(['高度 米','开关近云后，差值超过 8 的像素','全图平均绝对差 / 255'],
        [[r['altitude_m'],fmt(number(r,'pct_max_channel_gt8'))+'%',fmt(number(r,'rgb_MAE_255'))] for r in left])
    neo=read('NeoColumns')
    volume=read('VolumeSlices')
    assert len(volume)==64 and all(v['mip0_sha256'].lower()==one(hashes,texture='T_Vapour25')['mip0_sha256'].lower() for v in volume)
    occupied=sum(number(v,'maximum_raw_r')>2 for v in volume)
    unique=len({v['slice_sha256'] for v in volume})
    near=statistics.mean(number(r,'upper55_MAE') for r in neo if r['view']=='level')
    assert len(neo)==36
    memory=read('TextureBudget')
    warning=read('FrameWarnings')
    scenes=read('MatchedScenes')
    samples_mobile=read('FieldGuide')
    assert len(scenes)==20 and len(samples_mobile)==6
    assert len({z['id'] for z in scenes})==20
    assert all(abs(number(z,'space_datum')-number(z,'pc_datum'))<.10 for z in scenes)
    assert abs(number(one(scenes,id='shoal'),'pc_bed')+44.32)<.02
    assert all(len(z['common_start'])>22 for z in samples_mobile)
    assert max(number(r,'excess_bytes') for r in memory)==0 and len(warning)==70 and max(number(r,'red_samples') for r in warning)==0
    score=100*statistics.mean(number(r,'SSIM8') for r in astc)
    geos={'T_Schist','T_Marl','T_FirnThreads'}
    valley=100*statistics.mean(number(t,'SSIM8') for t in astc if t['texture'] in geos)
    cliffs=100*statistics.mean(number(t,'SSIM8') for t in astc if t['texture'] in geos-{'T_Marl'})
    weakest=min((row for row in read('TextureChannels') if row['texture'] in geos),key=lambda q:number(q,'SSIM8'))
    transition=[r for r in read('CloudBoundary') if r['pass']=='Column' and r['altitude_m']=='11000']
    before,after=transition
    return desktop_cook()+f"""## 安卓贴图对原始文件的保真度

扫描 PC 工程 Content 目录的 {len(names)} 份 [T_ 前缀资产](性能数据/PCImports.csv)，其中五份与运行中的移动版使用相同的导入源文件。它们都是地质数据，均保留了原分辨率。其余资产使用了不同的烘焙或实现，无法按同一原图对比。相对未压缩原稿，四张 4096 × 4096 地质材质的数据通道平均结构相似度为 **{score:.2f}%**。单独存储地形的 T_Diorite 按字节还原，误差为零。这个比较只包含贴图。PC 采用的地表几何、植被分布、动态光照和反射算法都会改变屏幕上的观感。

{material}

单看山体，主地形材质共用的片岩、雪脉、泥灰岩三张 4K 纹理为 {valley:.2f}%，独立崖壁材质共用的片岩与雪脉两张为 {cliffs:.2f}%。单通道中最低的是 {weakest['texture']} 的 {weakest['channel']} 通道，SSIM 为 {number(weakest,'SSIM8')*100:.2f}%，平均绝对误差 {number(weakest,'MAE'):.2f} / 255。指标按原始纹理通道计算，实际画面还取决于移动着色器如何混合这些信号。

为检查平坦区域对均值的影响，把四张图各分为 256 块，每块 256 × 256 像素。只用 PC 原图计算相邻像素在横纵方向的平均绝对差值。每张取差值最大的四分之一，共 256 块，平均 SSIM 为 **{dense:.2f}%**。全部 1,024 块中最低一块为 {poor:.2f}%。[分块汇总](性能数据/RockDetail.csv)和[各块的坐标、分数](性能数据/RockTiles.csv)可复核。

{distribution}

从交付 APK 内的 IoStore 容器解出运行时使用的 48 份纹理，逐个核对最高分辨率层的[哈希和常驻级数](性能数据/PackageMips.csv)。PC 端用游戏原始资产的 SHA-256 和导入文件的 MD5 确认版本。移动端用本次 UE 5.7 Android 烘焙的最高级纹理数据，调用引擎自带的 ASTC 解码器。SSIM 在每个通道独立计算，窗口为不重叠的 8 × 8 像素。再对各数据通道和每张图等权平均。平均绝对误差使用 0–255 的通道数值。压缩保真度不代表几何还原度，也不能解释为整幅画面有多少像 PC。

另有 43 张移动图集与各自导入前的 TGA 文件配对。这里排除了常量通道，保留纹理的实际尺寸。不能把这些项目与上表合成一个“PC 完成度”。

{mobile}

## 桌面与移动版的实景对照

以 PC 版当前的观感为 10 分，查看下面这批画面后，我给 Space 版约 6 到 7 分。这个数字是一项主观判断，没有用贴图的 SSIM 换算。它也不能代替戴上头显后的双眼观感。

从同一位置观看两版场景的[山林与冰川](PC与Space飞行视野.jpg)、[海面、礁群与云层](PC与Space海天.jpg)和[八处岸带](PC与Space同机位.jpg)。左侧使用桌面工程原本的 SM6 渲染路径，右侧在 UE 5.7 中固定使用 Space 的高画质档和 ES 3.1 移动预览。两边都用单眼 1600 × 900，去掉骑乘前景，便于观察景物。两边都保留了生境物件。移动端实际运行画面另见[安卓录屏](模拟器景观短片.mp4)与[模拟器截图](模拟器运行截图.jpg)。

[20 组镜头](性能数据/MatchedScenes.csv)逐一核对平面坐标、相对当地水位的高度、朝向和视场角。所用桌面项目是本机工程的隔离副本，使用原有的 [Windows 模块](性能数据/Desktop.csv)和[摄影机列表](性能数据/Angles.txt)。两版光线、植被布置、动画时刻和模型不同，不适合直接把两幅截图逐像素相减后当成画质百分比。

| 观察位置 | Space 版保留下来的部分 | 对照后仍能看到的差距 |
| --- | --- | --- |
| 密林、主湖 | 从山坡到湖边有连续林冠，保留了山谷和岩壁走向 | 树冠形状重复，近处枝叶、林下阴影和岩壁的明暗分层少 |
| 外海与迎光面 | 看得见起伏、反光、短浪和浪尖泡沫 | 波列比 PC 规则，白浪卷起的体积感弱。反光使用太阳、天空和预先计算的岸线，水面没有逐个反射运动中的物件 |
| 湿地、温泉、溪床 | 水位、池岸与透过水面可见的河床仍然分层 | 浮叶与岸草较少，细碎树影、浅水纹理和飞溅水雾变淡 |
| 海底 | 彩色珊瑚、鱼群、光束与沙纹都能从龙背上直接看到 | 两边礁床结构不同。例如浅礁水道机位相对海面都在 −15 米，PC 和移动版海床分别约为 −44 米和 −24 米。移动版更靠近珊瑚，不能把珊瑚的画面占比当成密度提升 |
| 穿云 | 云有前后遮挡和高度层次，穿出云顶后能看见大气边缘 | 雪山和云塔同机位下，移动版云的阴影更均匀，云缘不如 PC 清晰 |

[两个安卓版本的观兽画面](安卓观兽对照.jpg)来自 Neo 0.29 和 Space 1.0.21 在 PICO OS 6 模拟器中的独立运行。核对过[六组起点日志和截图摘要](性能数据/FieldGuide.csv)，两边的眼缓冲均为 1536 × 1536。相对 Neo，Space 的鲸和蝠鲼所在水域更通透，珊瑚台地更明亮，鹿群周围有更明显的草丛。动物姿态和光照时刻不同。两个版本都没有用这些图来代替真机测试。

更早的 [PC 水域诊断](水面修正诊断.jpg)隐藏了 Habitat 层，保留它是为了说明浅水修正前后的差别。它不参与上面 20 组画面的比较。

## 云层是否有厚度

近云沿用 Neo 0.28 和 0.29 的世界空间体积积分。用 8 × 8 的二维图集保存 64 层密度切片，双眼按各自视线积分并受场景深度限制。基础采样为 11、13 或 16 步，近距离短路径和高处再减步。风场、光照和局部侵蚀随空间和时间变化。远云与行星云带另算，飞到高空后不再沿整条视线进行近云采样。没有使用桌面 UE Volumetric Cloud 组件。

从安卓包核对过最高层哈希的云密度贴图解码后，去掉每张四周各四个像素的边框，得到 64 张 504 × 504 的有效切片。[密度逐层记录](性能数据/VolumeSlices.csv)显示其中 {unique} 种不同的红通道分布，有 {occupied} 层至少存在一个采样超过着色器的 0.009 阈值。近云密度的取样高度范围是 1.32 至 15.40 公里。观察者在这层之外仍可沿视线看到它，着色器用 0.96 至 26.2 公里的观察者高度控制启停与淡入淡出。

[Neo 与 Space 的同机位对照](Neo与Space穿云对照.jpg)使用相同的桌面 UE 移动预览配置。12 个高度各看三个方向，平视组上方 55% 区域的平均通道差为 {near:.2f} / 255。这个数字只核对两份移动渲染实现的接近程度。

[安卓近云开关对照](体积云开关对照.jpg)来自同一个 APK。固定眼位、近云采样档位和时刻，保留远云及大气。只要 RGB 任意通道的差值大于 8 就计为变化像素。该占比只衡量开关影响范围。850 米和 26,500 米的近云层均未开启，非零差异还包括会动的其余画面。

{diff}

## 11 公里处的横线

在 1.0.17 的连续升空录像里，云团上有一条横向分界。高空节省采样的旧算法在视线竖直分量经过 0.08 时，整条射线突然少采两次。同一片云的相邻像素使用了不同的积分位置。从 1.0.18 开始，采样间距根据角度、高度和云内距离连续变化。最后一段按实际长度加权，单条射线仍最多走 16 步。

[同一高度的修正前后](穿云分界修正.jpg)包括两版 APK 运行画面和桌面 UE 移动预览。数值只取桌面预览，在 1,440 列上依据 94° 水平视场算出分界，测量它上下两个像素最大的单通道差。均值从 {number(before,'edge_rgb'):.2f} 降到 {number(after,'edge_rgb'):.2f} / 255，差值超过 4 的列从 {number(before,'percent_over4'):.2f}% 降到 {number(after,'percent_over4'):.2f}%。[四个高度的测量表](性能数据/CloudBoundary.csv)保留了关闭近云的对照。此指标只看特定横线。

## 内存检查

取样时 48 张项目纹理均载入全部可用层级，最高级偏移为零。纹理池配置上限为 1,280 MiB，{len(memory)} 次采样的超额计数均为零，RHI 报告的纹理峰值合计 {max(number(r,'rhi_textures_mib') for r in memory):.1f} MiB。游戏总占用还包括模型、引擎和运行时等开销。{len(warning)} 张定点、换景、飞行和云层对照帧顶部未检出红色警告。

[原始纹理数据](性能数据/TextureChannels.csv)　[移动图集](性能数据/AtlasQuality.csv)　[驻留明细](性能数据/RuntimeTextures.csv)　[纹理预算](性能数据/TextureBudget.csv)　[主分支来源](性能数据/Lineage.csv)　[开关数据](性能数据/CloudAudit.csv)
"""
def timing_note(p):
    focus=read('Focus')
    pooled=read('Pooled')
    stereo=read('Stereo')
    observations=[]
    for key,title in [('Grove','青岚密林'),('Reef','珊瑚礁'),('Surf','迎光水面'),('Granite','山体与冰川'),('Cumulus','云层内部')]:
        vi=[one(focus,site=key,build=b) for b in ['Prior','New']]
        left,right=vi
        delta=100*(number(right,'mean_ms')/number(left,'mean_ms')-1)
        observations.append([title,fmt(number(left,'mean_ms')),fmt(number(right,'mean_ms')),f'{delta:+.1f}%',fmt(number(right,'p95_ms'))])
    desktop=table(['固定机位','1.0.4 平均毫秒','1.0.21 平均毫秒','耗时变化','新版 P95 毫秒'],observations)
    matched=[]
    for key,title in [('A+B','旧尺寸 / 保守'),('Eyes+EyesB','1536 / 保守'),('HighEyes+HighEyesB','1536 / 高画质')]:
        u,v=[one(pooled,pair=key,segment='All',build=k) for k in ['Prior','New']]
        rows=[one(p,tag='DawnwingNew'+g,skip='0') for g in key.split('+')]
        gpu=[one(stereo,group=g,build='New',segment='All') for g in key.split('+')]
        matched.append([title,fmt(number(u,'mean_ms')),fmt(number(v,'mean_ms')),fmt(number(v,'p95_ms')),fmt(statistics.mean(number(r,'gpu95') for r in gpu)),fmt(min(number(r,'min5s_fps') for r in rows),1),fmt(min(number(r,'pc_reserved_5s_capacity') for r in rows),1)])
    capacity=table(['模式','旧平均毫秒','新平均毫秒','新 P95 毫秒','GPU P95 毫秒','最慢 5 秒 FPS','扣 20% 后'],matched)
    live=one(p,tag='DawnwingNewLive',skip='0')
    reserve=read('Reserve')
    raw=read('BurstSensitivity')
    curves=[]
    for gain in (2.,3.,4.,5.,6.):
        rs=[one(reserve,preset=k,gain_times=str(gain)) for k in ('budget1536','detail1536')]
        vals=[min(number(r,'repeat_mix_capacity_fps') for r in raw if r['preset']==q['preset'] and number(r,'assumed_gain')==gain) for q in rs]
        curves.append([f'{gain:.0f}×',*[fmt(number(row,'p95_capacity_fps'),1) for row in rs],*[fmt(x,1) for x in vals]])
    estimates=table(['假设有效增益','保守档 P95','高画质 P95','保守档历史重载','高画质历史重载'],curves)
    a,b=rs
    targets=table(['目标 FPS','留出 20% 后每帧可用毫秒','保守档需要的有效增益','高画质档需要的有效增益'],
        [[hz,fmt(800/hz),*[fmt(number(item,'p95_need90x')*hz/90)+'×' for item in rs]] for hz in (60,72,90)])
    neo23=json.loads((data/'Neo23.json').read_text('utf-8-sig'))
    assert neo23['All']['n']==18515 and neo23['All']['over100']==111 and neo23['Launch']['over100']==101
    budget=read('GraphicsBudget')
    chart=[]
    for mode,title in [('lean','保守档对照航线'),('full','高画质对照航线'),('route','保守档实际航线')]:
        metrics=[x for x in budget if x['mode']==mode]
        frame=one(metrics,stage='All')
        limiting=max((x for x in metrics if x['stage']!='All'),key=lambda x:number(x,'gpu_p95_slower_ms'))
        chart.append([title,limiting['stage'],fmt(number(limiting,'gpu_p95_slower_ms')),fmt(number(limiting,'gpu_cost_limit_factor'))+'×',
                      fmt(number(frame,'min1s_reserved_fps'),1),fmt(number(frame,'min5s_reserved_fps'),1)])
    abba=read('ScaleSpots')
    assert len(abba)==16 and all(len(r['interval_sha256'])==64 for r in abba)
    fixed=read('FixedWindows')
    assert len(fixed)==16 and {r['sha256'] for r in fixed}=={r['interval_sha256'] for r in abba}
    wrows=[]
    for point,cn in [('Grove','密林'),('Manta','蝠鲼水域')]:
        for size in ['1536','1920']:
            scans=[r for r in fixed if r['site']==point and r['eye_size']==size and r['grade']=='0']
            assert len(scans)==2
            wrows.append([cn,size,*[fmt(min(number(r,k) for r in scans),1) for k in ('min1s_fps','min5s_fps','reserve1s','reserve5s')]])
    lowtable=table(['高画质定点','单眼边长','最低 1 秒','最低 5 秒','留量后 1 秒','留量后 5 秒'],wrows)
    res=[]
    for point,name in [('Grove','林地'),('Manta','蝠鲼水域')]:
        for grade,band in [('0','高画质'),('2','保守')]:
            pair=[]
            for mode,size in [('Low','1536'),('High','1920')]:
                once=[one(abba,site=point,grade=grade,eye_size=size,**{'pass':mode+t}) for t in 'AB']
                assert all(int(o['intervals'])==1799 for o in once)
                pair.append([statistics.mean(number(row,x) for row in once) for x in ('mean_ms','gpu50','gpu95')])
            low,high=pair
            res.append([name+band,*[fmt(y) for x in (low,high) for y in x],f'{100*(high[2]/low[2]-1):+.1f}%'])
    check=table(['机位','1536 平均帧','GPU 中位','GPU P95','1920 平均帧','GPU 中位','GPU P95','GPU P95 变化'],res)
    margin=table(['PC 双眼 1536','最重 GPU 航段','该段 GPU P95 毫秒','至 GPU 预算上限','留量后最低 1 秒','留量后最低 5 秒'],chart)
    return f"""
## PC 立体预览实测

基准为本机 RTX 3060 上 UE 5.7 的 D3D12 ES 3.1 移动预览。固定 72 Hz 仿真步长，实测的是完成帧间隔，不锁显示器刷新率。定点场景采用每眼 1536 × 1536，交换新旧版本的先后顺序各跑一次。每格合并两次共 3,598 个帧间隔。百分号为帧时间变化，正数代表开销上升。

{desktop}

全程配对测试保持与 1.0.4 相同的速度和相机轨迹。旧尺寸是双眼合计 2304 × 1268。1536 组双眼合计 3072 × 1536。每个版本每档合并两次各 17,564 个帧间隔，GPU P95 为两次稀疏 GPU 采样分位数的均值。5 秒窗口始终取自各次连续原始帧序列，未跨次拼接。最后一列把最慢 5 秒的吞吐量乘以 0.80，模拟给其他开销留出 20% 余量。

{capacity}

另用本版实际飞行速度跑了一遍。保守档全程平均 {number(live,'fps'):.1f} FPS，最慢的连续 5 秒为 {number(live,'min5s_fps'):.1f} FPS，留 20% 后为 {number(live,'pc_reserved_5s_capacity'):.1f} FPS。最慢的连续 1 秒为 {number(live,'min1s_fps'):.0f} FPS，留 20% 后为 {number(live,'pc_reserved_1s_capacity'):.1f} FPS。以上均为本机离屏立体预览的处理能力，没有计入实体头显的合成、畸变校正和持续发热。

### 显卡余量

按每秒 90 帧、保留 20% 时间计算，每帧可用 8.89 毫秒。下表的倍率等于 8.89 除以最重航段的本机 GPU P95，取同档测试中较高的耗时。低于 1 说明该段超过预算。最后两列把本机实测最低连续吞吐量乘以 0.8，以 FPS 计。它们都只描述这台电脑的余量。显卡提速不能同比消除主线程加载或系统调度停顿。

{margin}

[分段显卡预算](性能数据/GraphicsBudget.csv)只纳入间隔数达到 120 且至少有三次 GPU 采样的阶段。安卓模拟器的 GPU 计时返回无效值，不能与上表相加。

### 分辨率对 GPU 的影响

为单独观察像素成本，两处机位分别按 1536、1920、1920、1536 的顺序重复。每个机位的保守档、高画质档单独测试，固定镜头，每次取 1,799 帧间隔。下表取同分辨率两次结果的均值，时间单位为毫秒。平均帧是整帧耗时，GPU 两列来自单独的显卡计时。每眼 1920 的像素量比 1536 高 56.25%。

{check}

飞过林带时，视野中的树冠会很快减少。为估计停留近看的开销，另从同一批定点原始帧中逐帧移动窗口，在两次测试中分别取 1 秒与 5 秒的最低值。保留开头的帧，不跨记录拼接。下表单位为 FPS，留量列仍按本机处理能力的 80% 计。

{lowtable}

在这两处定点中，密林给显卡带来的压力更大。以每眼 1536 观察密林，本机留量后的最低 5 秒还能达到 {wrows[0][-1]} FPS，改成 1920 后降到 {wrows[1][-1]} FPS。因此把每眼 1536 作为起点，保留手动调高分辨率的选项。飞行路线的平均成绩不能代替这种近距离观察的结果。各窗口的时间和原始记录校验值见[定点帧率](性能数据/FixedWindows.csv)。

[逐次采样](性能数据/ScaleSpots.csv)与模拟器的分辨率复测互为补充。这里没有安卓转译，也没有头显刷新同步等待。

## Space Pro 的条件估算

[设备标称默认刷新率为 90 Hz](https://www.picoxr.com/cn/products/pico-space-pro/specs)。头显上留 20% 余量后，每帧只剩 8.89 毫秒。模拟器运行时请求每眼 1536 × 1536，分辨率与实体面板不同。模拟器计时包含等待显示的时间，因此不把它乘以芯片倍数。

下表以 Neo 0.22 实机的三个历史样本和原有的 1.0.4 校准数据为起点，先按航段估算新版相对成本。相对比例取 PC 上两次配对测试的帧时间与 GPU 成本变化的几何平均。P95 列按各段 P95 帧时间和 GPU P95 比例推算，列出负载最重航段可承受的帧率。每段有效样本至少 120 个，单独的短暂下潜段不计入。横向比较时保持同一眼缓冲尺寸。

历史重载列把旧设备实测最慢的连续 5 秒作为一组固定工作量，考察这组工作若在新版重现，按每段平均成本比例能处理多少帧。三次旧记录中的最低值都在主岛林坡，分别是 10.8、22.4、28.0 FPS。该压力情境可能包含首次加载、调度和旧版本特有的开销。两类推演都已留出 20% 余量，单位是 FPS。

{estimates}

这些倍率是假设整段工作相对旧 Neo 真机获得的有效增益。[PICO 的平台资料](https://developer.picoxr.com/zh/document/discover/xr-devices/)以 XR2 Gen 2 为对照，[高通发布的 GPU 数据](https://www.qualcomm.com/news/releases/2023/09/qualcomm-launches-its-next-generation-xr-and-ar-platforms--enabl)是另一代际的测试。两套测试负载与游戏不同，因此没有直接相乘。目前没有 Space Pro 真机样本可确定实际倍率。要按这个模型覆盖 90 Hz，保守档的最重航段 {a['p95_heaviest']} 需要约 {number(a,'p95_need90x'):.2f} 倍，高画质档的 {b['p95_heaviest']} 需要约 {number(b,'p95_need90x'):.2f} 倍。不能据此承诺最低帧率。

按同一个模型反向计算，若希望最重航段的 P95 满足下列目标，整条执行路径相对旧设备至少要达到相应的有效增益。下表给出每帧时间预算，不代表设备开放了这些刷新率档位。

{targets}

另查了较新的 [Neo 0.23 真机记录](性能数据/Neo23.json)。共 {neo23['All']['n']:,} 帧，平均 {neo23['All']['fps']} FPS，超过 100 毫秒的 111 帧中有 101 帧属于起飞标签。这个标签混合了多种景物和速度，无法还原同一路径的负载，因此没有将它与配对航线合并，也没有据此归因于树林。

[定点比较](性能数据/Focus.csv)　[双眼配对](性能数据/Pooled.csv)　[逐段 GPU 数据](性能数据/Stereo.csv)　[连续窗口](性能数据/Pacing.csv)　[倍率与余量](性能数据/Reserve.csv)　[重载情境](性能数据/BurstSensitivity.csv)
"""

def source_checks():
    lineage=read('Lineage')
    rows=read('Controllers')
    actions=[r for r in lineage if r['system']=='input' and r['check']=='binary']
    assert len(actions)==13 and len(rows)==36
    assert all(x['neo_sha256']==x['space_sha256'] for x in lineage if x['check'] in ('binary','generator-section'))
    assert {x['source'] for x in lineage if x['check']=='generator-section'}=={'hand','menu'}
    return f"""[包内检查](性能数据/GlobalShaders.json)核对了两项 PICO 全局着色器。19 个场景的启动日志均识别到 PICOOpenXRInput、12 个动作和 84 条输入映射。Neo 0.28 已发布的 12 个动作资源和输入映射文件与 Space 的对应文件逐字节相同。三套 PICO 控制器配置各有 12 个物理键名，见[键名表](性能数据/Controllers.csv)。手甲、菜单的着色节点生成代码与来源版本一致。手甲模型和握角输入的源码统一宏名及换行后相同。

[Neo 0.29 与 0.28 的核查](性能数据/Neo29Compared.csv)覆盖 164 个游戏源码文件、23 个 XRKit 资源和 169 个 XRFlight 资源，其中 355 个文件逐项哈希一致。最后一份 LongqiXR.cpp 给安卓开发包增加了菜单与游玩时的纹理池读数。Neo 0.29 增加的设备回退规则在 Space 的 Android 通用和默认设备配置中均生效。Space 另外保留 Adreno 7xx 和 8xx 配置。

菜单底纹一致。标签图集只有第 124 格为青岚密林增补了字形，保留了主工程的动物入口。实际游戏中的场景页和手势反馈见[菜单](菜单与交互.jpg)和[骑乘](握角与骑乘.jpg)。[来源清单](性能数据/Lineage.csv)区分了逐字节相同的文件、规范化后相同的代码、经过移植的部分和图集。"""

def immersion(release):
    jump=read('CabinTravel')
    assert len(jump)==2
    previous,now=jump
    assert now['apk_sha256'].upper()==release['sha256'].upper()
    assert previous['reused']=='0' and now['reused']=='1'
    assert now['video_sha256'].lower()==sha(target/'安卓握角与选景.mp4').lower()
    assert int(now['grip_samples'])>=4 and now['eye_sizes']=='1536x1536'
    assert number(now,'turn_min')<-.25 and number(now,'turn_max')>.25 and number(now,'pitch_max')>.14
    assert all(number(row,'over_bytes')==0 for row in read('CabinPool'))
    sites=read('Landing')
    assert len(sites)==19 and all(s['reduced']=='1' for s in sites)
    assert len([s for s in sites if s['wet']=='1'])==5
    assert one(sites,site='Waterfall')['gallery']=='1'
    occupied=[s for s in sites if s['page_ready']=='1']
    assert len(occupied)==18
    assert all(s['reef']=='1' for s in occupied if s['site'] in ('Reef','Manta','Pod','Turtle'))
    med=statistics.median(number(s,'game_ms') for s in sites)
    high=max(number(s,'game_ms') for s in sites)
    return f"""[安卓握角与选景](安卓握角与选景.mp4)记录了双手握住龙角、左右转向、抬手、松手、翻掌和选中蝠鲼水域的过程。开发展示包在模拟器测试参数下接收合成关节和视线，之后运行游戏的握角和选单识别程序。共记录 {now['grip_samples']} 个可见双手握持采样，横向输入范围 {number(now,'turn_min'):.2f} 至 {number(now,'turn_max'):.2f}。八次菜单选择分别由一次头部指向停留和七次捏合完成。另在桌面试验中输入左、右、左及反向的两组动作，两次各带出一次加速，见 [Motion27 中的 XR_WEAVE27 记录](性能数据/Riding.txt)。

从最后的选项确认事件计时，到游戏切入水下状态，旧版 {previous['version']} 用了 {previous['choice_to_underwater_ms']} 毫秒，本版 {now['choice_to_underwater_ms']} 毫秒。两次各测一遍。视频中可见菜单的最后一帧到第一帧海水的间隔另存在[录屏时间表](性能数据/CabinTravel.csv)。编码帧的间隔受相同画面合并和采样时刻影响，不能代替头显的操作延迟。

另一次[连续切换](连续换景.jpg)在同一进程按固定顺序走完 19 个去处。没有重建眼缓冲，18 处地表及水下近景的中央地块已在第一轮提交就绪，轨道直接使用星球。切换时游戏线程内重设场景的中位数为 {med:.1f} 毫秒，最高 {high:.1f} 毫秒。远处和周边细节继续分批载入。水帘洞曾出现水幕后的洞顶晚到，已用同一条测试路线核对修正。

[换景记录](性能数据/Landing.csv)　[手部采样](性能数据/HandPose.csv)　[菜单纹理池](性能数据/CabinPool.csv)　[洞壁对照](性能数据/Grotto.csv)"""


def scale_trials(release):
    density=read('EyeScale')
    trials=read('RepeatSites')
    assert len(density)==6 and all(row['apk_sha256'].upper()==release['sha256'].upper() for row in density)
    assert len(trials)==5 and {x['site'] for x in trials}=={'Manta','Pod','Turtle','Whale','Lake'}
    choices=[r for r in density if r['skip']=='120']
    assert [r['width'] for r in choices]==['1920','1536','1920']
    compare=table(['每眼缓冲','平均 FPS','P95 毫秒','P99 毫秒','最低 1 秒 FPS','最低 5 秒 FPS','保守档时间占比'],
        [[r['width']+' × '+r['height'],fmt(number(r,'fps')),fmt(number(r,'p95_ms')),fmt(number(r,'p99_ms')),fmt(number(r,'min1s_fps'),1),fmt(number(r,'min5s_fps'),1),fmt(number(r,'limited_pct'),1)+'%'] for r in choices])
    repeats=read('ResolutionSites')
    assert len(repeats)==27 and all(row['apk_sha256'].upper()==release['sha256'].upper() for row in repeats)
    ctx=read('SpikeContext')
    bad=[r for r in ctx if number(r,'max_ms')>100]
    assert len(ctx)==769 and len(bad)==3 and all(not r['over_bytes'] or not int(r['over_bytes']) for r in ctx)
    events=table(['运行','地点','结束帧','该段最长帧（毫秒）','可用内存变化 MiB','音频缓冲告警'],
        [[r['run'],{'Manta':'蝠鲼','Tour':'池群','Whale':'座头鲸'}[r['scene']],r['end_frame'],r['max_ms'],r['change_mib'],r['audio_notices']] for r in bad])
    def site_fps(key,scene):
        return one(repeats,run=release['tag']+key,site=scene)['subsequent_fps']
    aba=table(['模拟器重启后','1536','1920','调回 1536'],
        [[title,site_fps('Fresh',s),site_fps('FreshNative',s),site_fps('Return',s) if s in ('Manta','Pod') else '—']
        for s,title in [('Manta','蝠鲼'),('Pod','海豚群'),('Turtle','浅礁绿海龟'),('Whale','座头鲸'),('Lake','主湖')]])
    primary=read('FreeSummary')
    higher=read('NativeSites')
    assert len(higher)==5 and {q['site'] for q in higher}=={q['site'] for q in trials}
    repeat=table(['复测位置','1536 首轮','1920 平均','1536 复测','1920 最慢 120 帧','1536 最慢 120 帧'],
        [[{17:'蝠鲼',15:'海豚群',16:'浅礁绿海龟',14:'座头鲸',1:'主湖'}[int(r['stop'])],one(primary,site=r['site'])['subsequent_fps'],one(higher,site=r['site'])['subsequent_fps'],r['subsequent_fps'],one(higher,site=r['site'])['slowest_window_fps'],r['slowest_window_fps']] for r in trials])
    return f"""## 眼缓冲分辨率与重复测试

三趟全程保留相同的游戏内容和动态档位逻辑。按先后顺序分别采用模拟器推荐缓冲的 100%、默认的 80%、再升至 100%。以下跳过启动 120 帧，单眼像素量相差 56.25%。尺寸来自 OpenXR 返回的视图。模拟器推荐尺寸和实际头显面板尺寸是不同概念。动态档位和模拟器同步等待也会影响结果，不能把帧率差直接换算成芯片性能。

{compare}

第一趟 1920 在水池段出现连续两帧异常，间隔约 533 和 338 毫秒，原始记录和第二次测试均保留。同期主机有间歇性延迟，无法只凭帧间隔判定根因。

眼缓冲分别设置为 1920 和 1536，重跑五个起点。每个起点均重启游戏，先记录加载 120 帧，再单独统计后续 840 帧。表中均为 FPS，最慢 120 帧取自七个不重叠的窗口。

{repeat}

上表中两次使用相同分辨率也出现了速度差异。随后重新启动测试用的模拟器，保留同一安装包、同一批镜头和动态档位，先测 1536，再测 1920。最后两处负担较高的起点重复一次 1536。下表每一格都只取本次启动的后 840 帧。破折号表示没有额外复测。

{aba}

重启后仍有两次明显停顿。1536 的座头鲸起点出现 {number(one(repeats,run=release['tag']+'Fresh',site='Whale'),'max_ms'):.2f} 毫秒的单帧间隔，最后一次 1536 的蝠鲼起点为 {number(one(repeats,run=release['tag']+'Return',site='Manta'),'max_ms'):.2f} 毫秒。两个数都来自启动 120 帧之后。表中的平均值包含这些帧，不能将它当成最低帧率。

### 长帧出现时的其他信号

分别取 7 次全程飞行和 27 次定点飞行的完整 120 帧区间。每次都排除最初的 120 帧，定点测试截至第 960 帧。共 {len(ctx)} 段，其中 {len(bad)} 段内有帧间隔长于 100 毫秒。第一趟 1920 的两次停顿落在同一段。

{events}

在这些区间里，模拟器报告的可用内存增量都超过 300 MiB。所有样本中有 {sum(number(r,'change_mib')>=300 for r in ctx)} 个区间达到这个幅度。两次水下停顿还伴随音频缓冲不足。纹理池采样没有报告超额。内存记录是区间两端的差值，无法定位到某一帧，也不足以证明是哪一项导致了停顿。[完整时间窗口](性能数据/SpikeContext.csv)

[各次起点复测记录](性能数据/ResolutionSites.csv)含每处的眼缓冲、结束时的场景画质档位、绘制调用数与图元数的中位数、主机上的其他编辑器或模拟器进程数和应用日志校验值。

[两档原始数据](性能数据/EyeScale.csv)　[1536 复测](性能数据/RepeatSites.csv)　[1920 复测](性能数据/NativeSites.csv)"""


def write_notes():
    release=verify()
    flight,events,p=keyframes()
    tags=[r['tag'] for r in p if r['device']=='PICO-Emulator' and r['skip']=='0']
    concurrent=[]
    for tag in tags:
        peers=read(tag+'-host')
        if any(int(s['vm_count'])>1 or int(s['editor_count'])>0 for s in peers):concurrent.append(tag)
    overlap=('主机在 '+ '、'.join(concurrent)+' 还检测到另一台模拟器或 UE 编辑器。共享显卡和系统内存可能拉低结果，未做事后加分。') if concurrent else '采样时未检测到其他模拟器或 UE 编辑器并行。'
    overlap+=' 每趟的进程数量见'+'、'.join('[%s](性能数据/%s-host.csv)'%(k,k) for k in tags)+'。'
    assert len(read('Neo29Compared'))==356
    panel=read('PanelStart')
    assert len(panel)==4 and all(q['apk_sha256'].upper()==release['sha256'].upper() for q in panel)
    menu=one(panel,run=release['tag']+'Panel')
    assert number(menu,'menu_s')>0.
    direct=[q for q in panel if q!=menu]
    dmin=min(number(q,'first120_max_ms') for q in direct)
    dmax=max(number(q,'first120_max_ms') for q in direct)
    summary=load(root/'Analysis/S21/FreeSummary.csv')
    stops={0:'云海山顶',1:'主湖',2:'冰川',3:'草谷',4:'外海',5:'轨道',7:'湿地',8:'钙华池',9:'水帘洞',10:'珊瑚礁',11:'青岚密林',12:'河口',13:'南云坪鹿群',14:'座头鲸',15:'海豚群',16:'浅礁绿海龟',17:'蝠鲼',18:'白鹭群'}
    assert len(summary)==18 and {int(r['stop']) for r in summary}==set(stops)
    local=table(['起点','加载首段 FPS','后续平均 FPS','最慢 120 帧 FPS','后续最长帧 毫秒'],
        [[stops[int(r['stop'])],r['first120_fps'],r['subsequent_fps'],r['slowest_window_fps'],r['subsequent_max_ms']] for r in sorted(summary,key=lambda s:number(s,'subsequent_fps'))])
    save('实测记录.md',f"""# 龙御九霄 · Space {release['version']}

[安装包]({release['apk']})　[安卓录屏](模拟器景观短片.mp4)　[完整飞行](模拟器连续飞行.mp4)　[画质、开销和余量](贴图与性能.md)

本机 [PICO 官方模拟器](https://developer.picoxr.com/document/pico-cli/emulator-guide/) 的接收包与交付 APK 的 SHA-256 一致，校验值为 {release['sha256']}。运行路径是 Android Vulkan、OpenXR 和移动多视图，每眼 1536 × 1536。程序读到的刷新率为 60 Hz。以下用应用帧间隔计时，录屏另外进行。模拟器进程使用静音输出，录屏不含原声。

本次为 ARM64 开发包，[APK v2 签名校验](性能数据/Signature.txt)通过。UE 烘焙记录了 0 项错误与 6 条 FField::GetFName 空指针警告，Gradle 另有 SDK XML 版本提示。打包与模拟器安装均完成，未确认这些警告与偶发的长帧有关。

## 三次从主岛飞到轨道

{flight}

{overlap}

全程平均取总间隔数除以经过秒数。P95 是 95% 的帧间隔不超过的时长。“首段后”只跳过最前面的 120 帧，其余停顿全部保留。每次飞行独立计算所有以帧边界起算的完整 1 秒和 5 秒窗口。最慢 1 秒比 5 秒平均值更容易暴露短暂停顿。高画质时间占比按动态档位切换的游戏时间统计，保守档会减少采样步数和近景开销。

{events}

[长帧表](性能数据/Hitches.csv)列出了所有超过 50 毫秒的帧和当时的航段。场景切换、应用初始化、显卡驱动和模拟器调度都有可能造成偶发停顿。

## 从启程菜单开始

上面三轮通过程序参数直接进入游览，首 120 帧内的最大间隔为 {dmin:.1f} 至 {dmax:.1f} 毫秒。第四轮从正式菜单进入。为模拟确认键，仅在该进程启用了 UE 安卓键盘输入。菜单显示 {number(menu,'menu_s'):.2f} 秒后选择启程，首 120 帧最长 {number(menu,'first120_max_ms'):.1f} 毫秒。确认后全程平均 {number(menu,'all_fps'):.2f} FPS，最慢 1 秒 {number(menu,'all_min1_fps'):.0f} FPS，最慢 5 秒 {number(menu,'all_min5_fps'):.1f} FPS。此测试从解除菜单暂停开始计时，不包含进入菜单前的启动成本。[启动路径对照](性能数据/PanelStart.csv)

## 自由飞行

每个起点重新启动同一安装包。每处取 8 个连续、互不重叠的 120 帧窗口。首段含加载，后 7 段合并求平均。各起点模拟的是默认输入下的短时表现，第三趟全程安排在 18 次切换之后。

{local}

{scale_trials(release)}

## 手部、菜单和动作

{immersion(release)}

{source_checks()}

使用原有手部关节输入和控制器按键路径测试了单手与双手握角、手势中断、松开、接管、上升、交替压手、长转弯和减晕骑乘。菜单检查覆盖翻掌唤出、注视停留、捏合选择、切换输入与跳转到密林、河口、珊瑚礁和六处动物地点。上述按键由桌面测试脚本注入，裸手另在安卓包中用关节样本复核。尚未验证 Space Pro 实物追踪、双眼舒适度、持续性能和温升。

[实测帧间隔](性能数据/Emulator.csv)　[长帧](性能数据/Hitches.csv)　[动态档位](性能数据/GradeBands.csv)　[输入检查](性能数据/Riding.txt)　[脊柱采样](性能数据/Spine.csv)　[各地点](性能数据/FreeSummary.csv)
""")
    save('贴图与性能.md','# 龙御九霄 · 贴图与性能\n\n'+geo()+timing_note(p))
    for f in ['打开与查看.md','贴图与性能.md','实测记录.md','握角与飞行.md']:
        for link in re.findall(r'\]\(([^)]+)\)',(target/f).read_text('utf-8-sig')):
            if not link.startswith('https://'):assert (target/link).is_file(),(f,link)
    print('Verified reports and links',release['version'])
if __name__=='__main__':write_notes()
