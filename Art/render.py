"""Renders every bitmap in the UI with Blender Cycles.  python render.py <what> <ink.png> <outdir> [samples]
   what: rack | knobs | buttons | tubes | cabs | mics"""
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

def rack():
    s=reset();W,H=L['W'],L['H'];X=lambda x:(x-W/2)*S;Yy=lambda y:(H/2-y)*S
    world((.55,.56,.6),.28)
    area((-1.5,8.5,6),(0,.8,0),12,1250,(1,.95,.88),2.5)
    area((-10,2,5),(-1,0,0),5,560,(1,.84,.66));area((10,-2,5),(1,-1,0),5,360,(.74,.84,1));area((0,-9,5),(0,-3,0),10,380,(1,.95,.9),2)
    img=bpy.data.images.load(INK)
    base=dict(graphite=((.035,.037,.042),.55,.42),gold=((.78,.60,.34),1,.36),black=((.012,.012,.013),.3,.45),silver=((.62,.63,.65),1,.36),black2=((.016,.017,.020),.55,.38),blue=((.022,.045,.095),.55,.38))
    def panel(st):
        c,me,ro=base[st];m=mat(st,c,me,ro);n=m.node_tree.nodes;l=m.node_tree.links;b=n['Principled BSDF']
        brushed=st in('gold','silver','black2','blue')
        t=noise(m,b,(.6,140,1) if brushed else (70,70,70),.10 if brushed else .16,.01)
        g=n.new('ShaderNodeNewGeometry');mp=n.new('ShaderNodeMapping');mp.inputs['Location'].default_value=(.5,.5,0);mp.inputs['Scale'].default_value=(1/(W*S),1/(H*S),1)
        i=n.new('ShaderNodeTexImage');i.image=img;l.new(g.outputs['Position'],mp.inputs[0]);l.new(mp.outputs[0],i.inputs[0])
        mx=n.new('ShaderNodeMix');mx.data_type='RGBA'
        br=n.new('ShaderNodeMix');br.data_type='RGBA';br.inputs[6].default_value=(*[k*.72 for k in c],1);br.inputs[7].default_value=(*[min(1,k*1.25) for k in c],1);l.new(t.outputs['Fac'],br.inputs[0])
        l.new(i.outputs['Alpha'],mx.inputs[0]);l.new(br.outputs[2],mx.inputs[6]);l.new(i.outputs['Color'],mx.inputs[7]);l.new(mx.outputs[2],b.inputs['Base Color'])
        for sock,v0,v1 in(('Metallic',me,0),('Roughness',ro,.5)):
            k=n.new('ShaderNodeMix');k.inputs[2].default_value=v0;k.inputs[3].default_value=v1;l.new(i.outputs['Alpha'],k.inputs[0]);l.new(k.outputs[0],b.inputs[sock])
        return m
    dark=mat('dark',(.004,.004,.005),0,.8);rail=mat('rail',(.03,.03,.032),.8,.45,bump=((60,60,60),.1,.01));chrome=mat('chrome',(.75,.75,.77),1,.22);hole=mat('hole',(.001,.001,.001),0,1)
    wood=mat('tolex',(.009,.009,.010),0,.55,bump=((38,38,38),.9,.03))
    box(0,0,-1.6,W*S,H*S,.2,dark)
    for sx in(-1,1):
        box(sx*(W/2-15)*S,0,-.1,.42,H*S+1,1.1,wood,.08); box(sx*(W/2-43)*S,0,-.5,.34,H*S,.5,rail)
    box(0,(H/2-26)*S,-.2,W*S,.68,.5,wood)
    glass=mat('glass',(.006,.007,.008),0,.06,coat=1);bez=mat('bez',(.012,.012,.013),.6,.35)
    random.seed(4)
    for id,y,h,t,sub,st in L['units']:
        p=box(0,Yy(y+h/2),0,13.2,h*S-.035,.16,panel(st),.022)
        for w in[w for w in L['windows'] if w['unit']==id]:
            cx,cy=X(w['x']+w['w']/2),Yy(w['y']+w['h']/2);a,b=w['w']*S,w['h']*S
            c=box(cx,cy,0,a,b,1,hole);c.hide_render=True;m=p.modifiers.new('c','BOOLEAN');m.object=c;m.solver='EXACT'
            fr=box(cx,cy,.085,a+.14,b+.14,.07,bez,.025);c2=box(cx,cy,0,a-.02,b-.02,1,hole,.0);c2.hide_render=True;m=fr.modifiers.new('c','BOOLEAN');m.object=c2;m.solver='EXACT'
            fr.modifiers.move(len(fr.modifiers)-1,0)
            box(cx,cy,-.06,a+.1,b+.1,.04,glass)
        p.modifiers.move(0,len(p.modifiers)-1) if False else None
        for sx in(-1,1):
            for yy in([y+26,y+h-26]):
                px,py=sx*6.38,Yy(yy);cyl(px,py,.09,.135,.03,chrome,.008);cyl(px,py,.135,.098,.09,chrome,.03)
                r=random.random()*3
                for k in range(2):
                    o=box(px,py,.181,.115,.02,.02,hole);o.rotation_euler=(0,0,r+k*math.pi/2)
    cam((0,0,20),(0,0,0),ortho=W*S);shoot(s,'rack.png',W*2,H*2)

def knobs():
    N=72
    for style in 'AB':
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

def tubes():
    for on in(0,1):
        s=reset();world((.4,.5,.7),.05 if on else .10)
        back=mat('bk',(.03,.028,.027),.8,.5,bump=((40,40,40),.2,.02));box(0,.9,0,9,.1,5,back);box(0,-.2,-1.35,9,3,.1,mat('ch',(.45,.45,.47),1,.3,bump=((3,60,3),.05,.01)))
        gl=mat('gl',(1,1,1),0,0,trans=1);pl=mat('pl',(.10,.10,.11),.8,.42);mica=mat('mica',(.7,.65,.55),0,.4);get=mat('get',(.6,.6,.62),1,.12);sock=mat('sock',(.02,.02,.02),0,.4);wire=mat('wr',(.7,.68,.6),1,.25)
        heat=mat('heat',(1,.3,.05),0,.5,emit=(1,.26,.035),es=26 if on else 0)
        for x,big in[(-2.05,0),(-1.1,0),(-.15,0),(1.05,1),(2.28,1)]:
            r=.52 if big else .33;h=2.35 if big else 1.75;z0=-1.3
            lathe([(r*1.25,z0),(r*1.25,z0+.2),(r*1.05,z0+.24),(0,z0+.24)],sock,(x,0,0))
            b=z0+.2;t=b+h
            prof=[(r*.9,b),(r,b+.12),(r,t-r*.75)]+[(r*math.cos(a*math.pi/16),t-r*.75+r*.75*math.sin(a*math.pi/16)) for a in range(1,9)]
            g=lathe(prof,gl,(x,0,0));m=g.modifiers.new('s','SOLIDIFY');m.thickness=.025
            pw=.30 if big else .13;ph=h*.42;zc=b+h*.46
            for dx in((0,) if big else(-.13,.13)):
                p=box(x+dx,0,zc,pw*(2 if big else 1.5),.3 if big else .2,ph,pl,.03)
                for q in(-1,1):box(x+dx+q*pw*(1.03 if big else .8),0,zc,.03,.12,ph*.95,pl,.01)
                for zz in(-1,1):cyl(x+dx,-.02,zc+zz*(ph/2+.09),.034 if big else .024,.2,heat,0,16)
                box(x+dx,-.16 if big else -.105,zc,.035 if big else .025,.02,ph*.72,heat)
            for zz in(-1,1):cyl(x,0,zc+zz*(ph/2+.05),r*.86,.02,mica,0,48)
            for k in range(4):cyl(x+(k-1.5)*r*.4,0,b+.16,.012,.36,wire,0,8)
            lathe([(0,t-.03),(r*.5,t-.07),(r*.80,t-r*.34),(r*.93,t-r*.62)],get,(x,0,0))
            if on:
                l=bpy.data.lights.new('p','POINT');l.energy=9 if big else 5;l.color=(1,.33,.07);l.shadow_soft_size=.2;q=bpy.data.objects.new('p',l);q.location=(x,-.55,b+.35);bpy.context.collection.objects.link(q)
        area((-3,-5,4),(0,0,0),1.2,130,(.85,.92,1),4);area((4,-4,2),(0,0,0),.6,40,(1,.9,.8),3)
        cam((.12,-9,.35),(.12,0,-.10),lens=53);shoot(s,f'tubes_{"on" if on else "off"}.png',600,344)

def cabs():
    spec=[((.16,.13,.10),(.10,.08,.06),(.62,.62,.64),(.045,.035,.026)),((.17,.15,.13),(.20,.17,.14),(.06,.22,.42),(.035,.03,.04)),((.11,.10,.09),(.045,.04,.04),(.10,.20,.12),(.02,.025,.02)),((.055,.052,.05),(.02,.02,.02),(.05,.05,.052),(.018,.018,.02))]
    for i,(cone,dust,frame,baf) in enumerate(spec):
        s=reset();world((.5,.6,.8),.06)
        B=box(0,0,-.10,14,8,.1,mat('baf',baf,0,.7,bump=((30,30,30),.8,.03)));box(0,0,-3,14,8,.1,mat('bb',(.005,)*3))
        cm=mat('cone',cone,0,.85,bump=((14,14,14),.35,.03));fm=mat('fr',frame,.7,.35);sm=mat('sur',tuple(k*.5 for k in cone),0,.6);dm=mat('dust',dust,0,.6 if i!=2 else .3,bump=((30,30,30),.2,.02))
        for x in(-4.35,0,4.35) if i!=0 else(-3.9,0,3.9):
            R=2.0 if i else 1.78
            h=cyl(x,0,-.1,R*1.02,1,B.data.materials[0]);h.hide_render=True;q=B.modifiers.new('h','BOOLEAN');q.object=h
            lathe([(R*1.10,-.2),(R*1.10,.05),(R*1.06,.09),(R*.985,.09),(R*.97,0)],fm,(x,0,0))
            sur=[]
            for k in range(25):sur.append((R*(.985-.145*k/24),.02+.045*abs(math.sin(k/24*math.pi*3))))
            lathe(sur,sm,(x,0,0))
            pr=[]
            for k in range(60):
                u=k/59;r=R*(.84-.60*u);pr.append((r,.02-1.0*u**1.15*R*.42+(.016*math.sin(u*math.pi*10) if .1<u<.75 else 0)))
            lathe(pr,cm,(x,0,0));zc=pr[-1][1]
            lathe([(R*.262*math.cos(a*math.pi/32),zc+.0+R*.13*math.sin(a*math.pi/32)) for a in range(17)],dm,(x,0,0))
            tor(x,0,zc+.01,R*.262,.022,sm)
            sc=mat('scr',(.5,.5,.52),1,.3)
            for k in range(8):
                a=k*math.pi/4+.39;cyl(x+R*1.045*math.cos(a),R*1.045*math.sin(a),.11,.05,.05,sc,.01,24)
        area((-4,5,4),(0,0,0),3,300,(1,.88,.72));area((5,2,3),(0,0,-.3),1.5,110,(.6,.76,1));area((0,-4,5),(0,0,0),3,40)
        cam((0,-.3,10),(0,0,0),lens=62);shoot(s,f'cab{i}.png',880,384)

def mics():
    for i in range(3):
        s=reset();world((.5,.6,.8),.14);blk=mat('blk',(.02,.02,.022),.5,.42,bump=((60,60,60),.15,.01));gr=mat('gr',(.05,.05,.055),.9,.3);sil=mat('sil',(.6,.6,.62),1,.28);mesh=mat('me',(.35,.35,.36),1,.35,bump=((85,85,85),.7,.03))
        o0=set(bpy.data.objects)
        if i==0:
            lathe([(0,0),(.21,0),(.235,-.03),(.235,-.10)],gr)
            for k in range(7):lathe([(.235,-.10-k*.075),(.20,-.125-k*.075),(.20,-.15-k*.075),(.235,-.175-k*.075)],gr)
            lathe([(.235,-.62),(.30,-.66),(.30,-.92),(.235,-1.0)],gr);tor(0,0,-.79,.30,.012,sil);lathe([(.235,-1.0),(.225,-1.4),(.19,-3.6),(.0,-3.6)],blk)
        elif i==1:
            box(0,0,-.55,.62,.46,1.1,mesh,.14,6);box(0,0,-1.75,.60,.44,1.35,blk,.12,6);tor(0,0,-1.12,.30,.02,sil);lathe([(.17,-2.4),(.14,-2.7),(.14,-3.4),(0,-3.4)],sil)
        else:
            sph(0,0,-.42,.42,mesh,(1,.8,1.05));lathe([(.40,-.55),(.42,-.6),(.42,-.68),(.38,-.72)],sil);lathe([(.38,-.72),(.40,-.9),(.38,-2.1),(.22,-2.6),(0,-2.6)],sil);lathe([(.20,-2.6),(.18,-3.4),(0,-3.4)],blk)
        piv=bpy.data.objects.new('p',None);bpy.context.collection.objects.link(piv)
        for o in set(bpy.data.objects)-o0-{piv}:o.parent=piv
        # nose at the cone, body coming toward the viewer and down-right
        d=Vector((.42,-.95,.80)).normalized();piv.rotation_mode='QUATERNION';piv.rotation_quaternion=(-d).to_track_quat('Z','Y');piv.scale=(1.15,)*3
        area((-4,5,5),(0,-1,0),2.5,330,(1,.9,.76));area((5,2,3),(0,-1,0),1.5,190,(.62,.78,1));area((-3,-4,2),(0,-1,0),1,60)
        # camera frame: nose sits at (96,72) of a 384x384 sprite
        c=cam((.62,-.92,12),(.62,-.92,0),lens=126);shoot(s,f'mic{i}.png',384,384,True)
globals()[what]()
