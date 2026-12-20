from art import *
import art,numpy as np
from dice import render,rot
out=D.parent/'outputs'
src=D.parent/'src'

art.shapes=shapes[:1]
m=mark().replace('translate(18 60) rotate(-3 105 18) skewX(-10)','translate(17 8) rotate(-6 14 18) skewX(-10)')
m='<path fill="#0c1837" d="M5 20L19 9L49 4L45 34L8 59L12 33Z"/>'+m+'<path d="M3 55Q21 40 52 39Q30 42 3 55" fill="#18dbc8" stroke="#0b1633" stroke-width="1"/>'+sparkle(43,30,7,'#0f1e38')+sparkle(43,30,5,'#ffc535')
markim=raster(m,69,75,'0 0 56 61')
N=16;W=119;H=135
def pack(im):
 r,g,b=np.asarray(im.convert('RGB'),dtype='u2').transpose(2,0,1)
 return ((r>>3)<<11|(g>>2)<<5|b>>3).byteswap()
def arr(name,a,t='uint16_t'):
 print('constexpr '+t+' '+name+'[]={',file=h)
 a=np.asarray(a).flatten()
 for j in range(0,len(a),40):print(','.join(map(str,a[j:j+40]))+',',file=h)
 print('};',file=h)
def rgb(v):
 v=v.byteswap()
 return Image.fromarray(np.stack((v>>8&248,v>>3&252,v<<3&248),2).astype('u1'))
bases=[];over=[];masks=[];logos=[];cuts=[]
y,x=np.mgrid[:H,:W];x=x-59;y=y-67
for j in range(N):
 a=j*math.pi/2/N
 c,s=math.cos(a),math.sin(a)
 size=min(119,134/(.785*(c+s)+.215))
 R=rot(math.degrees(a),0,0)
 for k in range(3):
  im=Image.new('RGBA',(W,H),'#101831')
  im.alpha_composite(render(R,k%2,size,2,k==2,H,True).crop((8,0,127,H)))
  bases.append(pack(im))
 # Face seam and projected recesses on both planes.
 seam=size*(s-c)/2
 cuts.append(round(67+seam))
 mask=np.zeros((H,W),'u1');pix=np.zeros((H,W,3),'u1')
 for bottom,fac,cy in [(True,c,s*size/2),(False,s,-c*size/2)]:
  if fac<.035:continue
  for row in range(3):
   for col in range(3):
    bit=row*3+col
    flags=sum(1<<n for n,z in enumerate([0,16,257,273,325,341,365]) if z>>bit&1)
    if not flags:continue
    dx=(x-(col-1)*size*.257)/(size*.095)
    dy=((y-cy)/fac-(row-1)*size*.257)/(size*.095)
    d=np.hypot(dx,dy);use=d<1.02
    mask[use]=flags|(0 if bottom else 128)
    light=np.clip(.48+.32*dy+.18*dx,0,1)
    color=np.array([6,10,22])+light[:,:,None]**3*np.array([42,50,59])
    rim=np.array([33,26,27])+light[:,:,None]**2*np.array([211,202,175])
    sheen=50*np.exp(-((dx-.26)**2+(dy-.68)**2)*32)
    color+=sheen[:,:,None]
    w=np.clip((d-.82)*12,0,1)[:,:,None]
    pix[use]=(color*(1-w)+rim*w)[use]
 masks.append(mask);over.append(pack(Image.fromarray(pix)))
 logo=Image.new('RGBA',(W,H))
 hh=max(1,round(75*size/119*c));ww=round(69*size/119)
 logo.alpha_composite(markim.resize((ww,hh),Image.Resampling.LANCZOS),((W-ww)//2,round(67+s*size/2-hh/2)))
 logos.append(np.where(np.array(logo)[:,:,3]>127,pack(logo),0))
def frame(j,k,n,b):
 mask=masks[j]
 v=np.where((mask & np.where(mask>=128,1<<b,1<<n))!=0,over[j],bases[j*3+k])
 if not n:v=np.where(logos[j]!=0,logos[j],v)
 return rgb(v)
proof=Image.new('RGB',(240,405),'#101831')
for row,(j,n,b) in enumerate([(0,0,0),(7,5,3),(0,6,2)]):
 for i in range(2):proof.paste(frame(j,2,n if not i else b,b if not i else n),(121*i,135*row))
proof.resize((720,1215),0).save(out/'Fritillo-Dice.png')
with open(src/'resin.h','w') as h:
 print('namespace resin {',file=h)
 arr('base',bases)
 # Sparse row overlays share a single copy of the lighting across all themes.
 spans=[];offset=[];values=[]
 for j in range(N):
  for yy in range(H):
   offset.append(len(spans)//4)
   for mask,layer in [(masks[j][yy],over[j][yy]),((logos[j][yy]!=0).astype('u1'),logos[j][yy])]:
    for l in np.flatnonzero((mask!=0)&(mask!=np.r_[0,mask[:-1]])):
     end=int(l)+1
     while end<W and mask[end]==mask[l]:end+=1
     spans.extend([int(l),end,int(mask[l]),len(values)])
     values.extend(layer[l:end])
 offset.append(len(spans)//4)
 print(len(values),len(spans),max(offset))
 arr('offset',offset);arr('runs',spans,'uint32_t');arr('ink',values)
 print('}',file=h)
