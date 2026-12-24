"""Single source of truth for every page. Emits layout.json (art) and ../Source/Layout.h (C++). Canvas 1400x880, 1px = .01 Blender units."""
import json, os
W,H=1400,880
KX=[392+i*116 for i in range(6)]
AK=[("gain","GAIN"),("bass","BASS"),("mid","MIDDLE"),("treble","TREBLE"),("presence","PRESENCE"),("master","MASTER")]
# name, reference, character, knob strip, knob row y, tint
amps=[
 ("Blackline 65","Fender Twin / Super Reverb style","Glassy, scooped clean","A",308,"9fc4e8"),
 ("Class A 30","Vox AC30 Top Boost style","Chiming edge of breakup","D",308,"e0a070"),
 ("Brit 59","Marshall Plexi Super Lead style","Open, dynamic crunch","B",514,"e08a7a"),
 ("Brit 800","Marshall JCM800 style","Barking mid-forward rock","B",514,"e2bd6a"),
 ("Santa Cruz OD","Dumble Overdrive Special style","Smooth, vocal overdrive","A",514,"d8b48a"),
 ("Mark Lead","Mesa/Boogie Mark IIC+ style","Tight, liquid lead","D",308,"dc9a58"),
 ("Rectify 100","Mesa/Boogie Dual Rectifier style","Huge, saturated high gain","D",514,"b4c0cc"),
 ("Block 51","Peavey 5150 style","Fast, aggressive high gain","A",514,"9aa4b4"),
]
# name, reference, speakers [(x,y)...] in canvas px, outer radius, box (w,h)
C=(700,432)
def grid(dx,dy):return[(C[0]-dx,C[1]-dy),(C[0]+dx,C[1]-dy),(C[0]-dx,C[1]+dy),(C[0]+dx,C[1]+dy)]
cabs=[
 ("US 4x10 Open","Fender Super Reverb style",grid(118,118),103,(530,510)),
 ("UK 2x12 Blue","Vox AC30 Alnico Blue style",[(548,432),(852,432)],136,(650,400)),
 ("UK 4x12 Green","Marshall 1960 Greenback style",grid(125,124),113,(556,520)),
 ("US 4x12 V30","Mesa Rectifier V30 style",grid(130,124),114,(600,520)),
 ("Boutique 1x12","Dumble / EVM12L style",[(700,432)],172,(500,440)),
 ("US 2x12 Twin","Fender Twin Reverb style",[(548,432),(852,432)],136,(650,400)),
 ("UK 4x12 T75","Marshall 1960A T-75 style",grid(125,124),113,(556,520)),
 ("Tweed 1x12","Fender Tweed Deluxe style",[(700,432)],172,(500,440)),
]
knobs=[]
for i,(id,l) in enumerate(AK):knobs.append(dict(page="amp",id=id,x=KX[i],y=514,label=l,d=62,strip="A"))
# Devices the player can put on the board or in the rack. The order is the value stored in the slot parameters: only ever append.
# key, name, subtitle, group, on/off parameter, [(param, label, default, unit)], [(param, [button labels])], style
# unit k = 0-10 knob, s = semitones; default None = parameter written by hand in Processor.cpp
P_=lambda *a:a
pedals=[
 P_("comp","Sustainer","COMPRESSOR","DYNAMICS","compOn",[("compSustain","SUSTAIN"),("compAttack","ATTACK"),("compLevel","LEVEL")],[],"0c4a78 eef3f8 Y"),
 P_("boost","Clean Boost","BOOSTER","DYNAMICS","boostOn",[("boostGain","GAIN")],[],"d4d5d8m 17181a Y"),
 P_("drive","Session Drive","OVERDRIVE","DRIVE","drvOn",[("drvDrive","DRIVE"),("drvTone","SPECTRUM"),("drvLevel","LEVEL")],[],"357053 f3efe0 Y"),
 P_("dist","Gravel","DISTORTION","DRIVE","dsOn",[("dsGain","DIST",5),("dsTone","FILTER",5.5),("dsLevel","LEVEL",5)],[],"d8691a 17110a BB"),
 P_("fuzz","Velvet","FUZZ","DRIVE","fzOn",[("fzGain","FUZZ",6),("fzTone","TONE",4.5),("fzLevel","LEVEL",5)],[],"6b2a7c f4e6c4 Y"),
 P_("metal","IRON CORE","HIGH GAIN","DRIVE","mtOn",[("mtGain","GAIN",5),("mtMid","MID",4.5),("mtHigh","HIGH",5),("mtLevel","LEVEL",5)],[],"202124 e8452e BB"),
 P_("wah","Touch Wah","ENVELOPE FILTER","FILTER","whOn",[("whPos","FREQ",3),("whSens","SENS",6),("whRes","PEAK",5)],[],"e0b62c 17110a Y"),
 P_("oct","Sub Octave","OCTAVER","FILTER","ocOn",[("ocSub","SUB",6),("ocUp","UP",0),("ocDry","DRY",8)],[],"7a4a2a f6e7c8 Y"),
 P_("phase","Swirl","PHASER","MODULATION","phOn",[("phRate","RATE",3.5),("phDepth","DEPTH",6),("phFb","REGEN",3)],[],"e8842a 1a0f06 Y"),
 P_("flange","Jet Stream","FLANGER","MODULATION","flOn",[("flRate","RATE",2.5),("flDepth","DEPTH",6),("flMan","MANUAL",4),("flFb","REGEN",5)],[],"b9bcc2m 14161c Y"),
 P_("vibe","Soul Vibe","ROTARY VIBE","MODULATION","viOn",[("viRate","SPEED",4.5),("viDepth","INTENSITY",6),("viMix","MIX",5)],[],"17181b e9d9a8 Y"),
 P_("trem","Pulse","TREMOLO","MODULATION","trOn",[("trRate","RATE",5),("trDepth","DEPTH",6),("trWave","WAVE",2)],[],"a9d3c0 14241d Y"),
 P_("chorus","Blue Tide","ANALOG CHORUS","MODULATION","pcOn",[("pcRate","RATE",3),("pcDepth","DEPTH",5),("pcMix","MIX",5)],[],"4aa3d0 0b1c28 Y"),
 P_("echo","Dusk","ANALOG DELAY","TIME","peOn",[("peTime","TIME",7),("peFb","REPEATS",4),("peMix","MIX",4)],[],"7c1f3a f6dfe2 Y"),
 P_("spring","Drip","SPRING REVERB","TIME","spOn",[("spDecay","DECAY",5),("spTone","TONE",5),("spMix","MIX",4)],[],"efe4cc 2a4a4a Y"),
 P_("shape","TONE SHAPER","3-BAND EQ","FILTER","sqOn",[("sqLow","LOW",5),("sqMid","MID",5),("sqHigh","HIGH",5),("sqLevel","LEVEL",5)],[],"f0f0ee 1d2f6b BB"),
]
racks=[
 P_("dim","SPACE CHORUS","STEREO DIMENSION PROCESSOR","MODULATION","choOn",[("choRate","RATE"),("choDepth","DEPTH"),("choMix","MIX")],[("choMode",["1","2","3","4"])],"silver amber"),
 P_("dly","DUAL DELAY 3000","STEREO DIGITAL DELAY","TIME","dlyOn",[("dlyTimeL","TIME L"),("dlyTimeR","TIME R"),("dlyFb","FEEDBACK"),("dlyMod","MOD"),("dlyTone","TONE"),("dlyMix","MIX")],[("dlySync",["SYNC"]),("dlyTap",["TAP"])],"black2 blue"),
 P_("rev","STUDIO VERB","PLATE  HALL  ROOM","TIME","revOn",[("revPre","PRE DLY"),("revDecay","DECAY"),("revLow","LOW CUT"),("revTone","TONE"),("revMix","MIX")],[("revType",["PLATE","HALL","ROOM"])],"blue blue"),
 P_("bus","BUS COMPRESSOR","STEREO LEVELLING","DYNAMICS","bcOn",[("bcThr","THRESHOLD",4),("bcRatio","RATIO",3),("bcAtk","ATTACK",5),("bcRel","RELEASE",4),("bcGain","MAKE UP",2),("bcMix","MIX",10)],[],"grey green"),
 P_("micro","MICRO PITCH","STEREO DETUNER","PITCH","mpOn",[("mpDet","DETUNE",4),("mpDly","DELAY",3),("mpMix","MIX",5)],[],"black2 red"),
 P_("harm","HARMONIZER H2","DUAL VOICE PITCH SHIFTER","PITCH","hmOn",[("hmA","VOICE A",-5,"s"),("hmB","VOICE B",7,"s"),("hmLvA","LEVEL A",6),("hmLvB","LEVEL B",6),("hmMix","MIX",4)],[],"silver red"),
 P_("sphase","PHASE SWEEP 8","EIGHT STAGE STEREO PHASER","MODULATION","xpOn",[("xpRate","RATE",2.5),("xpDepth","DEPTH",6),("xpFb","REGEN",3),("xpMix","MIX",7)],[],"green green"),
 P_("pan","AUTO PAN","STEREO TREMOLO","MODULATION","apOn",[("apRate","RATE",4),("apDepth","DEPTH",6),("apShape","SHAPE",2)],[("apMode",["PAN","TREM"])],"cream amber"),
 P_("rotary","ROTARY 122","ROTATING SPEAKER","MODULATION","roOn",[("roDrive","DRIVE",3),("roBal","HORN",5),("roMix","MIX",8)],[("roSpeed",["SLOW","FAST"])],"brown amber"),
 P_("tape","TAPE ECHO 201","MAGNETIC TAPE DELAY","TIME","teOn",[("teTime","TIME",6),("teFb","REPEATS",4),("teWow","WOW",3),("teTone","TONE",5),("teMix","MIX",4)],[("teHead",["1","2","ALL"])],"olive green"),
 P_("shimmer","SHIMMER VERB","OCTAVE REVERB","TIME","shOn",[("shDecay","DECAY",6),("shAmt","SHIMMER",5),("shTone","TONE",5),("shMix","MIX",4)],[],"violet blue"),
 P_("wide","STEREO ENHANCER","LOW  AIR  WIDTH","DYNAMICS","enOn",[("enLow","LOW",3),("enAir","AIR",4),("enWide","WIDTH",6)],[],"black amber"),
]
PW,PH,RH=286,470,240 # a pedal and a rack unit in canvas px; everything on them is relative to their top left corner
def pedalKnobs(n):return[(143,115,92,"B")]if n==1 else[(57+i*86,105,58,"A")for i in range(3)]if n==3 else[(86+i%2*114,68+i//2*96,54,"A")for i in range(4)]
def rackKnobs(n):x,st,d={3:(975,132,80),4:(870,123,72),5:(858,102,64),6:(782,98,62)}[n];return[(x+i*st,124 if n!=3 else 122,d,"A")for i in range(n)]
devices=[]
for rack,lst in((0,pedals),(1,racks)):
    for key,name,sub,group,on,kn,bt,style in lst:
        D=dict(rack=rack,key=key,name=name,sub=sub,group=group,on=on,style=style.split(),knobs=[],buttons=[])
        for q,(x,y,d,st) in zip(kn,(rackKnobs if rack else pedalKnobs)(len(kn))):D["knobs"].append(dict(id=q[0],label=q[1],x=x,y=y,d=d,strip=st,default=q[2]if len(q)>2 else None,unit=q[3]if len(q)>3 else"k"))
        if rack:
            col=D["style"][1];D["buttons"].append(dict(id=on,label=dict(dim="CHORUS",dly="DELAY",rev="REVERB").get(key,"ON"),x=625,y=88,value=-1,color=col));x=625
            for id,labels in bt:
                for v,l in enumerate(labels):D["buttons"].append(dict(id=id,label=l,x=x,y=166,value=-1 if len(labels)==1 else v,color="blue" if key=="rev" else "amber"));x+=66
        devices.append(D)
window=(112,36,440,168)
scenes=dict(amp=(0,150,1400,500),cab=(360,152,680,560),board=(0,150,1400,730),pedal=(700-PW//2,277,PW,PH),rack=(0,395,1400,RH))
if __name__=="__main__":
    here=os.path.dirname(os.path.abspath(__file__))
    json.dump(dict(W=W,H=H,amps=amps,cabs=cabs,knobs=knobs,devices=devices,window=window,scenes=scenes,KX=KX,AK=AK),open(here+"/layout.json","w"),indent=1)
    q=lambda s:'"'+s+'"'
    o=["// Generated by Art/layout.py - do not edit","#pragma once","namespace layout {",f"constexpr int W = {W}, H = {H};",
     "struct Amp { const char *name, *ref, *desc; char strip; int knobY; unsigned tint; };","struct Cab { const char *name, *ref; int ax, ay, bx, by, r; };",
     "struct Knob { const char *page, *id, *label; int x, y, d; char strip; };",
     "// default < -90: the parameter is declared by hand in Processor.cpp","struct FxKnob { const char *id, *label; int x, y, d; char strip, unit; float def; };","struct FxButton { const char *id, *label; int x, y, value; const char* color; };",
     "struct Device { const char *key, *name, *sub, *group, *on; int knob, numKnobs, button, numButtons; };",f"constexpr int pedalW = {PW}, pedalH = {PH}, unitH = {RH}, windowX = {window[0]}, windowY = {window[1]}, windowW = {window[2]}, windowH = {window[3]}, numPedals = {len(pedals)}, numRacks = {len(racks)};",
     "inline const Amp amps[] = {"]+[f"  {{{q(a[0])},{q(a[1])},{q(a[2])},'{a[3]}',{a[4]},0xff{a[5]}}}," for a in amps]+["};","inline const Cab cabs[] = {"]+[f"  {{{q(c[0])},{q(c[1])},{c[2][0][0]},{c[2][0][1]},{c[2][min(1,len(c[2])-1)][0]},{c[2][min(1,len(c[2])-1)][1]},{c[3]}}}," for c in cabs]+["};",
     "inline const Knob knobs[] = {"]+[f"  {{{q(k['page'])},{q(k['id'])},{q(k['label'])},{k['x']},{k['y']},{k['d']},'{k['strip']}'}}," for k in knobs]+["};"]
    fk=[];fb=[];dv=([],[])
    for d in devices:
        dv[d["rack"]].append(f"  {{{q(d['key'])},{q(d['name'])},{q(d['sub'])},{q(d['group'])},{q(d['on'])},{len(fk)},{len(d['knobs'])},{len(fb)},{len(d['buttons'])}}},")
        fk+=[f"  {{{q(k['id'])},{q(k['label'])},{k['x']},{k['y']},{k['d']},'{k['strip']}','{k['unit']}',{'-99' if k['default'] is None else k['default']}}}," for k in d["knobs"]]
        fb+=[f"  {{{q(b['id'])},{q(b['label'])},{b['x']},{b['y']},{b['value']},{q(b['color'])}}}," for b in d["buttons"]]
    o+=["inline const FxKnob fxKnobs[] = {"]+fk+["};","inline const FxButton fxButtons[] = {"]+fb+["};","inline const Device pedals[] = {"]+dv[0]+["};","inline const Device racks[] = {"]+dv[1]+["};","}"]
    open(here+"/../Source/Layout.h","w").write("\n".join(o)+"\n")
