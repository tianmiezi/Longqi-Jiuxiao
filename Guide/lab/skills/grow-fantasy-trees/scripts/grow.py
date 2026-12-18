"""Run only with blender -b --factory-startup --python-exit-code 1 -P grow.py -- recipe.json new_dir"""
import sys, json, random, math, argparse
from pathlib import Path
sys.dont_write_bytecode=True
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy, numpy as np
from mathutils import Matrix, Vector as V, Quaternion
from spray import sprig, bake_spray, bark
Z=V((0,0,1))
def norm(v):
    if v.length<1e-6:raise ValueError('Repeated control point or collapsed frame')
    return v.normalized()

def make_mesh(name,verts,faces,tex,mat,colors=None):
    me=bpy.data.meshes.new(name)
    me.from_pydata(verts,[],faces)
    me.materials.append(mat)
    me.update()
    if me.validate(verbose=False):raise ValueError('Invalid topology '+name)
    if tex:
        uv=me.uv_layers.new(name="UVMap")
        flat=np.array(tex,np.float32).reshape((-1,2))
        if len(flat)!=len(me.loops):raise ValueError("UV mismatch")
        uv.data.foreach_set('uv',flat.flatten())
    if colors is not None:
        attr=me.color_attributes.new(name="Tint",type='FLOAT_COLOR',domain='POINT')
        for d,c in zip(attr.data,colors):d.color=(*np.power(c,2.2),1)
    return me

def material(name,image=None,normal=None,clip=False):
    m=bpy.data.materials.new(name)
    if bpy.app.version<(5,0):m.use_nodes=True
    nd=m.node_tree.nodes; link=m.node_tree.links.new
    shader=nd.get('Principled BSDF')
    shader.inputs['Roughness'].default_value=.77
    if image:
        tex=nd.new('ShaderNodeTexImage');tex.location=(-680,390)
        tex.image=bpy.data.images.load(str(out/image))
        link(tex.outputs['Color'],shader.inputs['Base Color'])
        if clip:
            gate=nd.new('ShaderNodeMath');gate.operation='GREATER_THAN';gate.location=(-330,150)
            gate.inputs[1].default_value=.45
            link(tex.outputs['Alpha'],gate.inputs[0]);link(gate.outputs[0],shader.inputs['Alpha'])
        t=nd.new('ShaderNodeTexImage');t.location=(-670,-110)
        t.image=bpy.data.images.load(str(out/normal));t.image.colorspace_settings.name='Non-Color'
        n=nd.new('ShaderNodeNormalMap');n.location=(-350,-180)
        n.inputs['Strength'].default_value=.7
        link(t.outputs['Color'],n.inputs['Color']);link(n.outputs['Normal'],shader.inputs['Normal'])
    else:
        v=nd.new('ShaderNodeVertexColor');v.layer_name='Tint';v.location=(-500,110)
        link(v.outputs['Color'],shader.inputs['Base Color'])
    return m

def item(coll,mesh,name):
    obj=bpy.data.objects.new(name,mesh)
    coll.objects.link(obj)
    return obj

def interpolate(path,u):
    # Interpolating Catmull-Rom curve through hand-picked branch elbows.
    k=min(len(path)-2,int(u)); f=u-k
    a,b,c,d=[path[max(0,min(len(path)-1,k+j))] for j in (-1,0,1,2)]
    return .5*(2*b+(c-a)*f+(2*a-5*b+4*c-d)*f*f+(-a+3*b-3*c+d)*f**3)

def construct(cfg):
    rng=random.Random(cfg['seed']);r=rng.uniform
    paths=[];sprays=[]
    trunk=list(map(V,cfg['trunk']))
    paths.append((trunk,0))
    for i in range(10):
        a=math.tau*i/10+r(-.19,.19)
        ax=V((math.cos(a),math.sin(a),0))
        cross=Z.cross(ax)
        ps=[]
        for x,y,z,w in [(1,0,r(9,15),r(3,4.5)),(6,1,6,3.55),(12,-.4,2.9,2.55),(r(15,19),-1,.8,1.72),(r(21,26),1,-.12,.28)]:
            p=x*ax+y*cross*r(-2,2)+Z*z
            ps.append(V((*p,w)))
        paths.append((ps,1))
    for tier in cfg['shelves']:
        base=trunk[tier['base']]
        root=V((*base.xyz,min(tier['knots'][0][3]*1.22,base.w)))
        limb=[root]+list(map(V,tier['knots']))
        paths.append((limb,1))
        for j in range(tier['count']):
            u=(j+r(.1,.9))/tier['count']
            anchor=interpolate(limb,(.095+.905*u)*(len(limb)-1))
            reach=tier['radius']*r(.22,1.1)
            extent=tier['depth']*r(.09,1.05)*(-1 if j%2 else 1)
            center=anchor.xyz+V((reach,extent,r(4,10)))
            center.z=.52*center.z+.48*(limb[-1].z+7)+r(-2.4,2.4)
            mid=anchor.xyz.lerp(center,.41)+V((r(-1.35,2.65),r(-2.5,2.5),r(-3,1)))
            split=mid.lerp(center,.58)+V((r(-1.7,1.3),r(-1.5,1),r(-1.35,.8)))
            paths.append(([V((*anchor.xyz,min(anchor.w*.82,.86))),V((*mid,.46)),V((*split,.28)),V((*center,.14))],2))
            # Distribute fans in a shallow dome. Each has its own tangent frame.
            turn=r(0,math.tau)
            for k in range(cfg['sprays']):
                az=k*2.39996323+turn
                direction=V((math.cos(az),math.sin(az),0))
                distance=(k/(cfg['sprays']-1))**.6
                size=r(4.9,8.3)
                tip=center+direction*(r(1.6,4.2)*distance)+Z*(1.6-2.1*distance+r(-.65,.65))
                slope=r(.47,1.15)-.48*distance
                axis=direction*math.cos(slope)+Z*math.sin(slope)
                across=norm(direction.cross(Z))
                across=Quaternion(axis,r(-.88,.88))@across
                normal=across.cross(axis)
                sprays.append((tip,across,axis,normal,size))
                paths.append(([V((*center,.135)),V((*tip,.06))],3))
    return paths,sprays

def timber(paths,high,mat):
    verts=[];faces=[];tex=[]
    for path,order in paths:
        sides=([32,19,8,5] if high else [14,9,4,3])[order]
        segs=([7,5,3,1] if high else [3,2,1,1])[order]*(len(path)-1)
        samples=[interpolate(path,j*(len(path)-1)/segs) for j in range(segs+1)]
        start=len(verts)
        s=0.;last=0.
        for j,p in enumerate(samples):
            axis=norm(samples[min(j+1,segs)].xyz-samples[max(0,j-1)].xyz)
            if j==0:
                u=norm((Z if abs(axis.z)<.85 else V((1,0,0))).cross(axis))
            else:
                u=norm(u-axis*axis.dot(u))
                s+=(p.xyz-samples[j-1].xyz).length
            v=axis.cross(u)
            for i in range(sides):
                a=math.tau*i/sides
                twist=a+.057*s
                h=1+.087*math.sin(5*twist)+.062*math.cos(3*twist)
                if high:h+=.028*math.cos(11*twist+1.3*math.sin(5*a+s*.26))
                verts.append(p.xyz+max(.03,p.w)*h*(math.cos(a)*u+math.sin(a)*v))
                if j:
                    x=start+(j-1)*sides+i;y=start+(j-1)*sides+(i+1)%sides
                    faces.append((x,y,y+sides,x+sides))
                    m,n=i/sides,(i+1)/sides
                    tex.extend(((m,last/14),(n,last/14),(n,s/14),(m,s/14)))
            last=s
        for j in (0,segs):
            ring=[start+j*sides+i for i in range(sides)]
            if j==0:ring.reverse()
            uv=[(.5+.4*math.cos(math.tau*i/sides),.5+.4*math.sin(math.tau*i/sides)) for i in range(sides)]
            if j==0:uv.reverse()
            for k in range(1,sides-1):
                faces.append((ring[0],ring[k],ring[k+1]))
                tex.extend((uv[0],uv[k],uv[k+1]))
    me=make_mesh('Heartwood',verts,faces,tex,mat)
    for poly in me.polygons:poly.use_smooth=len(poly.vertices)==4
    return me

def assemble(cfg,part):
    paths,sprays=construct(cfg)
    high=bpy.data.collections.new('HIGH | mesh sprays')
    low=bpy.data.collections.new('LOW | cutout sprays')
    for coll in [high,low]:scene.collection.children.link(coll)
    wood=material('Bark','bark.png','bark_n_gl.png')
    original=item(high,timber(paths,True,wood),'Trunk_Source')
    item(low,timber(paths,False,wood),'Trunk_LOD')
    p,f,c=part[:3]
    origin=part[3]
    p=p-origin
    twig=make_mesh('Fan',p.tolist(),f.tolist(),[],material('Leaf geometry'),c)
    verts=[];faces=[];tex=[]
    for tip,x,y,z,size in sprays:
        b=Matrix((x,y,z)).transposed()*size
        o=item(high,twig,'Spray')
        o.matrix_world=Matrix.Translation(tip)@b.to_4x4()
        n=len(verts)
        for u,v in [(0,0),(1,0),(1,1),(0,1)]:
            verts.append(tip+b@V((u-origin[0],v-origin[1],.035)))
            tex.append((u,v))
        faces.append((n,n+1,n+2,n+3))
    item(low,make_mesh('Fans',verts,faces,tex,material('Sprays','fan_rgba.png','fan_n_gl.png',True)),'Canopy_LOD')
    bpy.context.view_layer.update()
    def bounds(coll):
        pts=[o.matrix_world@V(b) for o in coll.objects for b in o.bound_box]
        return np.min(pts,axis=0),np.max(pts,axis=0)
    # Compute the actual canopy extrema from sprig vertices (not loose bounding boxes).
    top=max(max((o.matrix_world@v.co).z for v in o.data.vertices) if o==original else
            np.max(p@np.array(o.matrix_world[2][:3]))+o.matrix_world.translation.z for o in high.objects)
    bottom=min(v.co.z for v in original.data.vertices)
    scale=cfg['height_m']/(top-bottom)
    global_matrix=Matrix.Rotation(math.radians(cfg['wind_deg']),4,'Z')@Matrix.Scale(scale,4)@Matrix.Translation((0,0,-bottom))
    for coll in [high,low]:
        for obj in coll.objects:obj.matrix_world=global_matrix@obj.matrix_world
    bpy.context.view_layer.update()
    def count(coll):return sum(sum(len(f.vertices)-2 for f in o.data.polygons) for o in coll.objects)
    th=count(high);tl=count(low)
    report.update({'source_triangles':th,'lod_triangles':tl,'sprays':len(sprays),'height_m':cfg['height_m'],'reduction':round(1-tl/th,5)})
    return high,low,bounds(low)

def present(hi,lo,bounds,angles):
    scene.render.engine='CYCLES'
    scene.cycles.device='CPU'
    scene.cycles.samples=12
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=1
    scene.cycles.transparent_max_bounces=32
    scene.render.resolution_x=760;scene.render.resolution_y=660;scene.render.resolution_percentage=100
    scene.render.image_settings.file_format='PNG'
    scene.render.image_settings.color_mode='RGBA'
    scene.render.film_transparent=True
    world=bpy.data.worlds.new('Clear day');scene.world=world
    if bpy.app.version<(5,0):world.use_nodes=True
    bg=world.node_tree.nodes.get("Background")
    bg.inputs[0].default_value=(.72,.85,1.,1)
    bg.inputs[1].default_value=1.05
    sun=bpy.data.lights.new("Key",'SUN');sun.energy=3.25;sun.angle=.21
    key=bpy.data.objects.new("Key",sun);scene.collection.objects.link(key)
    key.rotation_euler=V((.52,.72,-1)).to_track_quat('-Z','Y').to_euler()
    cam=bpy.data.cameras.new('Compare');cam.type='ORTHO'
    eye=bpy.data.objects.new("Compare",cam);scene.collection.objects.link(eye);scene.camera=eye
    center=V((bounds[0]+bounds[1])/2)
    span=V(bounds[1]-bounds[0])
    for label,direction in [('overhead',(0,-.001,1)),('side',(1,0,.04)),('front',(0,-1,.012))]:
        if label not in angles:continue
        eye.location=center+norm(V(direction))*span.length*1.45
        eye.rotation_euler=(-V(direction)).to_track_quat('-Z','Y').to_euler()
        cam.clip_end=span.length*6.
        cam.ortho_scale=max(span.x,span.y,span.z*760/660)*1.08
        for coll,tag in [(hi,'source'),(lo,'lod')]:
            hi.hide_render=(coll!=hi);lo.hide_render=(coll!=lo)
            scene.render.filepath=str(out/(label+'_'+tag+'.png'))
            bpy.ops.render.render(write_still=True)
    hi.hide_viewport=True
    hi.hide_render=True;lo.hide_render=False

def export(low):
    bpy.ops.object.select_all(action='DESELECT')
    for o in low.objects:o.select_set(True)
    tree=bpy.data.materials['Sprays'].node_tree
    clip=next(n for n in tree.nodes if n.type=='MATH')
    alpha=tree.nodes.get('Principled BSDF').inputs['Alpha']
    tree.links.new(clip.inputs[0].links[0].from_socket,alpha)
    bpy.ops.export_scene.gltf(filepath=str(out/'tree.glb'),export_format='GLB',use_selection=True,
                              export_tangents=True,export_yup=True,export_image_format='AUTO')
    tree.links.new(clip.outputs[0],alpha)
    import struct
    path=out/'tree.glb';raw=path.read_bytes()
    n=struct.unpack_from('<I',raw,12)[0];data=json.loads(raw[20:20+n])
    for mesh in data['meshes']:
        for section in mesh['primitives']:
            if not {'POSITION','NORMAL','TEXCOORD_0','TANGENT'}.issubset(section['attributes']):
                raise ValueError('Missing vertex basis '+mesh['name'])
    for m in data['materials']:
        m['doubleSided']=True
        if m['name']=='Sprays':m.update(alphaMode='MASK',alphaCutoff=.45)
        if 'normalTexture' not in m or 'baseColorTexture' not in m['pbrMetallicRoughness']:
            raise ValueError('Missing map in '+m['name'])
    # Require explicit mask handling even if the exporter inferred BLEND.
    metadata=json.dumps(data,ensure_ascii=True,separators=(',',':')).encode()
    metadata+=b' '*((-len(metadata))%4)
    new=struct.pack('<4sIII4s',b'glTF',2,len(raw)+len(metadata)-n,len(metadata),b'JSON')+metadata+raw[20+n:]
    path.write_bytes(new)
    report.update({'glb_bytes':len(new),'maps_embedded':len(data['images'])})

if __name__=='__main__':
    if not bpy.app.background:raise RuntimeError('Run in a separate background process')
    ap=argparse.ArgumentParser()
    ap.add_argument('recipe',type=Path);ap.add_argument('folder',type=Path)
    ap.add_argument('--views',nargs='*',choices=['overhead','front','side'],default=['overhead','front','side'])
    args=ap.parse_args(sys.argv[sys.argv.index('--')+1:])
    out=args.folder.resolve()
    cfg=json.loads(args.recipe.read_text(encoding='utf-8-sig'))
    if not (0<cfg['height_m']<=1000 and 2<=cfg['sprays']<=32 and cfg['texture'] in (256,512,1024,2048)
            and cfg['shelves'] and 1<=sum(s['count'] for s in cfg['shelves'])*cfg['sprays']<=6000):
        raise ValueError('Invalid size, density or texture resolution')
    out.mkdir(parents=True,exist_ok=False)
    (out/'recipe.json').write_text(json.dumps(cfg,indent=2),encoding='utf8')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    part=sprig(cfg['seed'])
    report={'blender':bpy.app.version_string,'fan':bake_spray(part,cfg['texture'],out)}
    bark(cfg['texture'],out)
    hi,lo,bounds=assemble(cfg,part)
    export(lo)
    # Render the actual reimported artifact to catch masking, UV and unit errors.
    lo.hide_render=True
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.gltf(filepath=str(out/'tree.glb'))
    check=bpy.data.collections.new("Read back")
    scene.collection.children.link(check)
    pieces=[o for o in bpy.context.selected_objects if o.type=='MESH']
    if len(pieces)!=2:raise ValueError("Unexpected mesh count")
    for o in pieces:
        for coll in list(o.users_collection):coll.objects.unlink(o)
        check.objects.link(o)
    bpy.context.view_layer.update()
    coords=[(o.matrix_world@v.co).z for o in pieces for v in o.data.vertices]
    report['glb_height_m']=round(max(coords)-min(coords),4)
    report['glb_triangles']=sum(len(o.data.polygons) for o in pieces)
    if abs(report['glb_height_m']/cfg['height_m']-1)>.08 or report['glb_triangles']!=report['lod_triangles']:
        raise ValueError("Size or topology changed during export")
    print('TREE',report,flush=True)
    (out/'mesh.json').write_text(json.dumps(report,indent=2),encoding='utf8')
    present(hi,check,bounds,args.views)
    for o in pieces:bpy.data.objects.remove(o,do_unlink=True)
    bpy.data.collections.remove(check)
    lo.hide_render=False
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(out/'tree.blend'),compress=True)
