"""UE material generator. Only touches /Game/XR. Run using UnrealEditor-Cmd -run=pythonscript."""
import unreal as u
from pathlib import Path
L=u.MaterialEditingLibrary;A=u.EditorAssetLibrary
def make(name,blend=None,cull=False):
 global m
 root='/Game/XRKit' if name in ('M_Vambrace26','M_Cabin26','M_Cabin27','M_Prologue32') else '/Game/XRFlight'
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
 for k,v in dict(filename=str(Path(__file__).resolve().parent/'Verse34'/(name+'.png')),destination_path='/Game/XRKit',automated=True,replace_existing=True,replace_existing_settings=True,save=False).items():tx.set_editor_property(k,v)
 u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([tx])
 t=A.load_asset('/Game/XRKit/'+name)
 assert t
 t.set_editor_property('srgb',not mask)
 t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS if mask else u.TextureCompressionSettings.TC_DEFAULT)
 t.set_editor_property('never_stream',True)
 # Keep the original brush mask as source. Two power-of-two axes give a
 # complete mip chain on both ASTC and the preview backend.
 t.set_editor_property('power_of_two_mode',u.TexturePowerOfTwoSetting.RESIZE_TO_SPECIFIC_RESOLUTION)
 t.set_editor_property('resize_during_build_x',2048)
 t.set_editor_property('resize_during_build_y',1024)
 t.set_editor_property('mip_gen_settings',u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
 t.set_editor_property('address_x',u.TextureAddress.TA_CLAMP)
 t.set_editor_property('address_y',u.TextureAddress.TA_CLAMP)
 assert A.save_loaded_asset(t,False)
 return t
quote=panelTexture('T_Prologue32',True)
make('M_Prologue32',u.BlendMode.BLEND_TRANSLUCENT)
m.set_editor_property('disable_depth_test',True)
ink=node('TextureObject',-1000,120,texture=quote,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
brush=(Path(__file__).resolve().parent/'Verse34'/'Prologue34.ush').read_text(encoding='utf8')
line=custom('Running script on black',brush,dict(UV=node('TextureCoordinate',-1210,310),Verse=ink,Fade=var('Prologue',(0.,1.,0.))),4)
for i in (0,1):
 slot=node('ComponentMask',-290,190*i-77,r=not i,g=not i,b=not i,a=bool(i))
 assert L.connect_material_expressions(line,'',slot,'')
 target(slot,'','OPACITY' if i else 'EMISSIVE_COLOR')
done()
u.log("XR_ASSETS_DONE T_Prologue32 M_Prologue32")
