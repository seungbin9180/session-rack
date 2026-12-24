"""Blender Cycles helpers + small sprites.  python render.py knobs|buttons|mics <inkdir> <outdir> [samples]   (big scenes: scenes.py)"""
import bpy, sys, os, json, math, random
from mathutils import Vector
what,INK,OUT=sys.argv[1:4]; SAMPLES=int(sys.argv[4]) if len(sys.argv)>4 else 96
L=json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),"layout.json")))
S=.01 # 1 px = .01 units
def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.device='CPU'; s.cycles.samples=SAMPLES
    s.cycles.use_denoising=True; s.cycles.max_bounces=8; s.cycles.transparent_max_bounces=8
    s.view_settings.view_transform='AgX'; s.view_settings.look='AgX - Medium High Contrast'
    w=bpy.data.worlds.new("w"); s.world=w; w.use_nodes=True; return s
def world(c,st): 
    b=bpy.context.scene.world.node_tree.nodes['Background']; b.inputs[0].default_value=(*c,1); b.inputs[1].default_value=st
def mat(name,col=(.02,.02,.02),metal=0,rough=.4,emit=None,es=0,trans=0,aniso=0,bump=None,coat=0):
    m=bpy.data.materials.new(name); m.use_nodes=True; b=m.node_tree.nodes['Principled BSDF']; I=b.inputs
    I['Base Color'].default_value=(*col,1); I['Metallic'].default_value=metal; I['Roughness'].default_value=rough
    I['Transmission Weight'].default_value=trans; I['Anisotropic'].default_value=aniso; I['Coat Weight'].default_value=coat
    if emit: I['Emission Color'].default_value=(*emit,1); I['Emission Strength'].default_value=es
    if bump: noise(m,b,*bump)
    return m
def noise(m,b,scale,strength,dist=.02):
    n=m.node_tree.nodes;l=m.node_tree.links
    tc=n.new('ShaderNodeTexCoord');mp=n.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=scale
    t=n.new('ShaderNodeTexNoise');t.inputs['Scale'].default_value=1;t.inputs['Detail'].default_value=4
    bp=n.new('ShaderNodeBump');bp.inputs['Strength'].default_value=strength;bp.inputs['Distance'].default_value=dist
    l.new(tc.outputs['Object'],mp.inputs[0]);l.new(mp.outputs[0],t.inputs['Vector']);l.new(t.outputs['Fac'],bp.inputs['Height']);l.new(bp.outputs[0],b.inputs['Normal'])
    return t
def add(o,m,bev=0,seg=3,smooth=True):
    o.data.materials.append(m)
    if bev: x=o.modifiers.new('b','BEVEL');x.width=bev;x.segments=seg;x.limit_method='ANGLE';x.angle_limit=.6
    if smooth:
        for p in o.data.polygons:p.use_smooth=True
        e=o.modifiers.new('w','WEIGHTED_NORMAL')if bev else None
    return o
def box(x,y,z,w,h,d,m,bev=0,seg=3):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z));o=bpy.context.object;o.scale=(w,h,d);bpy.ops.object.transform_apply(location=False,scale=True);return add(o,m,bev,seg,bool(bev))
def cyl(x,y,z,r,d,m,bev=0,v=64,rot=None,r2=None):
    bpy.ops.mesh.primitive_cone_add(vertices=v,radius1=r,radius2=r if r2 is None else r2,depth=d,location=(x,y,z),rotation=rot or (0,0,0));return add(bpy.context.object,m,bev)
def tor(x,y,z,R,r,m,rot=None):
    bpy.ops.mesh.primitive_torus_add(major_radius=R,minor_radius=r,major_segments=96,minor_segments=16,location=(x,y,z),rotation=rot or (0,0,0));return add(bpy.context.object,m)
def sph(x,y,z,r,m,sc=(1,1,1)):
    bpy.ops.mesh.primitive_uv_sphere_add(radius=r,location=(x,y,z),segments=64,ring_count=32);o=bpy.context.object;o.scale=sc;return add(o,m)
def lathe(prof,m,loc=(0,0,0),rot=(0,0,0),n=96):
    vs=[];fs=[]
    for i in range(n):
        a=2*math.pi*i/n
        vs+=[(r*math.cos(a),r*math.sin(a),z) for r,z in prof]
    k=len(prof)
    for i in range(n):
        for j in range(k-1):
            a,b=i*k+j,((i+1)%n)*k+j; fs.append((a,b,b+1,a+1))
    me=bpy.data.meshes.new('l');me.from_pydata(vs,[],fs);me.update();o=bpy.data.objects.new('l',me);bpy.context.collection.objects.link(o);o.location=loc;o.rotation_euler=rot;return add(o,m)
def area(loc,target,size,power,col=(1,1,1),sy=None):
    d=bpy.data.lights.new('a','AREA');d.energy=power;d.color=col;d.size=size
    if sy:d.shape='RECTANGLE';d.size_y=sy
    o=bpy.data.objects.new('a',d);bpy.context.collection.objects.link(o);o.location=loc;o.rotation_euler=(Vector(target)-Vector(loc)).to_track_quat('-Z','Y').to_euler();return o
def cam(loc,target,ortho=None,lens=50):
    d=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',d);bpy.context.collection.objects.link(o);o.location=loc
    v=Vector(target)-Vector(loc);o.rotation_euler=(0,0,0) if abs(v.x)+abs(v.y)<1e-6 else v.to_track_quat('-Z','Y').to_euler()
    if ortho:d.type='ORTHO';d.ortho_scale=ortho
    else:d.lens=lens
    bpy.context.scene.camera=o;return o
def shoot(s,name,w,h,alpha=False):
    s.render.resolution_x=w;s.render.resolution_y=h;s.render.film_transparent=alpha
    s.render.image_settings.file_format='PNG';s.render.image_settings.color_mode='RGBA' if alpha else 'RGB'
    s.render.filepath=os.path.join(OUT,name);bpy.ops.render.render(write_still=True)
def studio(cx,cy,sc=1):
    # overhead softbox, warm key from the left, cool rim from the right: shared so knobs match the rack
    world((.5,.55,.65),.16)
    area((cx-1*sc,cy+7*sc,6*sc),(cx,cy,0),7*sc,420*sc*sc,(1,.96,.9),2.5*sc)
    area((cx-8*sc,cy+1*sc,4*sc),(cx,cy,0),3*sc,150*sc*sc,(1,.85,.68))
    area((cx+8*sc,cy-1*sc,4*sc),(cx,cy,0),3*sc,110*sc*sc,(.7,.82,1))

def knobs():
    N=72
    for style in (sys.argv[5] if len(sys.argv)>5 else 'ABD'):
        if style in 'CD': chicken(style,N);continue
        s=reset();studio(0,0,1);s.cycles.samples=max(24,SAMPLES//2)
        f=mat('floor',(.2,.2,.2),0,.6);bpy.ops.mesh.primitive_plane_add(size=20);o=bpy.context.object;o.data.materials.append(f);o.is_shadow_catcher=True
        body=mat('body',(.011,.011,.012),0,.36,coat=.25,bump=((50,50,50),.05,.01));white=mat('white',(.9,.88,.82),0,.4,emit=(1,.97,.9),es=.25)
        al=mat('al',(.70,.71,.73) if style=='A' else (.80,.62,.36),1,.26,aniso=.8);dk=mat('dk',(.01,.01,.01),0,.4)
        # tapered, fluted grip : visible from straight above thanks to the taper
        n=240;fl=18 if style=='B' else 28;rings=[(1.0,.0),(1.0,.10),(.93,.16),(.90,.20),(.80,.95),(.77,1.03),(.70,1.06)] if style=='B' else [(1,0),(.985,.12),(.86,.9),(.82,.98),(.76,1.0)]
        vs=[];fs=[]
        for ri,(r,z) in enumerate(rings):
            for i in range(n):
                a=2*math.pi*i/n;g=(.5+.5*math.cos(a*fl))**2.2
                dep=(.075 if style=='B' else .05)*(1 if (ri>=(3 if style=='B' else 0) and ri<len(rings)-1) else (.4 if ri==len(rings)-1 else 0))
                q=r*(1-dep*g);vs.append((q*math.sin(a),q*math.cos(a),z))
        for j in range(len(rings)-1):
            for i in range(n):fs.append((j*n+i,j*n+i,)[0:1]+((j+1)*n+i,(j+1)*n+(i+1)%n,j*n+(i+1)%n))
        fs.append(tuple(range((len(rings)-1)*n,len(rings)*n))[::-1])
        me=bpy.data.meshes.new('k');me.from_pydata(vs,[],[f[::-1] for f in fs]);me.update();k=bpy.data.objects.new('k',me);bpy.context.collection.objects.link(k);add(k,body)
        e=k.modifiers.new('e','EDGE_SPLIT');e.split_angle=.7
        zt=rings[-1][1];parts=[k]
        capr=.60 if style=='B' else .62
        cap=lathe([(0,zt+.035),(capr-.05,zt+.03),(capr,zt+.012),(capr,zt-.02)],al);parts.append(cap)
        if style=='A':
            parts.append(box(0,.36,zt+.034,.075,.50,.02,dk,.005)); parts.append(box(0,.77,zt-.03,.07,.24,.09,white,.01))
        else:
            parts.append(box(0,.68,zt-.012,.07,.22,.06,white,.01)); parts.append(box(0,.955,.13,.06,.12,.09,white,.01)); parts.append(box(0,.38,zt+.034,.05,.34,.02,dk,.005))
        piv=bpy.data.objects.new('piv',None);bpy.context.collection.objects.link(piv)
        for p in parts:p.parent=piv
        cam((0,0,20),(0,0,0),ortho=3.1)
        d=os.path.join(OUT,'knob'+style);os.makedirs(d,exist_ok=True)
        for i in range(N):
            piv.rotation_euler=(0,0,-math.radians(-135+270*i/(N-1)));shoot(s,f'knob{style}/{i:03d}.png',256,256,True)

def chicken(style,N):
    s=reset();studio(0,0,1);s.cycles.samples=max(24,SAMPLES//2)
    bpy.ops.mesh.primitive_plane_add(size=20);o=bpy.context.object;o.data.materials.append(mat('floor',(.2,.2,.2),0,.6));o.is_shadow_catcher=True
    body=mat('b',(.013,.013,.014) if style=='D' else (.62,.52,.36),0,.3,coat=.4);wh=mat('w',(.9,.88,.82),0,.4,emit=(1,.97,.9),es=.3)
    parts=[lathe([(0,.30),(.70,.30),(.80,.24),(.84,.0)],body)]
    out=[(0,1.12),(.10,.98),(.20,.55),(.27,.1),(.27,-.35),(.20,-.72),(0,-.80)];pts=out+[(-x,y) for x,y in out[1:-1]][::-1]
    n=len(pts);vs=[(x*1.12,y,.2) for x,y in pts]+[(x*.72,y*.95,.92) for x,y in pts];me=bpy.data.meshes.new('c')
    me.from_pydata(vs,[],[tuple(range(n))]+[tuple(range(2*n-1,n-1,-1))]+[(i,n+i,n+(i+1)%n,(i+1)%n) for i in range(n)]);me.update();me.validate()
    import bmesh;bm=bmesh.new();bm.from_mesh(me);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(me);bm.free()
    q=bpy.data.objects.new('c',me);bpy.context.collection.objects.link(q);add(q,body,.05,4);parts.append(q);parts.append(box(0,.62,.93,.055,.62,.02,wh,.005))
    piv=bpy.data.objects.new('piv',None);bpy.context.collection.objects.link(piv)
    for p in parts:p.parent=piv
    cam((0,0,20),(0,0,0),ortho=3.1);os.makedirs(os.path.join(OUT,'knob'+style),exist_ok=True)
    for i in range(N):piv.rotation_euler=(0,0,-math.radians(-135+270*i/(N-1)));shoot(s,f'knob{style}/{i:03d}.png',256,256,True)

def buttons():
    cols=dict(off=None,amber=(1,.42,.05),green=(.12,1,.25),red=(1,.05,.03),blue=(.08,.45,1))
    for n,c in cols.items():
        s=reset();s.view_settings.view_transform='Standard';s.view_settings.look='None';studio(0,0,.8);bpy.ops.mesh.primitive_plane_add(size=20);o=bpy.context.object;o.data.materials.append(mat('f'));o.is_shadow_catcher=True
        box(0,0,.05,1.9,1.35,.12,mat('bz',(.02,.02,.022),.7,.3),.05)
        dn=-.10 if c else 0
        cap=mat('cap',(.10,.095,.09),0,.35,coat=.5) if not c else mat('cap',tuple(.25*k+.05 for k in c),0,.35,emit=c,es=.42,coat=.5)
        box(0,0,.24+dn,1.6,1.05,.36,cap,.09,5)
        if c:
            hot=mat('hot',c,0,.4,emit=tuple(min(1,.10+k*.92) for k in c),es=.95);box(0,0,.425+dn,1.0,.5,.02,hot,.01)
            l=bpy.data.lights.new('p','POINT');l.energy=9;l.color=c;l.shadow_soft_size=.4;q=bpy.data.objects.new('p',l);q.location=(0,0,1);bpy.context.collection.objects.link(q)
        cam((0,0,20),(0,0,0),ortho=2.8);shoot(s,f'btn_{n}.png',168,126,True)

def mics():
    for i in range(5):
        s=reset();world((.5,.6,.8),.14);blk=mat('blk',(.02,.02,.022),.5,.42,bump=((60,60,60),.15,.01));gr=mat('gr',(.05,.05,.055),.9,.3);sil=mat('sil',(.6,.6,.62),1,.28);mesh=mat('me',(.35,.35,.36),1,.35,bump=((85,85,85),.7,.03))
        o0=set(bpy.data.objects)
        if i==0:
            lathe([(0,0),(.21,0),(.235,-.03),(.235,-.10)],gr)
            for k in range(7):lathe([(.235,-.10-k*.075),(.20,-.125-k*.075),(.20,-.15-k*.075),(.235,-.175-k*.075)],gr)
            lathe([(.235,-.62),(.30,-.66),(.30,-.92),(.235,-1.0)],gr);tor(0,0,-.79,.30,.012,sil);lathe([(.235,-1.0),(.225,-1.4),(.19,-3.6),(.0,-3.6)],blk)
        elif i==1:
            box(0,0,-.55,.62,.46,1.1,mesh,.14,6);box(0,0,-1.75,.60,.44,1.35,blk,.12,6);tor(0,0,-1.12,.30,.02,sil);lathe([(.17,-2.4),(.14,-2.7),(.14,-3.4),(0,-3.4)],sil)
        elif i==3:
            box(0,0,-.42,.50,.40,.84,mesh,.13,6);box(0,0,-.86,.54,.44,.10,gr,.03);box(0,0,-1.75,.46,.38,1.7,blk,.12,6);lathe([(.17,-2.55),(.15,-3.4),(0,-3.4)],gr)
        elif i==4:
            lathe([(0,0),(.20,0),(.225,-.03),(.225,-.12)],gr);lathe([(.225,-.12),(.20,-.15),(.20,-.34),(.225,-.37),(.23,-.42),(.23,-2.3),(.20,-2.36),(.18,-2.4)],sil);lathe([(.17,-2.4),(.15,-3.5),(0,-3.5)],blk)
        else:
            sph(0,0,-.42,.42,mesh,(1,.8,1.05));lathe([(.40,-.55),(.42,-.6),(.42,-.68),(.38,-.72)],sil);lathe([(.38,-.72),(.40,-.9),(.38,-2.1),(.22,-2.6),(0,-2.6)],sil);lathe([(.20,-2.6),(.18,-3.4),(0,-3.4)],blk)
        piv=bpy.data.objects.new('p',None);bpy.context.collection.objects.link(piv)
        for o in set(bpy.data.objects)-o0-{piv}:o.parent=piv
        # nose at the cone, body coming toward the viewer and down-right
        d=Vector((.42,-.95,.80)).normalized();piv.rotation_mode='QUATERNION';piv.rotation_quaternion=(-d).to_track_quat('Z','Y');piv.scale=(1.15,)*3
        area((-4,5,5),(0,-1,0),2.5,330,(1,.9,.76));area((5,2,3),(0,-1,0),1.5,190,(.62,.78,1));area((-3,-4,2),(0,-1,0),1,60)
        # camera frame: nose sits at (96,72) of a 384x384 sprite
        c=cam((.62,-.92,12),(.62,-.92,0),lens=126);s.cycles.samples=40;shoot(s,f'mic{i}.png',384,384,True)
if __name__=='__main__': globals()[what]()
