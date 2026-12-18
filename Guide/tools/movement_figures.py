"""Render the three methodology figures from the included track and design assumptions."""
from pathlib import Path
import os, sys, csv
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager
from matplotlib.patches import Circle,Polygon,FancyArrowPatch
from matplotlib.collections import LineCollection
src=Path(__file__).resolve().parents[1]
out=src/'media/research'
out.mkdir(parents=True,exist_ok=True)
font=Path(sys.argv[1]) if len(sys.argv)>1 else Path('C:/Windows/Fonts/msyh.ttc')
font_manager.fontManager.addfont(str(font))
plt.rcParams.update({'font.family':font_manager.FontProperties(fname=str(font)).get_name(),'axes.unicode_minus':False,'text.color':'#1b383c','xtick.color':'#355155','ytick.color':'#355155','figure.facecolor':'#fafbf9','axes.facecolor':'#fafbf9','font.size':12})
jade='#006f76'
amber='#bc5326'
plum='#63548c'
dark='#193a3c'
muted='#527179'
def tech(x,y,text,size=13,**kw):return ax.text(x,y,text,fontsize=size,**kw)
def spine(x,y,c):
 p=np.c_[x,y]
 segs=np.stack([p[:-1],p[1:]],axis=1)
 ax.add_collection(LineCollection(segs,linewidths=np.linspace(13,2,len(segs)),colors=c,capstyle='round',zorder=3))
 ax.scatter(x[::6],y[::6],s=11,color='#f4fafa',zorder=5)
 ax.scatter(x[0],y[0],s=216,color=c,zorder=4)
 ax.scatter(x[0],y[0],s=40,color='#eefaf9',zorder=5)
def caption(x,t):tech(x,.45,t,11.5,color=muted)
fig,ax=plt.subplots(figsize=(13.6,4.05))
fig.subplots_adjust(0,0,1,1)
ax.set_xlim(0,33);ax.set_ylim(0,9.75);ax.axis('off')
for x in [11,22]:ax.plot([x,x],[.68,9.04],lw=1,color='#cbdcda')
for x,letter,title in [(0,'A','早期原型 · 整体转向'),(11,'B','UE5 · 沿航迹定位'),(22,'C','UE5 · 叠加局部摆动')]:
 tech(x+.65,8.43,letter,14,color=jade,weight='bold')
 tech(x+1.5,8.42,title,15,weight='bold')
u=np.linspace(0,1,73)
x=5.45+3.65*(1-2*u)
ax.plot(x,4.85+0*u,ls='--',lw=2,color='#91a8a7')
a=.73
spine(5.45+(x-5.45)*np.cos(a),4.85+(x-5.45)*np.sin(a),dark)
ax.scatter([5.45],[4.85],facecolor=amber,edgecolor='white',s=110,zorder=6)
for b in [0,np.pi]:
 b=np.linspace(b,b+a,18)
 ax.plot(5.45+3.65*np.cos(b),4.85+3.65*np.sin(b),color=amber,lw=2)
tech(4.8,5.5,'中心',10,color=amber,ha='right')
caption(.65,'整条躯干围绕同一中心转动。')
x=9.45-8*u
y=4.55+1.97*np.cos(u*5.0+.25)
for k in [11,22]:
 ax.plot(x+k,y,color='#8aa5a8',lw=2,ls='--')
 d=u*.75*np.sin(u*13)
 if k==11:spine(x+k,y,jade)
 else:
  spine(x+k,y+d,jade)
  for ii in (32,42,53,61):
   ax.plot([x[ii]+k]*2,[y[ii],y[ii]+d[ii]],lw=1.9,color=amber,zorder=8)
tech(20.1,6.95,'龙首',10.5,color=jade,ha='center')
tech(25.3,6.38,'历史航迹',10.5,color=muted,ha='center')
ax.annotate('',xy=(24.2,5.5),xytext=(25.,6.18),arrowprops={'arrowstyle':'-','color':muted})
caption(11.65,'各节段依据弧长回溯龙首轨迹。')
caption(22.65,'摆幅随节段和局部曲率变化。')
fig.savefig(out/'motion-structure.png',dpi=158)
plt.close(fig)
rows=list(csv.DictReader((src/'evidence/crest71.csv').open(encoding='utf8')))
def field(k):return np.array([float(r[k])for r in rows])
t=field('time_s')
fig,ax=plt.subplots(figsize=(12.7,5.4))
fig.subplots_adjust(left=.08,right=.965,top=.82,bottom=.16)
ax.grid(color='#d9e1df',linewidth=.8,axis='y')
ax.set_xlim([0,7.0]);ax.set_ylim([427,506]);ax.set_xticks(range(8))
ax.set_xlabel('回放时间（秒）',labelpad=7)
ax.set_ylabel('高度（米）',labelpad=9)
ax.spines[['top','right','left']].set_visible(False)
ax.spines['bottom'].set_color('#b5c6c6')
ax.axvspan(4.2,181/30,color='#cee5dc',alpha=.5)
for i,label,c in [(0,'龙首',jade),(290,'躯干中段',amber),(600,'尾尖',plum)]:
 z=field('z'+str(i)+'_m')
 ax.plot(t,z,label=label,lw=2.65,color=c)
 if i!=600:
  j=np.argmax(z);assert j+1==(127 if i==0 else 182)
  ax.scatter(t[j],z[j],c=c,s=58,zorder=4,edgecolor='white')
  ax.text(t[j],z[j]+3.2,f'{t[j]:.2f} s',ha='center',fontsize=12,c=c)
ax.text(5.1,431,'龙首下降，中段仍上升',color='#386655',fontsize=10,ha='center')
fig.text(.035,.913,'翻身过程的分段高度',size=18,weight='bold')
ax.legend(ncol=3,loc='upper right',bbox_to_anchor=(1.,1.24),frameon=False)
fig.savefig(out/'crest-height.png',dpi=164)
plt.close(fig)

# The measured anchors are medians from the reviewed desktop replay.
# The earlier reference length is from the prior rig's specifications.
front=float(np.median(field('fore_m')))
back=float(np.median(field('hind_m')))
length=round(float(np.median(field('length_m'))),2)
assert 4.91<front<4.93 and 35.37<back<35.39 and length==64
old=56.
fig,ax=plt.subplots(figsize=(12.8,3.72))
fig.subplots_adjust(0,0,1,1)
ax.set_xlim(-12,71)
ax.set_ylim(-.6,5.9)
ax.axis('off')
tech(-9.9,5.05,'脊柱弧长与四肢位置',18,weight='bold')
tech(68,5.05,'桌面端动作实验  ／  单位   m',11,ha='right',color=muted)
for x,tag in [(0,'龙首'),(front,'前肢'),(back,'后肢')]:
 ax.plot([x,x],[1.03,3.56],color='#bfd0ca',lw=1.1,linestyle='--')
 tech(x,3.87,tag,12,ha='center')
for y,end,tag in [(3.,old,'调整前'),(1.20,length,'调整后')]:
 tech(-9.9,y,tag,13,va='center',weight='bold')
 ax.plot([0,front,back],[y]*3,lw=14,solid_capstyle='butt',color=dark)
 ax.plot([back,end],[y]*2,lw=14,solid_capstyle='butt',color=jade)
 ax.scatter([front,back],[y,y],s=77,color='white',edgecolor=dark,linewidth=1.6,zorder=4)
 tech(end+1.05,y,'%d'%end,13,weight='bold',va='center',color=dark)
ax.annotate('',xy=(front,2.10),xytext=(back,2.10),arrowprops={'arrowstyle':'<->','color':muted,'lw':1.15,'shrinkA':0,'shrinkB':0})
tech((front+back)/2,2.10,f'前后肢间距  {back-front:.2f}',11.6,va='center',ha='center',backgroundcolor='#fafbf9',color=muted)
ax.plot([old,old],[1.27,2.64],color=amber,lw=1.3,linestyle='--')
ax.plot([old,length],[1.2,1.2],lw=14,solid_capstyle='butt',color=amber)
tech(60,.37,'增加 8 m',11.5,ha='center',color=amber,weight='bold')
tech((old+back)/2,3.,f'尾段  {old-back:.2f}',11.7,color='white',va='center',ha='center')
tech((length+back)/2,1.20,f'尾段  {length-back:.2f}',11.7,color='white',va='center',ha='center')
fig.savefig(out/'body-length.png',dpi=163)
plt.close(fig)
