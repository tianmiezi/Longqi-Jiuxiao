"""For an already animated Longqi.blend. Run with -P before -a."""
import bpy
s=bpy.context.scene
s.render.engine='BLENDER_WORKBENCH'
s.view_settings.exposure=1.18
s.render.resolution_x=1920;s.render.resolution_y=1080
s.display.render_aa='8'
s.render.image_settings.compression=12
# An elevation section, not a simulated liquid. Keep it behind the animal.
def section(name,z0,z1,y,rgb):
    m=bpy.data.meshes.new(name)
    m.from_pydata([(-320,y,z0),(370,y,z0),(370,y,z1),(-320,y,z1)],[],[(0,1,2,3)])
    attr=m.color_attributes.new('Water','FLOAT_COLOR','POINT')
    for q in attr.data:q.color=(*rgb,1)
    o=bpy.data.objects.new(name,m);s.collection.objects.link(o)
    o.hide_render=True;o.keyframe_insert(data_path='hide_render',frame=792)
    o.hide_render=False;o.keyframe_insert(data_path='hide_render',frame=793)
section('Section',-200,-16,100,(.014,.092,.146))
section('Mean water height',-15.94,-15.74,99,(.125,.386,.414))
s.frame_set(1)
