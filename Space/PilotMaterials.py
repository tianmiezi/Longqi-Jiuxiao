"""UE material generator. Only touches /Game/XR. Run using UnrealEditor-Cmd -run=pythonscript."""
import unreal as u
from pathlib import Path
import os
L=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
def make(name,blend=None,cull=False):
 global m
 root='/Game/XRKit' if name in ('M_Vambrace26','M_Cabin26','M_Cabin27') else '/Game/XRFlight'
 path=root+'/'+name
 if A.does_asset_exist(path):
    m=A.load_asset(path)
    L.delete_all_material_expressions(m)
 else:m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,root,u.Material,u.MaterialFactoryNew())
 m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 m.set_editor_property('two_sided',not cull)
 m.set_editor_property('blend_mode',blend or u.BlendMode.BLEND_OPAQUE)
 m.set_editor_property('use_material_attributes',False)
 if blend==u.BlendMode.BLEND_TRANSLUCENT:m.set_editor_property('disable_depth_test',False)
def node(t,x,y,**k):
 a=L.create_material_expression(m,getattr(u,'MaterialExpression'+t),x,y)
 for name,val in k.items():a.set_editor_property(name,val)
 return a
def target(src,port,name):assert L.connect_material_property(src,port,getattr(u.MaterialProperty,'MP_'+name))
def custom(label,txt,feeds,kind=3,y=0):
 inputs=[]
 for key in feeds:
    entry=u.CustomInput();entry.set_editor_property('input_name',key);inputs.append(entry)
 r=node('Custom',-450,y,description=label,inputs=inputs,code=txt,output_type=getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(kind)))
 for key,item in feeds.items():
    if isinstance(item,tuple):item,slot=item
    else:slot=''
    assert L.connect_material_expressions(item,slot,r,key),key
 return r
def var(name,v):return node('VectorParameter',-1100,-315,parameter_name=name,default_value=u.LinearColor(*v,1.))
def done():
 L.layout_material_expressions(m)
 L.recompile_material(m)
 assert A.save_loaded_asset(m,False)
 u.log('XR_MAT '+m.get_name())


def panelTexture(name,mask):
 tx=u.AssetImportTask()
 for k,v in dict(filename=(Path(os.environ['LQ_SPACE_LABELS'])/(name+'.tga')).as_posix(),destination_path='/Game/XRKit',automated=True,replace_existing=True,replace_existing_settings=True,save=False).items():tx.set_editor_property(k,v)
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tx])
 t=A.load_asset('/Game/XRKit/'+name)
 assert t
 t.set_editor_property('srgb',not mask)
 t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if mask else u.TextureCompressionSettings.TC_DEFAULT)
 t.set_editor_property('never_stream',True)
 t.set_editor_property('compression_quality',u.TextureCompressionQuality.TCQ_HIGHEST)
 assert A.save_loaded_asset(t,False)
 return t
letters=panelTexture('T_Cabin27',True)
wash=panelTexture('T_Lacquer27',False)
make('M_Cabin27',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('disable_depth_test',True)
tex=node('TextureObject',-1400,-235,texture=letters,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
ink=node('TextureObject',-1400,-15,texture=wash,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
uvs=[node('TextureCoordinate',-1430,200+i*150,coordinate_index=i) for i in range(3)]
style=node('VertexColor',-1150,590)
panel=custom('Mountain pass',"""
float3 glyph=Texture2DSample(Stroke,StrokeSampler,AtlasXY).rgb;
float3 bg=Texture2DSample(Mist,MistSampler,Sheet).rgb;
float2 m=abs(Sheet-.5);
float2 q=abs(Strip-.5);
float focus=Style.r;
float title=Style.g;
float hint=Style.b;
float entry=saturate(1.-title-hint);
float active=step(.11,hint)*(1.-step(.72,hint));
hint=step(.72,hint);
entry=saturate(1.-title-hint);
float3 moon=float3(.898,.972,.892);
float3 gold=float3(1.,.731,.352);
float frame=min(.485-m.x,.482-m.y);
float arch=min(frame,.92-m.x-m.y);
float opacity=smoothstep(-.014,-.010,arch)*.992;
bg+=gold*(1.-smoothstep(.00045,.0022,abs(arch)))*.52;
bg+=gold*(1.-smoothstep(.00055,.00135,abs(arch-.005)))*.18;
float2 v=float2(q.x-.301,(q.y-.414)*.11);
float r=max(max(v.x,v.y),(v.x+v.y+.013)*.703);
float field=entry*(1.-smoothstep(-.001,.0009,r));
bg=lerp(bg,float3(.003,.024,.031),field*.51);
bg=lerp(bg,float3(.024,.202,.19),field*focus*(.68+.21*(1.-2.*q.y)));
float filigree=1.-smoothstep(.0005,.0023,abs(r));
float knob=abs(q.x-.269)+q.y*.099;
float jewel=1.-smoothstep(.001,.0024,abs(knob-.012));
float stripe=(1.-smoothstep(.0002,.0017,abs(v.y+.0455)))*smoothstep(.196,.219,q.x)*(1.-smoothstep(.232,.29,q.x));
bg+=gold*entry*(filigree*(.108+.72*focus)+jewel*focus+stripe*focus*.38);
bg+=gold*(1.-smoothstep(.0006,.0026,abs(q.x-.233)+q.y*.019))*.65*focus;
float check=1.-smoothstep(.012,.015,abs(Strip.x-.244)+q.y*.091);
bg=lerp(bg,float3(.48,1.,.81),active*check*(1.-focus));
float3 pigment=lerp(moon,gold,saturate(title+focus));
pigment=lerp(pigment,float3(.515,.789,.752),hint);
float3 color=lerp(bg,pigment,smoothstep(.11,.81,glyph.r));
color=lerp(color,float3(.937,.119,.063),smoothstep(.08,.72,glyph.b));
float2 pin=(Sheet-Pointer.xy)*float2(1.,Progress.b);
float radius=length(pin);
float circ=(1.-smoothstep(.00115,.0022,abs(radius-.012)));
float shadow=(1.-smoothstep(.0138,.016,radius))*.59;
float ring=saturate(16.*(Progress.r-(atan2(pin.x,-pin.y+.000001)*.159155+.5)));
float dotInk=1.-smoothstep(.0028,.0048,radius);
color=lerp(color,float3(.003,.035,.04),shadow*Pointer.z);
color+=Pointer.z*(gold*dotInk+circ*lerp(float3(.38,.53,.496),gold,ring)*(.46+.54*Progress.g));
return float4(color*View.OneOverPreExposure,opacity);
""",dict(Stroke=tex,Mist=ink,AtlasXY=uvs[0],Sheet=uvs[1],Strip=uvs[2],Style=style,Progress=var("Focus",(0.,0.,1.)),Pointer=var("Pointer",(.5,.5,0.))),4)
for rgb,dst in [(True,'EMISSIVE_COLOR'),(False,'OPACITY')]:
 part=node('ComponentMask',-200,234 if rgb else 450,r=rgb,g=rgb,b=rgb,a=not rgb)
 assert L.connect_material_expressions(panel,'',part,'')
 target(part,'',dst)
done()
# Both hands share a draw. UV x is distance along the silhouette, y selects a hand.
# Horns are the original surface on the head. This material shades only the hands.
def gauntlet():
 make('M_Vambrace26',u.BlendMode.BLEND_MASKED)
 m.set_editor_property('opacity_mask_clip_value',.34)
 pos=node('TextureCoordinate',-1080,145)
 tint=node('VertexColor',-1150,385)
 pattern=node('TextureCoordinate',-1090,221,coordinate_index=1)
 groups=node('TextureCoordinate',-1090,258,coordinate_index=2)
 normal=node('PixelNormalWS',-1220,500)
 view=node('CameraVectorWS',-1220,610)
 coverage=var('Coverage',(0.,0.,0.))
 hold=var('Clasp',(0.,0.,0.))
 args=dict(Cover=coverage,Active=hold,Coord=pos)
 shade="""
float side=saturate(Coord.y);
float reveal=lerp(Cover.r,Cover.g,side);
float grip=lerp(Active.r,Active.g,side);
float edge=saturate(1.-abs(dot(N,V)));
float gleam=edge*edge;
float3 surf=N*(dot(N,V)>0.?1.:-1.);
float3 h=normalize(float3(.32,-.62,.80)+V);
float spec=pow(saturate(dot(surf,h)),26.);
float wide=pow(saturate(dot(surf,h)),5.);
float light=saturate(dot(surf,float3(.35,-.47,.81))*.53+.47);
float lit=.34+.87*light+.17*wide;
float wave=1.-smoothstep(.0,.085,abs(Coord.x-1.16*reveal+.075));
"""
 shade+="""
float group=Style.x;
float scaled=1.-step(1.5,group);
float metal=step(1.5,group)*(1.-step(2.5,group));
float leaf=step(2.5,group)*(1.-step(3.5,group));
float pearl=step(3.5,group);
float2 q=Param.xy;
float2 tile=q*float2(1.03,1.);
float row=floor(tile.x);
float offset=frac(row*.5);
float fx=frac(tile.y+offset)-.5;
float scallop=frac(tile.x+.76*fx*fx);
float seam=smoothstep(.0,.092,scallop)*(1.-smoothstep(.887,1.,scallop));
float lip=smoothstep(.645,.859,scallop)*(1.-smoothstep(.87,.99,scallop));
float plate=.39+.64*seam+.16*lip+.16*scallop-.4*abs(fx);
float tip=(1.-smoothstep(.0,.08,abs(fx+.051)))*seam*.31;
float chevron=abs(frac(q.y*.5)-.5);
float engraving=1.-smoothstep(.017,.080,abs(q.x-.23-.96*chevron));
float grooves=smoothstep(.1,.21,q.x)*(1.-smoothstep(.79,.9,q.x));
float gild=.5+.47*grooves+.46*engraving+.105*cos(31.415*q.x);
float rib=(1.-smoothstep(.01,.09,abs(q.y)))*smoothstep(-.86,.4,q.x);
float3 copper=float3(.59,.32,.113);
float3 jade=float3(.038,.166,.151);
float3 trim=lerp(jade,copper,metal*.95);
float3 pierced=Tone*(1.+.02*grip)*lerp(1.,plate,scaled)*lerp(1.,gild,metal);
float3 base=pierced*lit*.77+trim*(.27*gleam+.25*wave+.17*wide+.79*spec);
base+=jade*(scaled*(tip+.33*lip)*(light+.16)+leaf*(.41*rib+.06));
base+=copper*(metal*(.22*engraving+.21*wide+.52*spec)+pearl*.31*spec);
base+=float3(.091,.126,.142)*gleam*gleam;
return base*View.OneOverPreExposure;
"""
 target(custom('Jade and bronze',shade,dict(args,Tone=tint,N=normal,V=view,Param=pattern,Style=groups)),'','EMISSIVE_COLOR')
 alpha="""
float side=saturate(Coord.y);
float reveal=lerp(Cover.r,Cover.g,side);
float grip=lerp(Active.r,Active.g,side);
"""
 alpha+="""
return saturate((reveal*1.18-Coord.x)*6.);
"""
 target(custom('Visibility',alpha,args,1,440),'','OPACITY_MASK')
 done()
gauntlet()
u.log('XR_ASSETS_DONE')
