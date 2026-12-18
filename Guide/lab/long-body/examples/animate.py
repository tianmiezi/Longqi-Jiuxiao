"""Convert the controller's local frames into independent Blender pose channels."""
import bpy,numpy as np
from mathutils import Vector as V, Quaternion,Matrix
from math import sin,cos,pi
TITLES=('Watch','Lateral undulation','Sidewinding','Swimming','Gliding','Return','Loop','Coil and release','Tail flick','Dive and breach')
DURATIONS=(3,3,3,3,3,4,4,6,4,4)
def unit(a):return a/np.maximum(1e-9,np.linalg.norm(a,axis=-1,keepdims=True))
def curves(block,name):
    a=bpy.data.actions.new(name)
    block.animation_data_create()
    slot=a.slots.new(id_type=block.id_type,name=block.name)
    block.animation_data.action=a;block.animation_data.action_slot=slot
    return a.layers.new('Capture').strips.new(type='KEYFRAME').channelbags.new(slot).fcurves

def channel(curves,path,vals):
    data=np.asarray(vals)
    if len(data.shape)==1:data=data[:,None]
    if data.shape[1]==4:
        sign=np.where(np.sum(data[1:]*data[:-1],axis=1)<0.,-1,1)
        data=data*np.cumprod(np.r_[1,sign])[:,None]
    for i,x in enumerate(data.T):
        f=curves.new(path,index=i)
        f.keyframe_points.add(len(x))
        f.keyframe_points.foreach_set('co',np.column_stack((np.arange(1,len(x)+1),x)).astype('f').ravel())
        f.keyframe_points.foreach_set('interpolation',np.full(len(x),1,dtype='i4'))
        f.update()

def animate(scene,rig,eye,path):
    data=np.fromfile(path,'<f4').reshape(-1,149,8)
    total=sum(DURATIONS)*24
    if len(data)!=total:raise ValueError('Expected %d frames; got %d'%(total,len(data)))
    scene.frame_start=1;scene.frame_end=total
    ids=np.repeat(np.arange(len(DURATIONS)),np.array(DURATIONS)*24)
    p=data[:,:,:3];u=data[:,:,3:6]
    f=unit(-np.gradient(p,axis=1))
    f[:,0]=f[:,1];r=unit(np.cross(u,f));u=np.cross(f,r)
    bank=data[:,:,7:8];r,u=r*np.cos(bank)+u*np.sin(bank),u*np.cos(bank)-r*np.sin(bank)
    frames=np.stack((f,r,u),axis=3)
    action=curves(rig,'Longqi | 120Hz solver / 24fps playback')
    for k,b in enumerate(rig.pose.bones):
        b.rotation_mode='QUATERNION'
        rest=rig.data.bones[b.name].head_local
        anchor=np.array(rest)
        j=int(round(-anchor[0]*2))
        start=p[:,j]+frames[:,j]@np.array([0,anchor[1],anchor[2]])
        rotation=[]
        for i,m in enumerate(frames[:,j]):
            q=Matrix(m.tolist()).to_quaternion()
            if k>=75:
                side=1 if k%2==0 else -1
                # Additional limb cues are authored here, not part of the biological fit.
                phase=2*pi*.57*i/24+(k>=77)*pi+side*.75
                wet=data[i,j,6]
                swing=.28*sin(phase) if ids[i] in (1,2) else .07*sin(phase)
                flex=.52+.09*sin(phase*.47) if ids[i] not in (0,1,2) else .03
                q=q@Quaternion((0,1,0),flex+swing+.22*wet*sin(phase))@Quaternion((1,0,0),side*(.08+.24*wet*cos(phase)))
            rotation.append(tuple(q))
        channel(action,b.path_from_id('location'),start-anchor)
        channel(action,b.path_from_id('rotation_quaternion'),rotation)
    xyz=[];rot=[];lens=[]
    for idx,title in enumerate(TITLES):
        indices=np.where(ids==idx)[0]
        scene.timeline_markers.new(title,frame=int(indices[0])+1)
        vs=[[.75,-1,.31],[.06,-.42,1],[.21,-.48,1],[.22,-.3,1],[.22,-.82,.61],
            [.08,-.36,1],[.12,-1,.145],[.31,-.97,.61],[.02,-.48,1],[.04,-1,.16]]
        for m,i in enumerate(indices):
            t=m/(len(indices)-1)
            d=V(vs[idx])
            if idx==0:d=V((1.27-.85*t,-1,.32+.114*t))
            if idx==4:d=V((.86-.69*t,-1,.51+.32*t))
            if idx==7:d=V((.18+.88*t,-1,.72))
            d.normalize();q=(-d).to_track_quat('-Z','Y')
            cloud=np.vstack((p[i], p[i,0]+6.*f[i,0],p[i,-1]-9.*f[i,-1]))
            if idx==0:
                center=p[i,0]-f[i,0]*(.66+1.6*t)
                span=16.8+5*t
            else:
                A=np.array(q.to_matrix())
                co=cloud@A
                center=(co.min(0)+co.max(0))*.5@A.T
                size=np.ptp(co,axis=0)
                span=max(size[0]+7.,(size[1]+10.)*16/9,40)*1.082
                if idx==7:
                    center=.65*center+.35*(p[i,0]-np.array([15,0,4]))
                    span*=1.16
                if idx==8:span=max(93,span)
            xyz.append(np.array(center)+np.array(d)*210.)
            rot.append(tuple(q));lens.append(span)
        start=int(indices[0])
        # Smooth the camera inside the shot. Never interpolate across two shots.
        for seq in (xyz,lens):
            y=np.array(seq[start:])
            for j in range(len(y)):
                chunk=y[max(0,j-7):j+8]
                seq[start+j]=np.mean(chunk,axis=0) if seq is xyz else max(y[j],float(np.mean(chunk)))
    action=curves(eye,'Study | camera')
    channel(action,'location',xyz);channel(action,'rotation_quaternion',rot)
    channel(curves(eye.data,'Study | lens'),'ortho_scale',lens)
    for frame in (22,141,409,641,847):
        scene.frame_set(frame);bpy.context.view_layer.update()
        error=max((rig.pose.bones[k].head-V(p[frame-1,2*k])).length for k in range(75))
        print('frame',frame,'max anchor error',error,flush=True)
        if error>.0001:raise ValueError('Binding error')
    scene.frame_set(1)
