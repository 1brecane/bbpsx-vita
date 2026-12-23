"""Draw the picture behind the title menu's pages, Yharnam at night (menuback.bin: u16 width, u16 height, RGBA). Drawn from nothing: no game files needed.
  python3 tools/make_menu_back.py [OUT_FILE [PICTURE.png]]      (default src/sce_sys/menuback.bin, which CMake packs in the VPK; PICTURE.png = the same view, not darkened)"""
import os,sys,math,random,struct
import numpy as np
from PIL import Image,ImageDraw,ImageFilter,ImageChops
out=sys.argv[1] if len(sys.argv)>1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','sce_sys','menuback.bin')
W,H,K=960,544,4; random.seed(7); rng=np.random.default_rng(7)
# clouds
def noise(ox,oy):
    a=rng.random((oy+3,ox+3)); return np.asarray(Image.fromarray((a*255).astype('uint8')).resize((W,H),Image.BICUBIC),float)/255
c=sum(noise(int(3*2**i),int(5*2**i))*.55**i for i in range(6)); c=(c-c.min())/(c.max()-c.min()); c=np.clip((c-.22)*1.35,0,1)
y=np.linspace(0,1,H)[:,None]; x=np.linspace(0,1,W)[None,:]
glow=np.exp(-(((x-.80)/.30)**2+((y-.40)/.42)**2)); L=(.16+.36*c)*(.55+.75*glow)*(1-.35*y)
sky=np.stack([L*205,L*216,L*246],2)
im=Image.fromarray(np.clip(sky,0,255).astype('uint8'))
def layer(): return Image.new('L',(W*K,H*K),0)
class G:
    def __init__(s): s.m=layer(); s.d=ImageDraw.Draw(s.m)
    def p(s,pts,f=255): s.d.polygon([(a*K,b*K) for a,b in pts],fill=f)
    def r(s,x0,y0,x1,y1,f=255): s.p([(x0,y0),(x1,y0),(x1,y1),(x0,y1)],f)
    def spire(s,x,top,base,w,cr=True,fin=True):
        s.p([(x-w/2,base),(x-w*.06,top),(x+w*.06,top),(x+w/2,base)])
        if cr:
            n=max(3,int((base-top)/11))
            for i in range(1,n):
                t=i/n; yy=top+(base-top)*t; hw=w/2*t; q=1.6+w*.05
                for g in (-1,1): s.p([(x+g*hw*.9,yy-q),(x+g*(hw+q*1.3),yy-q*1.3),(x+g*(hw+q*.5),yy+q*.6)])
        if fin: s.r(x-.7,top-13,x+.7,top+2); s.r(x-3,top-9,x+3,top-7.6); s.d.ellipse(((x-1.8)*K,(top-3)*K,(x+1.8)*K,(top+.6)*K),fill=255)
    def pier(s,x,w,cap,bot,sp):       # buttress with a pinnacle
        s.r(x-w/2,cap,x+w/2,bot); s.r(x-w/2-2,cap,x+w/2+2,cap+3); s.r(x-w/2-1.5,cap+16,x+w/2+1.5,cap+18.5); s.spire(x,cap-sp,cap,w*.95)
        for g in (-1,1): s.spire(x+g*w/2,cap-sp*.3,cap,w*.28,False,False)
    def arch(s,x,yb,w,h,f): s.p([(x-w/2,yb),(x-w/2,yb-h*.55)]+[(x-w/2+w*t/12,yb-h*.55-h*.45*math.sin(math.pi*t/12)**.75) for t in range(13)]+[(x+w/2,yb-h*.55),(x+w/2,yb)],f)
    def out(s): return s.m.resize((W,H),Image.LANCZOS)
# the city, far off in the haze
far=G()
xx=-10
while xx<970:
    w=random.randint(14,40); t=random.randint(438,476); far.r(xx,t,xx+w,H)
    k=random.random()
    if k<.5: far.spire(xx+w/2,t-random.randint(24,60),t,w*.7,False)
    elif k<.8: far.p([(xx-2,t),(xx+w/2,t-14),(xx+w+2,t)])
    else: far.r(xx+3,t-10,xx+7,t)
    xx+=w-3
im.paste((30,34,46),(0,0),far.out().filter(ImageFilter.GaussianBlur(.8)))
mid=G()
for xx,t,w,h in ((560,430,26,70),(592,452,34,34),(905,404,30,84),(944,436,40,50)): mid.r(xx-w/2,t,xx+w/2,H); mid.spire(xx,t-h,t,w*.8)
im.paste((16,18,26),(0,0),mid.out())
# the tower
T=G(); cx=768
T.r(660,232,876,H); T.p([(640,H),(640,400),(660,384),(876,384),(898,400),(898,H)])
T.p([(662,236),(cx,142),(874,236)]); T.p([(656,238),(cx,136),(880,238),(874,242),(cx,146),(662,242)])
for i in range(1,12):
    t=i/12
    for g in (-1,1): X=cx+g*108*t; Y=138+100*t; T.p([(X-2.4,Y+2),(X,Y-6),(X+2.4,Y+2)])
T.r(cx-20,126,cx+20,176); T.r(cx-23,126,cx+23,130); T.spire(cx,42,126,38)
for g in (-1,1): T.spire(cx+g*20,98,128,9,False)
T.pier(664,30,196,H,92); T.pier(874,32,176,H,104); T.pier(634,22,322,H,62); T.pier(906,24,304,H,70)
for g,a,b in ((-1,634,664),(1,906,874)):      # flying buttresses
    for dy in (0,9): T.p([(a,346+dy),(b,300+dy),(b,305+dy),(a,352+dy)])
for X in range(664,876,9): T.r(X,226,X+4,234)
T.r(656,384,882,390); T.r(650,452,888,457)
sil=T.out(); im.paste((5,6,10),(0,0),sil)
# faint relief and windows
D=G()
for X in (700,734,768,802,836): D.arch(X,446,18,48,255)
for X in (690,716,742,768,794,820,846): D.arch(X,496,12,30,255)
D.r(684,238,686,384); D.r(850,238,852,384); D.r(656,391,882,392); D.r(650,458,888,459)
m=D.out().point(lambda v:int(v*.45)); im.paste((22,38,40),(0,0),m)
# the clock
def rose(col):
    o=G(); X,Y=cx,300; pt=lambda r,a:(X+r*math.cos(a),Y+r*math.sin(a))
    el=lambda r,f:o.d.ellipse(((X-r)*K,(Y-r)*K,(X+r)*K,(Y+r)*K),fill=f)
    el(60,255); el(57,0); el(54,215)
    for i in range(24):
        a=i*math.pi/12; o.d.line([tuple(v*K for v in pt(36,a)),tuple(v*K for v in pt(54,a))],fill=0,width=int(1.6*K))
    for i in range(12):
        a=(i+.5)*math.pi/6; q=pt(45,a); o.d.ellipse(((q[0]-4.6)*K,(q[1]-4.6)*K,(q[0]+4.6)*K,(q[1]+4.6)*K),fill=255,outline=0,width=K)
    el(37,0); el(35,235)
    for i in range(12):
        a=i*math.pi/6; o.p([pt(12,a-.09),pt(35,a-.045),pt(35,a+.045),pt(12,a+.09)],0)
    el(14,0); el(12,255); el(4,60)
    o.p([pt(4,2.2),pt(31,-1.95),pt(4,-.1)],0); o.p([pt(4,1.2),pt(22,-.35),pt(4,-1.8)],0)
    return o.out()
ro=rose(0); g=np.asarray(ro,float)/255
yy,xx=np.mgrid[0:H,0:W]; d=np.hypot(xx-cx,yy-300); hot=np.clip(1-d/62,0,1)[...,None]
col=np.array([46,150,110])*(1-hot)+np.array([205,255,220])*hot
A=np.asarray(im,float); A=A*(1-g[...,None])+col*g[...,None]
b=np.asarray(ro.filter(ImageFilter.GaussianBlur(16)),float)/255; b2=np.asarray(ro.filter(ImageFilter.GaussianBlur(46)),float)/255
A+=b[...,None]*np.array([20,95,66])+b2[...,None]*np.array([22,84,66])
# haze along the bottom
f=np.clip((yy-430)/114,0,1)[...,None]*.35; A=A*(1-f)+np.array([20,23,32])*f
if len(sys.argv)>2: Image.fromarray(np.clip(A,0,255).astype('uint8')).save(sys.argv[2])      # the same picture before it is darkened: make_livearea.py uses it
A*=1-.88*np.clip(1-xx/620,0,1)[...,None]**.8      # darker towards the left, where the text goes
im=Image.fromarray(np.clip(A+rng.normal(0,1.2,(H,W,1)),0,255).astype('uint8')).convert('RGBA')
os.makedirs(os.path.dirname(os.path.abspath(out)),exist_ok=True); open(out,'wb').write(struct.pack('<2H',W,H)+im.tobytes()); print('wrote',os.path.normpath(out),im.size)
