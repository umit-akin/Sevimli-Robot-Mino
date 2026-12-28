# Blender render of v0.4.1 actual exported STL shell surfaces.
# Emission, status lens, connector insert, and screw heads are illustrative accessories.
import bpy, math
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
scene=bpy.context.scene
def mat(name,color,rough=.4,metal=.0,emit=None,strength=0):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
 p=m.node_tree.nodes.get("Principled BSDF");p.inputs["Base Color"].default_value=(*color,1);p.inputs["Roughness"].default_value=rough;p.inputs["Metallic"].default_value=metal
 if emit:
  p.inputs["Emission Color"].default_value=(*emit,1);p.inputs["Emission Strength"].default_value=strength
 return m
white=mat('Warm ivory',(.77,.75,.69),.42)
base=mat('Mint base',(.21,.49,.43),.5)
black=mat('Gloss smoked visor',(.007,.013,.018),.19,.16)
collar=mat('Flexible graphite collar',(.028,.032,.034),.62)
eye=mat('Illustrative OLED emission',(.04,.56,.53),.3,0,(.07,.95,.86),2.8)
dark=mat('Status window',(.018,.027,.029),.27)
floor=mat('Studio backdrop',(.72,.69,.66),.82)
steel=mat('Illustrative recessed M2 heads',(.27,.28,.28),.4,.75)
def import_stl(path,name,material,head=False,offset=0):
 before=set(bpy.data.objects)
 if hasattr(bpy.ops.wm,'stl_import'):bpy.ops.wm.stl_import(filepath=str(path),global_scale=.01)
 else:bpy.ops.import_mesh.stl(filepath=str(path),global_scale=.01)
 o=next(o for o in bpy.data.objects if o not in before)
 o.name=name;o.data.materials.append(material)
 for f in o.data.polygons:f.use_smooth=True
 if head:o.rotation_euler.x=math.pi/2;o.location.z=.98
 else:o.location.z=offset
 return o
H=root/'head'/'STL';B=root/'STL'
parts=[
 import_stl(B/'body_front.stl','Serviceable front body',white),
 import_stl(B/'body_rear.stl','Serviceable rear body',white),
 import_stl(B/'floor.stl','Lower cover',white),
 import_stl(B/'base_rim.stl','Accent',base,offset=-.022),
 import_stl(B/'collar.stl','Bellows',collar,offset=.65),
 import_stl(H/'Bas_on_prototip_MIKROFON.stl','Organic head front',white,True),
 import_stl(H/'Bas_arka_YAN_IZGARA_PROTOTIP.stl','Organic head back',white,True),
 import_stl(H/'Pleksi_3mm_Formlu_REFERANS.stl','Curved acrylic',black,True)]
# Representative screw heads fitted inside drilled CAD recesses; not an exact selected hardware model.
def screw_head(name,x,y,z):
 bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=.018,depth=.008,location=(x,y,z),rotation=(math.pi/2,0,0))
 o=bpy.context.object;o.name=name;o.data.materials.append(steel)
 # Small dark slot on outward (-Y) face for illustration only
 bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y-.0042,z))
 q=bpy.context.object;q.name=name+' slot';q.dimensions=(.018,.001,.003);q.data.materials.append(dark)
 return [o,q]
for xx in [-.267,.267]:
 for zz in [.855,1.105]:parts.extend(screw_head('Rear head M2',xx,-.088,zz))
for xx in [-.353,.353]:parts.extend(screw_head('Rear body M2',xx,-.044,.17))
# Face display projected onto visor for appearance; actual module has fixed emitted color.
def face_point(x,y):
 z=27.5-math.sqrt(51.5**2-x*x)-.12
 return (.01*x,-.01*z,.98+.01*y)
def disc(name,x,y,a,b,material):
 vs=[face_point(x,y)]+[face_point(x+a*math.cos(i*2*math.pi/64),y+b*math.sin(i*2*math.pi/64)) for i in range(64)]
 faces=[(0,i+1,(i+1)%64+1) for i in range(64)]
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],faces);mesh.update()
 o=bpy.data.objects.new(name,mesh);scene.collection.objects.link(o);o.data.materials.append(material);return o
parts.extend([disc('OLED eye L',-8.3,1.0,3.0,4.7,eye),disc('OLED eye R',8.3,1.0,3.0,4.7,eye)])
def curve_pts(name,points,r,material):
 c=bpy.data.curves.new(name,'CURVE');c.dimensions='3D';c.resolution_u=12;c.bevel_depth=r;c.bevel_resolution=4
 sp=c.splines.new('POLY');sp.points.add(len(points)-1)
 for p,xyz in zip(sp.points,points):p.co=(*xyz,1)
 ob=bpy.data.objects.new(name,c);scene.collection.objects.link(ob);ob.data.materials.append(material);return ob
parts.append(curve_pts('OLED smile',[face_point(x,-5.7+.11*x*x) for x in [i*.32 for i in range(-10,11)]],.006,eye))
# Tiny front status window is visual illustration of laser insert.
parts.append(curve_pts('Status lens',[(i*.01,.321-.00015*i*i,.07) for i in range(-10,11)],.018,dark))
parts.append(curve_pts('Status glow',[(i*.01,.339-.00015*i*i,.07) for i in range(-4,5)],.004,eye))
def group_at(parts,x,yaw):
 root=bpy.data.objects.new('MINO',None);scene.collection.objects.link(root)
 for o in parts:o.parent=root
 root.location=(x,0,0);root.rotation_euler.z=math.radians(yaw)
 return root
copies=[[o.copy() for o in parts] for _ in range(2)]
for l in copies:
 for o in l:scene.collection.objects.link(o)
group_at(parts,1.02,0);group_at(copies[0],0,-67);group_at(copies[1],-1.02,180)
# Ground, large studio light sources.
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.024));bpy.context.object.data.materials.append(floor)
def aim(o,target):o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def area(name,loc,energy,size,target=(0,0,.7)):
 bpy.ops.object.light_add(type='AREA',location=loc);o=bpy.context.object;o.name=name;o.data.energy=energy;o.data.shape='DISK';o.data.size=size;aim(o,target)
area('Softbox key',(-3,4,5),550,4);area('Fill',(4,2,3.5),280,4);area('Rim',(0,-3,4),450,3)
bpy.ops.object.camera_add(location=(0,6.5,2.9));cam=bpy.context.object;aim(cam,(0,0,.65));cam.data.type='ORTHO';cam.data.ortho_scale=3.25;scene.camera=cam
scene.render.engine='CYCLES';scene.cycles.samples=48;scene.cycles.use_denoising=False
scene.world.color=(.25,.25,.25)
scene.render.resolution_x=1500;scene.render.resolution_y=844;scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX'
scene.render.image_settings.file_format='PNG';scene.render.filepath=str(root/'MINO_v041_Son_Gorunum.png')
bpy.ops.render.render(write_still=True)
