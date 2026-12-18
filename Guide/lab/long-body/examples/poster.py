"""A title render using the same geometry and pose as the animation. Fonts are read locally."""
import bpy,sys
from mathutils import Vector
from pathlib import Path
s=bpy.context.scene;s.frame_set(1);cam=s.camera
cam.data.animation_data_clear()
cam.data.ortho_scale=18.65
s.render.engine='CYCLES';s.cycles.samples=18
s.render.resolution_x=2560;s.render.resolution_y=1440
s.render.resolution_percentage=100
s.view_settings.exposure=.2
nodes=s.world.node_tree.nodes;wire=s.world.node_tree.links.new
mix=next(n for n in nodes if n.type=='MIX_RGB')
coord=nodes.new('ShaderNodeTexCoord');dist=nodes.new('ShaderNodeVectorMath');dist.operation='DISTANCE'
wire(coord.outputs['Window'],dist.inputs[0]);dist.inputs[1].default_value=(.719,.379,0)
bg=nodes.new('ShaderNodeValToRGB');bg.color_ramp.elements[0].color=(.053,.157,.166,1)
bg.color_ramp.elements[1].color=(.002,.005,.014,1)
bg.color_ramp.elements[1].position=.81
bg.color_ramp.interpolation='EASE'
wire(dist.outputs['Value'],bg.inputs[0]);wire(bg.outputs[0],mix.inputs[2])
def ink(name,rgb):
    m=bpy.data.materials.new(name);m.use_nodes=True
    n=m.node_tree.nodes;emit=n.new('ShaderNodeEmission')
    emit.inputs[0].default_value=(*rgb,1)
    m.node_tree.links.new(emit.outputs[0],next(node for node in n if node.type=='OUTPUT_MATERIAL').inputs[0])
    return m
def title(m,line,pos,size,font=None,spacing=1.):
    t=bpy.data.curves.new('Type','FONT');t.body=line;t.size=size
    t.space_character=spacing
    if font:t.font=bpy.data.fonts.load(font)
    ob=bpy.data.objects.new(line,t);s.collection.objects.link(ob)
    ob.parent=cam;ob.location=(*pos,-10);ob.visible_shadow=False
    ob.visible_diffuse=False;ob.visible_glossy=False;t.materials.append(m)
    return ob
args=sys.argv[sys.argv.index('--')+1:]
porcelain=ink('Ivory',(2.7,2.4,1.7));ochre=ink('Ochre',(1.58,.99,.41))
title(porcelain,'龙御九霄',(-8.43,2.14),1.84,args[0],.99)
title(ochre,'L   O   N   G   Q   I',(-8.09,1.55),.328,None,1.08)
s.render.filepath=str(Path(args[1]).resolve())
bpy.ops.render.render(write_still=True)
