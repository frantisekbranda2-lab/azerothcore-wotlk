# Blender: OBJ + textura -> GLB se zmensenou texturou a pocatkem uprostred zakladny.
# Pouziti: blender -b --python obj_to_glb.py -- <vstup.obj> <vystup.glb> <velikost_textury>
import sys
import bpy
from mathutils import Vector

argv = sys.argv[sys.argv.index("--") + 1:]
src, dst, tex_size = argv[0], argv[1], int(argv[2])

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.wm.obj_import(filepath=src)

meshes = [o for o in bpy.context.scene.objects if o.type == 'MESH']
print("objects:", [o.name for o in meshes])

# Zmensit textury.
for img in bpy.data.images:
    if img.size[0] > tex_size or img.size[1] > tex_size:
        print("scale", img.name, tuple(img.size), "->", tex_size)
        img.scale(tex_size, tex_size)
        img.pack()

# Natoceni z importu (OBJ je Y nahoru) zapect do geometrie.
for o in meshes:
    o.data.transform(o.matrix_world)
    o.matrix_world.identity()

# Pocatek do stredu zakladny (Blender je Z nahoru).
for o in meshes:
    pts = [v.co.copy() for v in o.data.vertices]
    mn = Vector((min(p.x for p in pts), min(p.y for p in pts), min(p.z for p in pts)))
    mx = Vector((max(p.x for p in pts), max(p.y for p in pts), max(p.z for p in pts)))
    shift = Vector(((mn.x + mx.x) / 2, (mn.y + mx.y) / 2, mn.z))
    o.data.transform(__import__("mathutils").Matrix.Translation(-shift))
    o.location = (0, 0, 0)
    print("bbox size:", tuple(round(c, 3) for c in (mx - mn)), "tris:", sum(len(p.vertices) - 2 for p in o.data.polygons))

bpy.ops.export_scene.gltf(filepath=dst, export_format='GLB', export_image_format='AUTO', export_apply=True)
print("written", dst)
