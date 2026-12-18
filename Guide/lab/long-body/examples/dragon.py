"""Import WildCape's own XRMakeCommandlet export and animate it from poses.cpp.
The source game meshes must be supplied separately. Run inside Blender only."""
import sys, argparse, math, struct
from pathlib import Path
import bpy, numpy as np
from mathutils import Vector as V,Matrix,Quaternion
from math import sin,cos,pi
vtype=np.dtype([('p','<3f'),('n','<3f'),('bone','<f'),('mov','<f'),('uv','<2f'),('c','3u1'),('kind','u1'),('quill','<u2'),('extra','<u2')])
def get(p):
 with p.open('rb') as f:
  v,i=struct.unpack('<II',f.read(8));a=np.fromfile(f,vtype,v); t=np.fromfile(f,'<i4',i).reshape(-1,3)
  assert f.read(1)==b''
  return a,t

def obj(name,data):
    thing=bpy.data.objects.new(name,data);scene.collection.objects.link(thing);return thing
def skin(name,model,rig):
    v,t=get(model/(name+'.bin'))
    # UE uses the opposite winding. Use the supplied bind normals and colours.
    xyz=v['p'].copy();s=v['bone']*.125;xyz[:,0]-=s
    mesh=bpy.data.meshes.new(name)
    mesh.vertices.add(len(v));mesh.vertices.foreach_set('co',xyz.ravel())
    mesh.loops.add(t.size);mesh.loops.foreach_set('vertex_index',np.ascontiguousarray(t[:,::-1]).ravel())
    mesh.polygons.add(len(t));mesh.polygons.foreach_set('loop_start',np.arange(len(t),dtype=np.int32)*3)
    mesh.polygons.foreach_set('use_smooth',np.ones(len(t),dtype=bool));mesh.update(calc_edges=True)
    mesh.normals_split_custom_set_from_vertices(v['n'].tolist())
    rgb=v['c'].astype('f')/255.
    k=v['kind']
    gold=k==5
    if gold.any():
        u,vv=v['uv'][gold].T
        x=(u-12.49)*2.;y=(vv-.5)*2.
        pupil=np.clip((np.abs(x-.15*y)-.062)*36,0,1)*.98+.02
        edge=np.clip(1.32-1.4*(x*x+y*y),.045,1.)
        light=1.3*np.exp(-((x+.18)**2+(y-.28)**2)*108.)
        rgb[gold]=(pupil*edge)[:,None]*[1.,.58,.044]+light[:,None]
    color=mesh.color_attributes.new('Pigment','FLOAT_COLOR','POINT')
    color.data.foreach_set('color',np.column_stack((rgb,np.ones(len(rgb),'f'))).ravel())
    def material(title,eye):
        m=bpy.data.materials.new(title);m.use_nodes=True
        nodes=m.node_tree.nodes;wire=m.node_tree.links.new
        bs=nodes.get('Principled BSDF')
        tex=nodes.new('ShaderNodeVertexColor');tex.layer_name='Pigment';tex.location=(-460,80)
        wire(tex.outputs['Color'],bs.inputs['Base Color'])
        bs.inputs['Roughness'].default_value=.49 if name=='Mane' else .33
        bs.inputs['Metallic'].default_value=.08 if name=='Mane' else .22
        if eye:
            wire(tex.outputs['Color'],bs.inputs['Emission Color'])
            bs.inputs['Emission Strength'].default_value=1.45
        mesh.materials.append(m)
    material(name,False)
    if name=='Dragon':
        material('Amber',True)
        mesh.polygons.foreach_set('material_index',np.array(gold[t[:,0]],dtype='i4'))
    o=obj(name,mesh)
    groups=[o.vertex_groups.new(name=b.name) for b in rig.data.bones]
    # Stations every metre, plus four independent limbs with bind anchors from the export.
    paw=np.full(len(v),-1,dtype='i4')
    for end,marker in enumerate((6.5,46.75)):
        for side in (0,1):
            mask=(np.abs(s-marker)<.001)&((k==2+end)|((k>=8)&(k<=35)))&((v['p'][:,1]>=0)==bool(side))
            paw[mask]=75+2*end+side
    for g in range(75,79):
        ii=np.where(paw==g)[0].tolist()
        if ii:groups[g].add(ii,1.,'REPLACE')
    quantized=np.rint(s*16).astype('i4').clip(0,74*16)
    free=np.where(paw<0)[0]
    order=free[np.argsort(quantized[free])]
    for indices in np.split(order,1+np.where(np.diff(quantized[order]))[0]):
        if len(indices)==0:continue
        g,f=divmod(int(quantized[indices[0]]),16);ii=indices.tolist()
        groups[g].add(ii,1.-f/16,'REPLACE')
        if f:groups[g+1].add(ii,f/16,'REPLACE')
    m=o.modifiers.new('Body motion','ARMATURE');m.object=rig;m.use_deform_preserve_volume=True
    print(name,len(v),len(t),'paw vertices',int((paw>=0).sum()),flush=True)
    return o

def skeleton():
    sk=bpy.data.armatures.new('WildCape')
    rig=obj('LongBody',sk)
    bpy.context.view_layer.objects.active=rig;rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    for j in range(79):
        b=sk.edit_bones.new('Spine%02d'%j if j<75 else 'Limb%d'%(j-75))
        p=(-j,0.,0.) if j<75 else (-6.5 if j<77 else -46.75,-.7 if j%2 else .7,-.28)
        b.head=p;b.tail=V(p)+V((0,1,0))
    bpy.ops.object.mode_set(mode='OBJECT')
    rig.show_in_front=False;rig.hide_render=True
    sk.display_type='STICK'
    return rig

def setup():
    scene.render.engine='CYCLES';scene.cycles.device='CPU';scene.cycles.samples=9
    scene.cycles.max_bounces=1;scene.cycles.use_denoising=True
    scene.render.resolution_x=1600;scene.render.resolution_y=900;scene.render.resolution_percentage=100
    scene.render.fps=24;scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGB'
    scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
    scene.view_settings.exposure=.36
    world=bpy.data.worlds.new('Night');scene.world=world;world.use_nodes=True
    world.color=(.008,.018,.025)
    n=world.node_tree.nodes;wire=world.node_tree.links.new
    path=n.new('ShaderNodeLightPath')
    tint=n.new('ShaderNodeMixRGB')
    wire(path.outputs['Is Camera Ray'],tint.inputs[0])
    tint.inputs[1].default_value=(.35,.47,.56,1)
    tint.inputs[2].default_value=(.006,.019,.034,1)
    wire(tint.outputs[0],n['Background'].inputs[0])
    cam=bpy.data.cameras.new('Lens');cam.type='ORTHO';cam.clip_end=850
    eye=obj('Camera',cam);scene.camera=eye
    eye.rotation_mode='QUATERNION';cam.ortho_scale=16.8
    look=V((.62,-1,.31)).normalized();eye.location=look*210+V((-.3,0,0))
    eye.rotation_quaternion=(-look).to_track_quat('-Z','Y')
    for axis,intensity,c in [((-.56,.6,-.85),3.45,(1,.88,.7)),((-.29,-1,-.4),4.9,(.47,.85,1)),((1.,.25,-.36),2.1,(1,.61,.32))]:
        sun=bpy.data.lights.new("Studio",'SUN');sun.energy=intensity;sun.color=c;sun.angle=.28
        obj('Light',sun).rotation_euler=V(axis).to_track_quat('-Z','Y').to_euler()
    sh=scene.display.shading;sh.light='STUDIO';sh.color_type='VERTEX';sh.background_type='WORLD'
    sh.show_cavity=True;sh.cavity_type='SCREEN';sh.show_specular_highlight=True
    sh.curvature_ridge_factor=.65;sh.curvature_valley_factor=.75;scene.display.render_aa='5'
    return eye

if __name__=='__main__':
    if not bpy.app.background:raise RuntimeError('Use a separate background process')
    ap=argparse.ArgumentParser()
    ap.add_argument('source',type=Path);ap.add_argument('out',type=Path);ap.add_argument('--motion',type=Path)
    ap.add_argument('--still',action='store_true')
    args=ap.parse_args(sys.argv[sys.argv.index('--')+1:])
    out=args.out.resolve();out.mkdir(exist_ok=False,parents=True)
    bpy.ops.wm.read_factory_settings(use_empty=True);scene=bpy.context.scene
    eye=setup();rig=skeleton()
    for name in ('Dragon','Mane'):skin(name,args.source,rig)
    if args.motion:
        sys.dont_write_bytecode=True;sys.path.insert(0,str(Path(__file__).resolve().parent))
        from animate import animate
        animate(scene,rig,eye,args.motion)
    scene.render.filepath='//frames/dragon_'
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'Longqi.blend'),compress=True)
    if args.still:
        scene.render.filepath=str(out/'portrait.png');bpy.ops.render.render(write_still=True)
