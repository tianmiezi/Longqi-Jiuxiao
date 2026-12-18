# coding: utf-8
"""Author the in-world menu as original fixed labels. No installed font needed on Android."""
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw
import os
root=Path(__file__).resolve().parents[1]
labels=[
('Title','与 龙 游     /     暂 停',44),
('Help','看向选项停留 · 捏合确认    手柄 A / X 确认',32),
('Ride','继续飞行',42),
('Again','从起点重飞',42),
('Journey','云海 · 山谷至星空',42),
('River','青溪 · 三十秒试飞',42),
('Atlas','山河 · 全岛自由飞行',42),
('Island','原境 · 高画质主岛   PC',41),
('Smoke','校准场 · 检查头手追踪',42),
('Options','操控与性能',42),
('Return','返回',42),
('WorldTitle','山 河     /     选 择 出 发 点',42),
('Peak','主峰 · 山顶',42),
('Lake','内湖 · 水岸',42),
('Ice','北境 · 雪山',42),
('Valley','南部 · 云坪',42),
('Offshore','远海 · 返岛',42),
('Space','星海 · 近地轨道',42),
('OptionTitle','操 控 与 性 能',43),
('HandOff','转向     仅摇杆',40),
('HandOn','转向     手腕与摇杆',32),
('PilotOn','引导飞行     开',41),
('PilotOff','引导飞行     关',41),
('StatsOff','性能读数     关',41),
('StatsOn','性能读数     开',41),
('RecordOff','逐帧记录     关',41),
('RecordOn','逐帧记录     开',41),
('Aim','校准坐姿与手腕中立位置',40),
('Buffer100','眼缓冲     默认',41),
('Buffer80','眼缓冲     80%',41),
('Keys','怎么握角与飞行',40),
('HelpTitle','御 龙     /     基 础 飞 行',42),
('Key1','双手分开　胸前半握吸附龙角',32),
('Key2','左右   压低左手左转，压低右手右转',32),
('Key3','升降   双手一起抬高爬升，一起压低俯冲',32),
('Key4','调速   同时前推加速，后拉减速，松手滑行',32),
('Key5','松开后翻掌停留暂停，注视选项或捏合确认',32),
('Key6','手柄   手腕倾转或推摇杆，扳机加速',32),
('Key7','单柄握键减速，A 或 X 校准，B 或 Y 暂停',32),
('Apply','两手握稳后操控，松开任意一手即可滑行',35),
('Quality','场景细节与排查',41),
('QualityTitle','移 动 场 景     /     分 项 验 证',40),
('DrOn','龙身     开',41),
('DrOff','龙身     关',41),
('FoliageOn','植被与鱼群     开',40),
('FoliageOff','植被与鱼群     关',40),
('WaterOn','水面     开',41),
('WaterOff','水面     关',41),
('FXOn','场景特效     开',41),
('FXOff','场景特效     关',41),
('ComfortOn','低速观光     开',41),
('ComfortOff','低速观光     关',41),
('Quit','退出游戏',41),
('LoopOn','循环试飞     开',41),
('LoopOff','循环试飞     关',41),
('Finish','本段完成    X 重飞     B 选关',36),
('Check','翻掌停留或按 B 暂停',35),
('NoTracking','请放平双手，再按 A 校准',37),
('CompactOff','近景范围     标准',41),
('CompactOn','近景范围     节能',41),
('Go','开始飞行',40),
('Welcome','龙 御 九 霄     /     启 程',44),
('CalmOn','减晕骑乘     开    ·    保持水平',36),
('CalmOff','减晕骑乘     关    ·    随龙俯仰',36),
('Reeds','苇泽 · 湿地水道',42),
('Bath','鳞泉 · 温泉台地',42),
('Cavern','水帘 · 岩洞',42),
('Coral','珊瑚 · 礁湖',42),
]

labels+=[["Estuary27","碧流  ·  内湖出海水道"],["Next27","更多地点"],["Flight27","骑乘与导览"],["Source27","飞行操控"],["Auto27","手势与手柄自动切换"],["Bare27","仅手势飞行"],["Pad27","仅手柄飞行"],["SelectedAuto27","手势与手柄自动切换"],["SelectedBare27","仅手势飞行"],["SelectedPad27","仅手柄飞行"],["CurrentAuto27","飞行操控　·　自动切换"],["CurrentBare27","飞行操控　·　仅手势"],["CurrentPad27","飞行操控　·　仅手柄"],["Detail27","场景细节"],["Display27","画质与性能"],["Focus27","转头用光点瞄准　拇指食指捏合或停留确认"],["Open27","松开龙角　单手掌心朝上约一秒打开菜单"],["Menu27","手柄始终可操作菜单　B 或 Y 返回"],["Confirm27","结束这次飞行？"],["QuitNow27","确认退出游戏"],["Cancel27","取消"],["Guide27","拇指食指捏合确认　或看住选项片刻"],["Pick27","选择后直接前往　握角即可接管飞行"],["HandNote27","仅手势飞行时　手柄仍可操作菜单"],["FlyNote27","左右交替压手三次　顺势加速"],["Pause27","飞行暂歇"],["MapTwo27","山河胜境"],["Control27","驭龙之法"],["View27","观景设置"],["Place27","选择地点"],["Intro27","龙御九霄"],["Continue27","继续飞行"],["Boot27","开始游戏"],["Set27","设　　置"],["Lands27","选择地点"],["Foot27","松开龙角　单手翻掌向上保持约一秒"],["HelpA27","手柄 A 或 X 确认　B 或 Y 返回"],["MapNote27","移动摇杆选项　或转头让光点对准再捏合"]]
rename={'Go':'开始游戏','Options':'设置','Ride':'继续飞行','Quality':'场景细节','Atlas':'选择地点','Welcome':'龙御九霄','Title':'飞行暂歇','Keys':'操控指南','Return':'返　回','River':'青溪  ·  溪谷试飞','Journey':'云海  ·  湖谷至星空','Lake':'内湖  ·  水岸','Key1':'双手分开　胸前半握吸附龙角','Key2':'哪只手低，就向哪一侧转弯','Key3':'同抬爬升　同压俯冲　后拉减速','Key4':'握稳起步　前推加速　松开滑行','Key5':'左右交替压手三次可额外加速','Key6':'松开双手后单手掌心朝上停留一秒','Key7':'转头瞄准　捏合拇指和食指确认','HelpTitle':'驭龙之法','WorldTitle':'选择地点','OptionTitle':'设置','HandOff':'手柄转向　·　仅摇杆','HandOn':'手柄转向　·　手腕与摇杆','Aim':'校准坐姿与手腕','ComfortOff':'低速观光　·　关','ComfortOn':'低速观光　·　开','QualityTitle':'观景设置','Buffer100':'眼缓冲　·　原始分辨率','Buffer80':'眼缓冲　·　80%','CalmOff':'减晕骑乘　·　关','CalmOn':'减晕骑乘　·　开','Mute27':'仅手势飞行'}
from math import *
import numpy as np
work=Path(os.environ["LQ_SPACE_LABELS"])
work.mkdir(exist_ok=True,parents=True)
header=(root/'Source/WildCape/CabinLabels.h').read_text(encoding='utf-8')
im=Image.new("RGB",(2048,4096),'black')
def font(file,k,weight=600):
 f=ImageFont.truetype('C:/Windows/Fonts/'+file,k)
 if 'Noto' in file:f.set_variation_by_axes([weight])
 return f
def middle(d,pos,t,f,col,stroke=0):
 x,y=pos
 a,b,c,e=f.getbbox(t)
 d.text((round(x-(a+c)/2),round(y-(b+e)/2)),t,font=f,fill=col,stroke_width=stroke)
def cell(i,s,k=48,h=64,file='NotoSansSC-VF.ttf',weight=580,fit=896):
 box=Image.new('RGB',(1024,h))
 d=ImageDraw.Draw(box)
 f=font(file,k,weight)
 while f.getlength(s)>fit or f.getbbox(s)[3]-f.getbbox(s)[1]>(h-5):
    k-=1;f=font(file,k,weight)
 middle(d,(512,h*.5),s,f,(255,0,0))
 im.paste(box,(i//64*1024,i%64*64))
for idx,item in enumerate(labels):
 key=item[0];s=rename.get(key,item[1]);assert key+'='+str(idx)+',' in header
 headerrow=idx in (0,11,18,31,41,61,71,86,93,94,95,96,97,98)
 foot=idx in (1,32,33,34,35,36,37,38,39,83,84,85,89,90,91,92,103,104,105)
 cell(idx,s,46 if headerrow else 36 if foot else 38,file='NotoSansSC-VF.ttf' if foot else 'STZHONGS.TTF',weight=460 if foot else 510,fit=887 if foot else 460)
for idx,s in [(106,'寻访生灵'),(107,'南云坪  ·  鹿群'),(120,'远海  ·  座头鲸母子'),(121,'珊瑚礁  ·  海豚群'),(122,'停下来观赏　握角后缓缓起步'),(123,'寻 访 生 灵'),(124,'青岚  ·  密林树海'),(125,'浅礁  ·  绿海龟'),(126,'海崖  ·  蝠鲼'),(127,'苇泽  ·  白鹭群')]:
 cell(idx,s,36 if idx==122 else 46 if idx==123 else 38,file='NotoSansSC-VF.ttf' if idx==122 else 'STZHONGS.TTF',fit=885 if idx==122 else 468)
for idx,label in [(98,'手势速度'),(99,'手势速度　·　慢'),(100,'手势速度　·　中'),(101,'手势速度　·　快'),(102,'中、快档握稳即起步　仅影响手势'),(103,'龙宫  ·  双龙玉璧')]:
 cell(idx,label,46 if idx==98 else 36 if idx==102 else 38,file='NotoSansSC-VF.ttf' if idx==102 else 'STZHONGS.TTF',fit=870 if idx==102 else 467)
cell(105,'月面  ·  月海',38,file='STZHONGS.TTF',fit=472)
for slot,place in zip((0,1,7,11,39,40,41,48,49),('归望谷','长痕平原','东部弯峡','双环盆地','北部断崖','外环撞击坑','西缘高地','月球远眺','俯瞰爪痕')):
 cell(slot,place,38,file='STZHONGS.TTF',fit=468)
# Reserved tall cells, mapped by the live row builder. Thin rules and
# the vermilion seal are authored as separate channels of the same mask.
for i,s in [(108,'开始游戏'),(110,'选择地点'),(112,'设　　置'),(114,'继续飞行')]:
 cell(i,s,57,h=128,file='STZHONGS.TTF')
title=Image.new('RGB',(1024,256));d=ImageDraw.Draw(title)
for j,ch in enumerate('与龙游'):
 f=font('STXINGKA.TTF',[151,140,142,152][j])
 middle(d,(343+j*145,[139,136,143,140][j]),ch,f,(255,0,0),1)
d.rounded_rectangle((782,113,831,196),radius=6,outline=(0,0,255),width=4)
d.rounded_rectangle((787,118,826,191),radius=3,outline=(0,0,205),width=1)
for j,ch in enumerate('乘風'):middle(d,(806,138+j*32),ch,font('STKAITI.TTF',34),(0,0,255),1)
im.paste(title,(1024,52*64))
im.save(work/'T_Cabin27.tga')
# Ink landscape. Seeded ridgelines and reflected striations are art for
# the panel only; the 3D world behind it remains visible around the edges.
rng=np.random.default_rng(694127)
N=1024
y,x=np.mgrid[0:N,0:N]/N
def ramp(a,b,t):
 z=np.clip((t-a)/(b-a),0,1);return z*z*(3-2*z)
def mix(a,b,t):
 return a+(np.array(b)-a)*np.asarray(t)[...,None]
def noise(n):
 return np.interp(np.arange(N),np.linspace(0,N-1,n),rng.standard_normal(n))[None,:]
def peak(t,mid,s):return np.exp(-((t-mid)/s)**2)
bg=mix(np.array([10.,30.,42.]),[54.,106.,109.],.88*peak(y,.51,.41))
bg+=peak(np.hypot(x-.16,y-.26),0.,.21)[...,None]*np.array([39.,37.,17.])
sun=np.hypot((x-.152)*1.22,y-.237)
bg=mix(bg,[236.,197.,123.],ramp(.048,.046,sun)*.83)
for j in range(6):
 edge=.38+j*.065-.17*peak(x,.07-.066*j,.155)-.14*peak(x,.91+j*.024,.18)
 ridge=noise(8)*.054+noise(24)*.023+noise(51)*.009+noise(168)*.003+noise(512)*.0016
 edge+=ridge
 c=np.array([47.,91.,92.])-np.array([7.3,11.8,11.1])*j
 layer=np.broadcast_to(c,bg.shape).copy()
 layer+=np.clip((y-edge)*240,0,38)[...,None]*np.array([.6,.94,1.])
 layer+=(noise(321)*1.2+2.7*np.sin(x*343+np.sin(y*13)*1.8))[...,None]
 foggy=ramp(.56,-.2,y-edge)
 bg=mix(bg,layer,ramp(-.001,.002,y-edge)*(.92 if j>1 else .76))
 mist=.205*peak(y-.016*np.cos(7*x),.39+.066*j,.022)
 bg=mix(bg,[128,173,166],mist)
water=mix(np.array([31.,74.,78.]),[8.,23.,32.],ramp(.67,.99,y))
water+=(np.clip(noise(170).T+.36,0.,1.)*peak(x,.15,.14)*peak(y,.74,.158))[...,None]*np.array([99.,75.,45.])
water+=np.sin(y*488+1.7*np.cos(73*x)+np.sin(45*x+y*23))[...,None]*3.8
bg=mix(bg,water,ramp(.679,.685,y))
for i in range(8):
 line=.865+i*.018+.017*np.sin(24*x+y*6+i*.26)+.044*np.cos(8*x+i*.32)
 bg=mix(bg,[75,130,124],ramp(.0021,.0003,abs(y-line))*.59*(.23+.77*ramp(.26,.47,abs(x-.5))))
bg=mix(bg,[7.,25.,32.],.46*peak(x,.5,.32)+.28*ramp(.67,.825,y))
bg+=rng.normal(size=x.shape)[...,None]*1.22
land=Image.fromarray(np.uint8(np.clip(bg,0,255)))
d=ImageDraw.Draw(land)
for i in range(7):
 u=77+23*i;v=257+i*3+int(16*sin(i*2));a=6+i%4
 d.line([(u-a,v-3),(u-2,v-1),(u,v+2),(u+4,v-2),(u+a+2,v-3)],fill=(15,39,44),width=2)
land.save(work/'T_Lacquer27.tga')
print('CABIN27',len(labels))
