"""Collects the Blender output into ../Assets.  python pack.py <renderdir>   (reads what is there, keeps the rest)"""
import sys,os,glob
import numpy as np
from PIL import Image
src=sys.argv[1];dst=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../Assets');N=72
yy,xx=np.mgrid[0:256,0:256];rr=np.hypot(xx-127.5,yy-127.5)/128
f=np.clip((.97-rr)/(.97-.66),0,1);f=np.where(rr<.655,1,.85*f*f*(3-2*f)) # shadow fades out before the tile edge
def soft(im):a=np.array(im.convert('RGBA')).astype(float);a[...,3]*=f;return Image.fromarray(a.round().astype('uint8'))
for k in'ABD':
    if not os.path.exists(f'{src}/knob{k}/071.png'):continue
    s=Image.new('RGBA',(256,256*N))
    for i in range(N):s.paste(soft(Image.open(f'{src}/knob{k}/{i:03d}.png')),(0,256*i))
    s.save(f'{dst}/knob{k}.png',optimize=True)
for n in['board']+[os.path.basename(p)[:-4] for p in glob.glob(src+'/pedal_*.png')+glob.glob(src+'/rack_*.png')]+[f'{k}{i}' for k in('amp','cab') for i in range(8)]:
    if os.path.exists(f'{src}/{n}.png'):Image.open(f'{src}/{n}.png').convert('RGB').save(f'{dst}/{n}.jpg',quality=90,subsampling=0)
for n in['btn_'+c for c in('off','amber','green','red','blue')]+[f'mic{i}' for i in range(5)]:
    if os.path.exists(f'{src}/{n}.png'):Image.open(f'{src}/{n}.png').save(f'{dst}/{n}.png',optimize=True)
def thumb(name,w,crop=None):
    p=f'{dst}/{name}.jpg'
    if os.path.exists(p):
        im=Image.open(p)
        if crop:im=im.crop((im.width*13//100,0,im.width*87//100,im.height))
        im.resize((w,round(im.height*w/im.width)),Image.LANCZOS).save(f'{dst}/thumb_{name}.jpg',quality=90,subsampling=0)
for i in range(8):thumb(f'amp{i}',400,True);thumb(f'cab{i}',400)
for p in glob.glob(dst+'/pedal_*.jpg'):thumb(os.path.basename(p)[:-4],130)
