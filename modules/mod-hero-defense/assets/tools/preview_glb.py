# Blender: nahled GLB do PNG.
# Pouziti: blender -b --python preview_glb.py -- <vstup.glb> <vystup.png>
import sys, math
import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst = argv[0], argv[1]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=src)

scene = bpy.context.scene
scene.render.engine = 'BLENDER_WORKBENCH'
scene.display.shading.light = 'STUDIO'
scene.display.shading.color_type = 'TEXTURE'
scene.render.resolution_x = 800
scene.render.resolution_y = 600
scene.render.filepath = dst

cam_data = bpy.data.cameras.new("cam")
cam = bpy.data.objects.new("cam", cam_data)
scene.collection.objects.link(cam)
scene.camera = cam
target = Vector((0, 0, 0.85))
cam.location = Vector((3.4, -3.4, 2.6))
cam.rotation_euler = (target - cam.location).to_track_quat('-Z', 'Y').to_euler()

bpy.ops.render.render(write_still=True)
print("written", dst)
