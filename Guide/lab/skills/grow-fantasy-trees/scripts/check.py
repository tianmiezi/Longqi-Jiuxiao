"""Check a generated tree. Use Python + numpy/Pillow or Blender background mode."""
import argparse, hashlib, json, struct, sys
from pathlib import Path
import numpy as np

def ensure(test,msg):
    if not test:raise ValueError(msg)

def image(path):
    try:
        from PIL import Image
        with Image.open(path) as im:return np.array(im.convert("RGBA"))/255.
    except ImportError:
        import bpy
        im=bpy.data.images.load(str(path.resolve()),check_existing=False)
        data=np.empty(len(im.pixels),np.float32)
        im.pixels.foreach_get(data)
        return data.reshape(im.size[1],im.size[0],4)[::-1]

def inspect_glb(path):
    raw=path.read_bytes()
    magic,v,size,js,tag=struct.unpack_from('<4sIII4s',raw)
    ensure(magic==b'glTF' and v==2 and size==len(raw) and tag==b'JSON','Invalid GLB container')
    doc=json.loads(raw[20:20+js])
    sz,tag=struct.unpack_from('<I4s',raw,20+js)
    offset=28+js
    ensure(offset+sz==size and tag==b'BIN\0','Invalid payload')
    def read(idx):
        spec=doc['accessors'][idx]
        view=doc['bufferViews'][spec['bufferView']]
        kind={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[spec['componentType']]
        dim={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[spec['type']]
        step=np.dtype(kind).itemsize
        return np.ndarray((spec['count'],dim),kind,raw,offset+view.get('byteOffset',0)+spec.get('byteOffset',0),
                          (view.get('byteStride',step*dim),step))
    ensure(len(doc['images'])==4,'Expected 4 embedded images')
    for texture in doc['images']:
        view=doc['bufferViews'][texture['bufferView']]
        start=offset+view.get('byteOffset',0)
        ensure(raw[start:start+8]==b'\x89PNG\r\n\x1a\n','Image missing')
    ensure(any(m.get('alphaMode')=='MASK' and m.get('doubleSided') for m in doc['materials']),'Missing two-sided cutout')
    count=0
    for mesh in doc['meshes']:
        for part in mesh['primitives']:
            values={k:read(part['attributes'][k]) for k in ['POSITION','TANGENT','NORMAL','TEXCOORD_0']}
            ensure(all(np.isfinite(a).all() for a in values.values()),'Nonfinite vertex')
            p=values['POSITION'];uv=values['TEXCOORD_0'];idx=read(part['indices']).reshape(-1,3)
            ensure(idx.max()<len(p),'Index outside mesh')
            ensure(np.linalg.norm(values['TANGENT'][:,:3],axis=1).min()>.95,'Missing tangents')
            u,v=(p[idx[:,i]]-p[idx[:,0]] for i in (1,2))
            ensure(np.min(np.linalg.norm(np.cross(u,v),axis=1))>1e-12,'Zero-area face')
            a,b=(uv[idx[:,i]]-uv[idx[:,0]] for i in (1,2))
            ensure(np.min(np.abs(a[:,0]*b[:,1]-a[:,1]*b[:,0]))>1e-12,'Collapsed UV')
            count+=len(idx)
    return count,hashlib.sha256(raw).hexdigest()

def check(root,limit,drift):
    manifest=json.loads((root/'mesh.json').read_text(encoding='utf8'))
    count,digest=inspect_glb(root/'tree.glb')
    ensure(count==manifest['glb_triangles']==manifest['lod_triangles']<manifest['source_triangles'],'Triangle mismatch')
    fan=manifest['fan']
    ensure(fan['edge_pixels']==0 and .02<fan['mask_fill']<.94 and fan['normal_std']>3,'Invalid bake')
    results={'sha256':digest,'triangles':count,'min_iou':limit,'max_area_drift':drift,'views':{}}
    for angle in ['front','side','overhead']:
        a,b=[image(root/(angle+'_'+level+'.png'))[:,:,3]>=.5 for level in ['source','lod']]
        ensure(a.shape==b.shape and a.sum()>0 and b.sum()>0,angle+' missing silhouette')
        for x in [a,b]:
            ensure(not (x[[0,-1],:].any() or x[:,[0,-1]].any()),angle+' clipped at image border')
        iou=float((a&b).sum()/(a|b).sum())
        change=float(b.sum()/a.sum()-1)
        results['views'][angle]={'iou':round(iou,5),'area_change':round(change,5)}
        ensure(iou>=limit and abs(change)<=drift,f'{angle}: IoU={iou:.3f}, area delta={change:.3f}')
    return results

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('--min-iou',type=float,default=.88)
    parser.add_argument('--max-area-drift',type=float,default=.08)
    parser.add_argument('--output',type=Path)
    a=parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    result=check(a.folder,a.min_iou,a.max_area_drift)
    rendered=json.dumps(result,indent=2)
    if a.output:
        with a.output.open('x',encoding='utf8') as f:f.write(rendered+'\n')
    print(rendered)
