"""UE material generator. Only touches /Game/XR. Run using UnrealEditor-Cmd -run=pythonscript."""
import unreal as u
from pathlib import Path
L=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
def make(name,blend=None,cull=False):
 global m
 root='/Game/XRKit' if name in ('M_Handpaint','M_Cabin') else '/Game/XRFlight'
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

import os
where=Path(os.getenv('LQ_TEX','E:/DVR/Index/Neo12'))
library=Path(__file__).resolve().parent / 'Shaders'
loaded={}
def data(name):
 if name in loaded:return loaded[name]
 path='/Game/XRFlight/T_'+name
 if not A.does_asset_exist(path) or name in os.getenv('LQ_REBAKE','').split(','):
    task=u.AssetImportTask()
    for k,v in dict(filename=str((library.parents[2]/'Cache/Survey' if name in ('SeaSounding','CoralLight','Livery26','SpaceShelf') else where)/('T_'+name+'.tga')),destination_path='/Game/XRFlight',automated=True,replace_existing=True,replace_existing_settings=True,save=False).items():
       task.set_editor_property(k,v)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    t=A.load_asset(path);assert t,path
    t.set_editor_property('srgb',False)
    t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
    t.set_editor_property('never_stream',True)
    t.set_editor_property('filter',u.TextureFilter.TF_TRILINEAR)
    if name in ('Chord17','Transmission22','Incident22'):
        t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP)
        t.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        t.set_editor_property('filter',u.TextureFilter.TF_BILINEAR)
    dirty=True
 else:
    t=A.load_asset(path);dirty=False
 # Preserve small slope changes, cloud transmission and the atmospheric limb.
 # The 512px sun and stellar dust lookup must not start at mip 3.
 # A 4x4 instead of 6x6 field atlas costs just under 3 MiB with mips.
 if name=='Weather' and not t.get_editor_property('never_stream'):
    t.set_editor_property('never_stream',True);dirty=True
 if name not in ('Glacial','Watershed'):
    q=u.TextureCompressionQuality.TCQ_HIGHEST
    if t.get_editor_property('compression_quality')!=q:
       t.set_editor_property('compression_quality',q);dirty=True
 if dirty:assert A.save_loaded_asset(t,False)
 loaded[name]=t
 return t
def tex(name):
 obj=data(name)
 assert obj,name
 return node('TextureObject',-1310,100,texture=obj,sampler_type=(u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if name in ('Chord17','Transmission22','Incident22') else u.MaterialSamplerType.SAMPLERTYPE_MASKS))
# Retain the PC data channels in linear space. The offshore and facies charts
# are non-periodic. Schist, firn and submerged beds wrap in metre coordinates.
def geology(name):
 path='/Game/World/T_'+name
 if path not in loaded:
    obj=A.load_asset(path)
    assert obj, path
    props={'srgb':False,'never_stream':True}
    if name!='Diorite':
        props.update(compression_settings=u.TextureCompressionSettings.TC_MASKS,
            compression_quality=u.TextureCompressionQuality.TCQ_HIGHEST,
            max_texture_size=4096)
    dirty=False
    for key,value in props.items():
        if obj.get_editor_property(key)!=value:
            obj.set_editor_property(key,value)
            dirty=True
    if dirty: assert A.save_loaded_asset(obj,False)
    u.log("SPACE_SURFACE %s %dx%d %s"%(name,obj.blueprint_get_size_x(),obj.blueprint_get_size_y(),obj.get_editor_property('compression_settings')))
    loaded[path]=obj
 return node('TextureObject',-1420,420,texture=loaded[path],sampler_type=(u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR if name=='Diorite' else u.MaterialSamplerType.SAMPLERTYPE_MASKS))
def read12(name):
 src=(library/(name+'.ush')).read_text('utf8')
 for key in ['Landmass','TidalLight','Sounding','Atoll']:
    if '/* '+key+' */' in src:src=src.replace('/* '+key+' */',read12(key))
 if '/* STRAND27 */' in src:
    src=src.replace('/* STRAND27 */',read12('ShoreJoint27'))
 if '/* COLUMN */' in src:
    src=src.replace('/* COLUMN */',read12('Column17'))
 if '/* OCCULTATION19 */' in src:
    src=src.replace('/* OCCULTATION19 */',read12('Occultation19'))
 if '/* BANK20 */' in src:
    src=src.replace('/* BANK20 */',read12('Bank20'))
 return src
def vec(name):return var(name,(0.,0.,0.))
def pos():return node('WorldPosition',-1460,-80)
def eye():return node('CameraPositionWS',-1460,40)
def colour():return node('VertexColor',-1460,150)
def coords():return node('TextureCoordinate',-1460,245)
def clock():return node('Time',-1460,440)
def main_rgb(name,feeds):
 target(custom(name,read12(name),feeds),'','EMISSIVE_COLOR')
def dual(material,feed,output='OPACITY'):
 ret=custom(material,read12(material),feed,4,0)
 for i in (0,1):
  slot=node('ComponentMask',-290,190*i-77,r=not i,g=not i,b=not i,a=bool(i))
  assert L.connect_material_expressions(ret,'',slot,'')
  target(slot,'',output if i else 'EMISSIVE_COLOR')
for name in ['Weather','Crags','Blossom','Arbour','Tide','Tufts','Watershed','Glacial','Daylight','Passage','Nimbus','CloudPath19','CloudFlow20','CloudOptics20','Scute19','Biosphere17','Monsoon','Infinity','Anvil','Combers','WindSea','Mantle','Littoral','Transmission22','Incident22','Orogen','Cyclone','Hearth17','Country17','Cirque17','Arbour17','Bough17','Periderm17','Sounding21']:
 assert data(name)
 u.log('LQ_FIELD_READY '+name)
if os.getenv('LQ_TEXTURES_ONLY','')=='yes':
 u.log('XR_ASSETS_DONE')
else:
 exec((library/'graphs.py').read_text('utf8'))
