"""Large product shots.  python scenes.py amp|cab|board|pedal|rack <inkdir> <outdir> <samples> [index]"""
import sys
from render import *
import numpy as np
W,H=L['W'],L['H'];X=lambda x:(x-W/2)*S;Yy=lambda y:(H/2-y)*S;INKD=INK
FONTS=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../Fonts/')
def shiftcam(rect,raise_=1.6,dist=30,px=2):
    x,y,w,h=rect;cx,cy=X(x+w/2),Yy(y+h/2);vw=w*S;d=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',d);bpy.context.collection.objects.link(o)
    o.location=(cx,cy+raise_,dist);d.sensor_fit='HORIZONTAL';d.sensor_width=36;d.lens=36*dist/vw;d.shift_y=-raise_/vw;d.clip_end=200;bpy.context.scene.camera=o # plane z=0 maps 1:1 to the canvas
    return int(w*px),int(h*px)
def inked(m,name,emit=0):
    n=m.node_tree.nodes;l=m.node_tree.links;b=n['Principled BSDF'];i=n.new('ShaderNodeTexImage');i.image=bpy.data.images.load(f'{INKD}/ink_{name}.png');i.extension='CLIP'
    g=n.new('ShaderNodeNewGeometry');mp=n.new('ShaderNodeMapping');mp.inputs['Location'].default_value=(.5,.5,0);mp.inputs['Scale'].default_value=(1/(W*S),1/(H*S),1);l.new(g.outputs['Position'],mp.inputs[0]);l.new(mp.outputs[0],i.inputs[0])
    src=b.inputs['Base Color'];mx=n.new('ShaderNodeMix');mx.data_type='RGBA';l.new(i.outputs['Alpha'],mx.inputs[0])
    if src.is_linked:l.new(src.links[0].from_socket,mx.inputs[6])
    else:mx.inputs[6].default_value=src.default_value
    l.new(i.outputs['Color'],mx.inputs[7]);l.new(mx.outputs[2],src)
    for sock,v1 in(('Metallic',0),('Roughness',.5)):
        k=n.new('ShaderNodeMix');k.inputs[2].default_value=b.inputs[sock].default_value;k.inputs[3].default_value=v1;l.new(i.outputs['Alpha'],k.inputs[0]);l.new(k.outputs[0],b.inputs[sock])
    return m
def tile(kind,ca,cb,n=64):
    y,x=np.mgrid[0:n,0:n]/n;ca,cb=np.array(ca),np.array(cb)
    if kind=='basket': # over-under weave
        c=((x*4).astype(int)+(y*4).astype(int))%2;h=np.where(c,abs(np.sin(x*4*np.pi)),abs(np.sin(y*4*np.pi)));t=c
    elif kind=='diamond':
        u=(x+y)*2%1;v=(x-y)*2%1;h=.5+.25*np.sin(x*32*np.pi)*np.sin(y*32*np.pi);t=((abs(u-.5)>.40)|(abs(v-.5)>.40)).astype(float);h=h+t*.3
    elif kind=='mesh':
        h=1-np.exp(-(((x*4%1-.5)**2+((y*4+(x*4).astype(int)*.5)%1-.5)**2)/.05)**2);t=h
    elif kind=='wicker':
        c=((x*2).astype(int)+(y*4).astype(int))%2;h=np.where(c,abs(np.sin(y*4*np.pi)),abs(np.sin(x*8*np.pi))*.8);t=h
    else: # diamond plate
        h=np.zeros((n,n))
        for ox,oy,s in((.25,.25,1),(.75,.75,1),(.25,.75,-1),(.75,.25,-1)):
            dx=(x-ox+.5)%1-.5;dy=(y-oy+.5)%1-.5;a=(dx+s*dy)*.7071;b=(dx-s*dy)*.7071;h=np.maximum(h,np.clip(1-(a/.20)**2-(b/.055)**2,0,1)**.5)
        t=h
    col=ca+(cb-ca)*t[...,None];return col,h
def cloth(name,kind,ca,cb,scale,strength=.6,metal=0,rough=.7,n=64):
    col,h=tile(kind,ca,cb,n);m=mat(name,(1,1,1),metal,rough);N=m.node_tree.nodes;l=m.node_tree.links;b=N['Principled BSDF']
    tc=N.new('ShaderNodeNewGeometry');mp=N.new('ShaderNodeMapping');mp.inputs['Scale'].default_value=(scale,)*3;l.new(tc.outputs['Position'],mp.inputs[0])
    def im(nm,a,cs):
        g=bpy.data.images.new(name+nm,n,n,float_buffer=True);g.colorspace_settings.name=cs;px=np.ones((n,n,4),np.float32);px[...,:3]=a;g.pixels.foreach_set(px.ravel());t=N.new('ShaderNodeTexImage');t.image=g;l.new(mp.outputs[0],t.inputs[0]);return t
    l.new(im('c',col,'Linear Rec.709').outputs[0],b.inputs['Base Color']);bp=N.new('ShaderNodeBump');bp.inputs['Strength'].default_value=strength;bp.inputs['Distance'].default_value=.04;l.new(im('h',h[...,None],'Non-Color').outputs[0],bp.inputs['Height']);l.new(bp.outputs[0],b.inputs['Normal']);return m
def wood(name,a,b_):
    m=mat(name,a,0,.28,coat=.6);N=m.node_tree.nodes;l=m.node_tree.links;t=noise(m,N['Principled BSDF'],(.55,7,7),.05,.01);t.inputs['Detail'].default_value=9;t.inputs['Distortion'].default_value=1.4
    r=N.new('ShaderNodeValToRGB');r.color_ramp.elements[0].position=.36;r.color_ramp.elements[0].color=(*b_,1);r.color_ramp.elements[1].position=.64;r.color_ramp.elements[1].color=(*a,1);l.new(t.outputs['Fac'],r.inputs[0]);l.new(r.outputs[0],N['Principled BSDF'].inputs['Base Color']);return m
def tolex(name,c,strength=.8):return mat(name,c,0,.5,bump=((30,30,30),strength,.02))
def text(t,font,size,x,y,z,m,ext=.02,align='CENTER',shear=0):
    c=bpy.data.curves.new('t','FONT');c.body=t;c.font=bpy.data.fonts.load(FONTS+font);c.size=size;c.extrude=ext;c.bevel_depth=.006;c.bevel_resolution=2;c.align_x=align;c.align_y='CENTER';c.shear=shear
    o=bpy.data.objects.new('t',c);o.location=(x,y,z);bpy.context.collection.objects.link(o);c.materials.append(m);return o
def cutwin(x,y,w,h,zc,*objs):
    c=box(x,y,zc,w,h,3,mat('q'));c.hide_render=True
    for o in objs:
        m=o.modifiers.new('c','BOOLEAN');m.object=c;m.solver='EXACT'
        while o.modifiers[0]!=m:o.modifiers.move(o.modifiers.find(m.name),0)
def stage(floor,tint,key=1.):
    """dark studio: glossy floor, coloured halo behind the subject"""
    world((.35,.42,.55),.16);t=[int(tint[k:k+2],16)/255 for k in(0,2,4)];t=[v**2.2 for v in t]
    f=mat('floor',(.018,.019,.022),0,.22,bump=((1.5,1.5,1.5),.02,.02));box(0,floor-.05,0,80,.1,60,f)
    box(0,8,-14,90,50,.1,mat('wall',(.05,.053,.06),0,.9))
    area((0,1,-6),(0,2.2,-14),7,1500,tuple(.35+.65*v for v in t),4)
    area((0,9,6),(0,0,0),10,1150*key,(1,.96,.90),3);area((-9,3,8),(0,0,0),4,520*key,(1,.86,.70));area((9,2,7),(0,0,0),4,380*key,(.72,.84,1));area((0,-1,16),(0,0,0),9,230*key,(1,.98,.95),4)
def corner(x,y,z,m):
    o=box(x,y,z,.42,.42,.42,m,.13,5);return o
CH=lambda:mat('chrome',(.78,.78,.80),1,.16)
#          tolex               grille(kind,a,b,scale)                              panel(col,metal,rough)      logo text,font,size,colour  piping
AMP=[
 ((.010,.010,.011),('basket',(.10,.11,.12),(.42,.44,.46),2.6,.7),((.012,.012,.013),.2,.35),('Blackline','Yellowtail-Regular.ttf',.95,'chrome'),(.55,.56,.58)),
 ((.012,.011,.011),('diamond',(.055,.022,.012),(.40,.25,.12),1.5,.5),((.20,.035,.022),.7,.38),('CLASS A','BarlowCondensed-Bold.ttf',.85,'gold'),(.72,.55,.25)),
 ((.24,.008,.008),None,((.78,.56,.24),1,.30),('Brit','Yellowtail-Regular.ttf',1.35,'white'),(.75,.70,.58)),
 ((.010,.010,.011),('basket',(.012,.012,.013),(.07,.07,.075),2.6,.6),((.78,.58,.27),1,.32),('Brit 800','Yellowtail-Regular.ttf',1.15,'white'),(.65,.50,.22)),
 ((.42,.29,.17),('basket',(.20,.13,.07),(.45,.33,.20),2.4,.7),((.014,.013,.012),.3,.35),('Santa Cruz','Yellowtail-Regular.ttf',1.0,'gold'),None),
 ('wood',('wicker',(.16,.075,.028),(.52,.32,.15),2.2,.9),((.014,.014,.015),.4,.34),('MARK','BarlowCondensed-Bold.ttf',.85,'chrome'),None),
 ((.010,.010,.011),('plate',(.55,.56,.58),(.80,.81,.83),1.55,.9),((.013,.013,.014),.4,.34),('RECTIFY','BarlowCondensed-Bold.ttf',.62,'plaque'),None),
 ((.011,.011,.012),('mesh',(.002,.002,.002),(.055,.056,.06),2.6,.9),((.02,.02,.022),.8,.36),('BLOCK 51','BarlowCondensed-Bold.ttf',.95,'steel'),None),
]
def amp(i):
    s=reset();a=L['amps'][i];tol,gr,pan,logo,pipe=AMP[i];ky=a[4];top=ky<400
    x0,x1,y0,y1=228,1172,246,620;cx,cy=X(700),Yy((y0+y1)/2);w,h=(x1-x0)*S,(y1-y0)*S;floor=Yy(y1)-.22;stage(floor,a[5])
    T=wood('w',(.50,.25,.09),(.17,.065,.018)) if tol=='wood' else tolex('t',tol);ch=CH();gold=mat('gold',(.85,.62,.28),1,.24);dk=mat('dk',(.01,.01,.011),0,.5);rub=mat('rub',(.012,.012,.012),0,.7)
    body=box(cx,cy,-1.35,w,h,3.2,T,.10,5)
    pH=1.26;py=Yy(ky+16) # panel strip
    iw=w-.52
    gy0,gy1=(cy-h/2+.26,py-pH/2-.07) if top else (py+pH/2+.07,cy+h/2-.26)
    # recesses
    cutwin(cx,py,iw,pH,1,body);cutwin(cx,(gy0+gy1)/2,iw,gy1-gy0,1,body) if gr else None
    P=mat('panel',*pan);noise(P,P.node_tree.nodes['Principled BSDF'],(.6,120,1) if pan[1]>.6 else (60,60,60),.06,.01);inked(P,f'amp{i}')
    box(cx,py,-.06,iw-.02,pH-.02,.12,P,.008);
    if gr:
        kind,ca,cb,sc,st=gr;met=kind in('plate','mesh');G=cloth('g',kind,ca,cb,sc,st,1 if met else 0,.25 if kind=='plate' else .45 if met else .8)
        box(cx,(gy0+gy1)/2,-.12,iw-.04,gy1-gy0-.04,.12,G,.02)
    if pipe:
        pm=mat('pipe',pipe,.3 if i in(0,1,3) else 0,.4)
        for (yy,hh) in(((gy0+gy1)/2,gy1-gy0),(py,pH)) if gr else ((py,pH),((gy0+gy1)/2-.02,gy1-gy0-.02)):
            for sg in(-1,1):
                box(cx,yy+sg*hh/2,.255,iw+.04,.045,.04,pm,.018);box(cx+sg*iw/2,yy,.255,.045,hh+.04,.04,pm,.018)
    # logo
    lm={'chrome':ch,'gold':gold,'white':mat('lw',(.88,.86,.80),0,.35),'steel':mat('st',(.52,.53,.56),1,.3),'plaque':mat('pl',(.02,.02,.022),.6,.3)}[logo[3]]
    gz=.10 if gr else .26;ly=(gy0+gy1)/2
    if logo[3]=='plaque':
        box(cx,ly,.02,3.5,.92,.10,lm,.04);text(logo[0],logo[1],logo[2],cx,ly,.08,ch,.015)
    elif i==0:text(logo[0],logo[1],logo[2],cx-iw/2+1.75,gy1-.62,gz,lm,.05)
    elif i in(5,):text(logo[0],logo[1],logo[2],cx,ly,gz,lm,.05);text('LEAD','BarlowCondensed-Bold.ttf',.34,cx,ly-.62,gz,lm,.03)
    else:text(logo[0],logo[1],logo[2],cx,ly,gz,lm,.05)
    if i==7:
        for sg in(-1,1):box(cx+sg*3.0,ly,.0,1.3,.10,.05,lm,.02);box(cx+sg*3.0,ly+.22,.0,1.3,.04,.05,lm,.015);box(cx+sg*3.0,ly-.22,.0,1.3,.04,.05,lm,.015)
    # hardware on the panel
    jx,jy=X(292),Yy(ky);cyl(jx,jy,.03,.17,.06,ch,.015,6);cyl(jx,jy,.07,.12,.08,ch,.02);cyl(jx,jy,.113,.065,.01,mat('h',(0,0,0),0,1))
    cyl(jx,jy,.20,.10,.35,ch,.02);cyl(jx,jy,.55,.13,.55,dk,.05) # plug
    cb=bpy.data.curves.new('c','CURVE');cb.dimensions='3D';cb.bevel_depth=.075;cb.bevel_resolution=6;sp=cb.splines.new('BEZIER');sp.bezier_points.add(2);fl=floor+.08
    for bp,(co,hl,hr) in zip(sp.bezier_points,(((jx,jy,.8),(jx,jy,.5),(jx,jy,1.5)),((jx-.55,fl+.55,1.9),(jx-.35,fl+1.3,1.9),(jx-.8,fl-.05,1.9)),((jx-4.4,fl,2.4),(jx-2.2,fl,2.0),(jx-6,fl,2.7)))):bp.co=co;bp.handle_left=hl;bp.handle_right=hr
    o=bpy.data.objects.new('c',cb);bpy.context.collection.objects.link(o);cb.materials.append(rub)
    for tx in(1046,1106):
        q=X(tx);cyl(q,jy,.03,.13,.06,ch,.012,6);cyl(q,jy,.07,.085,.06,ch,.02);t=cyl(q,jy+.07,.21,.035,.30,ch,.01,24,rot=(-.55,0,0),r2=.055)
    jc=[(1,.12,.05),(1,.25,.05),(1,.06,.03),(1,.06,.03),(1,.45,.08),(.12,.4,1),(1,.05,.03),(1,.05,.03)][i]
    lx=X(1076);cyl(lx,jy+.32,.03,.075,.05,ch,.012);sph(lx,jy+.32,.05,.055,mat('jw',jc,0,.2,emit=jc,es=9),(1,1,.7))
    # corners, handle, feet
    if tol!='wood' and i!=4:
        cm=mat('cor',(.03,.03,.032),.6,.4) if i in(6,7,2,3) else ch
        for sx in(-1,1):
            for sy in(-1,1):corner(cx+sx*(w/2-.17),cy+sy*(h/2-.17),.07,cm)
    ty=cy+h/2;hm=mat('hd',(.35,.20,.09) if i in(4,5) else (.018,.018,.019),0,.5,bump=((25,25,25),.4,.02))
    hc=bpy.data.curves.new('h','CURVE');hc.dimensions='3D';hc.bevel_depth=.15;hc.bevel_resolution=8;sp=hc.splines.new('BEZIER');sp.bezier_points.add(2)
    for bp,(co,d) in zip(sp.bezier_points,(((-1.35,ty+.06,-1.3),.35),((0,ty+.42,-1.3),.8),((1.35,ty+.06,-1.3),.35))):bp.co=co;bp.handle_left=(co[0]-d,co[1]-(.12 if co[0]<0 else -.12 if co[0]>0 else 0),co[2]);bp.handle_right=(co[0]+d,co[1]+(.12 if co[0]<0 else -.12 if co[0]>0 else 0),co[2])
    o=bpy.data.objects.new('h',hc);o.scale=(1,1,1);bpy.context.collection.objects.link(o);hc.materials.append(hm)
    for sx in(-1,1):box(sx*1.42,ty+.07,-1.3,.46,.13,.5,gold if i in(1,2,3,5) else ch,.05)
    for sx in(-1,1):
        for zz in(-.2,-2.5):cyl(cx+sx*(w/2-.8),floor+.11,zz,.22,.22,rub,.04,rot=(math.pi/2,0,0))
    r=shiftcam(L['scenes']['amp'],1.7,30,1.8);shoot(s,f'amp{i}.png',*r)
#  cone, dust, frame, baffle, tolex, piping
CAB=[((.20,.17,.13),(.13,.10,.075),(.62,.62,.64),(.02,.02,.021),(.010,.010,.011),(.55,.56,.58)),((.20,.18,.15),(.24,.20,.16),(.05,.20,.42),(.03,.022,.016),(.012,.011,.011),(.72,.55,.25)),((.15,.135,.12),(.07,.06,.055),(.10,.22,.13),(.018,.018,.018),(.010,.010,.011),(.75,.70,.58)),
 ((.065,.062,.06),(.025,.025,.026),(.07,.07,.073),(.012,.012,.013),(.010,.010,.011),None),((.10,.095,.09),(.55,.55,.57),(.42,.43,.45),(.06,.04,.025),(.42,.29,.17),None),((.19,.17,.14),(.12,.10,.08),(.60,.60,.62),(.02,.02,.021),(.010,.010,.011),(.55,.56,.58)),
 ((.10,.095,.09),(.16,.15,.14),(.09,.09,.095),(.015,.015,.016),(.24,.008,.008),(.75,.70,.58)),((.25,.20,.14),(.17,.13,.085),(.60,.50,.32),(.10,.06,.03),'tweed',None)]
def cab(i):
    s=reset();n,_,spk,r,(bw,bh)=L['cabs'][i];cone,dust,frame,baf,tol,pipe=CAB[i];cx,cy=X(700),Yy(432);w,h=bw*S,bh*S;stage(cy-h/2-.12,'9fb0c8',1.0)
    T=cloth('tw','wicker',(.36,.22,.08),(.66,.47,.22),4.5,.5) if tol=='tweed' else tolex('t',tol);ch=CH();body=box(cx,cy,-1.4,w,h,3.4,T,.11,5);iw,ih=w-.42,h-.42
    cutwin(cx,cy,iw,ih,-.9,body) # hollow box, baffle sits inside
    baffle=box(cx,cy,-.18,iw,ih,.16,mat('baf',baf,0,.7,bump=((30,30,30),.6,.02)));box(cx,cy,-2.3,iw,ih,.05,mat('bb',(.004,)*3))
    cm=mat('cone',cone,0,.85,bump=((14,14,14),.3,.02));fm=mat('fr',frame,.7,.35);sm=mat('sur',tuple(k*.45 for k in cone),0,.6);dm=mat('dust',dust,.9 if i==4 else 0,.3 if i==4 else .6);sc=mat('scr',(.5,.5,.52),1,.3)
    for px,py in spk:
        x,y=X(px),Yy(py);R=r*S/1.10;hl=cyl(x,y,-.18,R*1.02,1,baffle.data.materials[0]);hl.hide_render=True;q=baffle.modifiers.new('h','BOOLEAN');q.object=hl
        lathe([(R*1.10,-.12),(R*1.10,-.03),(R*1.06,.0),(R*.985,.0),(R*.97,-.06)],fm,(x,y,0));lathe([(R*(.985-.145*k/24),-.05+.03*abs(math.sin(k/24*math.pi*3))) for k in range(25)],sm,(x,y,0))
        pr=[(R*(.84-.60*k/59),-.05-.42*R*(k/59)**1.15+(.010*math.sin(k/59*math.pi*10) if 6<k<45 else 0)) for k in range(60)];lathe(pr,cm,(x,y,0));zc=pr[-1][1];dr=.262
        lathe([(R*dr*math.cos(a*math.pi/32),zc+R*.13*math.sin(a*math.pi/32)) for a in range(17)],dm,(x,y,0));tor(x,y,zc+.005,R*dr,.014,sm)
        for k in range(8):a=k*math.pi/4+.39;cyl(x+R*1.045*math.cos(a),y+R*1.045*math.sin(a),.01,.036,.035,sc,.008,20)
    if pipe:
        pm=mat('pipe',pipe,.3,.4)
        for sg in(-1,1):box(cx,cy+sg*ih/2,.28,iw+.03,.045,.04,pm,.018);box(cx+sg*iw/2,cy,.28,.045,ih+.03,.04,pm,.018)
    if i not in(4,7):
        co=ch if i in(0,1,5) else mat('cor',(.03,.03,.032),.6,.4)
        for sx in(-1,1):
            for sy in(-1,1):corner(cx+sx*(w/2-.15),cy+sy*(h/2-.15),.09,co)
    area((cx,cy+1.5,9),(cx,cy,-1),4,170,(1,.95,.88));shoot(s,f'cab{i}.png',*shiftcam(L['scenes']['cab'],1.4,30,2))
DEV=lambda r:[d for d in L['devices'] if d['rack']==r]
def boardlight():
    world((.4,.45,.55),.2);area((0,7,8),(0,.3,0),10,1250,(1,.96,.9),3);area((-9,2,7),(0,0,0),4,460,(1,.86,.7));area((9,0,7),(0,0,0),4,340,(.72,.84,1))
def board(_=0):
    s=reset();boardlight();box(0,Yy(515),-1.2,15,9,.1,mat('bd',(.02,.021,.023),0,.6,bump=((50,50,50),.6,.02)))
    for k in range(5):box(0,Yy(250+k*135),-1.02,15,.95,.24,mat(f'rl{k}',(.045,.047,.05),.85,.38,bump=((.5,90,1),.06,.01)),.03)
    shoot(s,'board.png',*shiftcam(L['scenes']['board'],0,30,1.5))
def pedal(i):
    d=DEV(0)[i];s=reset();boardlight();ch=CH();c=d['style'][0];metal=c.endswith('m');rgb=tuple((int(c[k:k+2],16)/255)**2.2 for k in(0,2,4));x,y=0,Yy(512)
    m=mat('p',rgb,1 if metal else .25,.30 if metal else .32,coat=.7,bump=((.7,120,1),.08,.01) if metal else ((90,90,90),.05,.01));inked(m,'pedal_'+d['key']);box(x,y,-.55,2.86,4.7,1.1,m,.12,6)
    for sx in(-1,1):
        for sy in(-1,1):cyl(x+sx*1.24,y+sy*2.16,0,.075,.03,ch,.01,24)
    fy=Yy(654);cyl(x,fy,.02,.42,.05,ch,.015,64);cyl(x,fy,.09,.30,.12,ch,.02,6);cyl(x,fy,.22,.215,.22,ch,.05);cyl(x,Yy(604),.02,.10,.05,ch,.015);cyl(x,Yy(604),.05,.07,.03,mat('l0',(.10,.01,.01),0,.2),.02)
    shoot(s,f"pedal_{d['key']}.png",*shiftcam(L['scenes']['pedal'],0,30,2))
def rack(i):
    devs=DEV(1);d=devs[i] if i<len(devs) else None;s=reset();world((.55,.56,.6),.30);cyy=Yy(515)
    area((-1.5,cyy+8,6),(0,cyy+.5,0),12,1150,(1,.95,.88),2.5);area((-10,cyy+2,5),(-1,cyy,0),5,480,(1,.84,.66));area((10,cyy-2,5),(1,cyy,0),5,330,(.74,.84,1));area((0,cyy-8,5),(0,cyy-2,0),10,330,(1,.95,.9),2)
    base=dict(black=((.012,.012,.013),.3,.45),silver=((.62,.63,.65),1,.36),black2=((.016,.017,.020),.55,.38),blue=((.022,.045,.095),.55,.38),grey=((.10,.11,.125),.7,.4),green=((.018,.075,.055),.5,.4),cream=((.62,.54,.40),.1,.45),brown=((.10,.045,.022),.4,.4),olive=((.085,.095,.055),.4,.45),violet=((.065,.035,.12),.55,.38),blank=((.022,.022,.024),.4,.5))
    chrome=mat('chrome',(.75,.75,.77),1,.22);hole=mat('hole',(.001,)*3,0,1);glass=mat('glass',(.006,.007,.008),0,.06,coat=1);bez=mat('bez',(.012,.012,.013),.6,.35);wd=wood('w',(.20,.095,.04),(.06,.024,.009))
    box(0,cyy,-1.6,14.4,8,.2,mat('dark',(.004,)*3,0,.8))
    for sx in(-1,1):box(sx*6.86,cyy,-.1,.42,9,1.1,wd,.08)
    random.seed(4+i);st=d['style'][0] if d else 'blank';y=395;h=240;m=mat(st,*base[st]);noise(m,m.node_tree.nodes['Principled BSDF'],(.6,140,1),.10,.01)
    if d:inked(m,'rack_'+d['key'])
    p=box(0,Yy(y+h/2),-.08,13.2,h*S-.04,.16,m,.022)
    if d:
        wx,wy,ww,wh=L['window'];cx,cy=X(wx+ww/2),Yy(y+wy+wh/2);a,b=ww*S,wh*S;cutwin(cx,cy,a,b,0,p);fr=box(cx,cy,.005,a+.16,b+.16,.07,bez,.025);cutwin(cx,cy,a-.02,b-.02,0,fr);box(cx,cy,-.14,a+.1,b+.1,.04,glass)
    for sx in(-1,1):
        for yy in(y+30,y+h-30):
            px,py=sx*6.38,Yy(yy);cyl(px,py,.01,.135,.03,chrome,.008);cyl(px,py,.055,.098,.09,chrome,.03);r=random.random()*3
            for k in range(2):o=box(px,py,.101,.115,.02,.02,hole);o.rotation_euler=(0,0,r+k*math.pi/2)
    shoot(s,f"rack_{d['key'] if d else 'blank'}.png",*shiftcam(L['scenes']['rack'],0,30,2))
if __name__=='__main__':globals()[what](int(sys.argv[5]) if len(sys.argv)>5 else 0)
