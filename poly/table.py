from art import mark,raster
from pathlib import Path
from PIL import Image,ImageFont,ImageDraw,ImageFilter
import numpy as np
D=Path(__file__).parent
src=D.parent/'src'

font=ImageFont.truetype(str(D.parent/'primary/manrope.ttf'),64)
font.set_variation_by_axes([800])
y,x=np.mgrid[:135,:240];rng=np.random.default_rng(145)
light=np.exp(-((x-90)/148)**2-((y-55)/103)**2)
noise=rng.normal(0,1,(135,240))
nap=(noise+.45*np.roll(noise,(1,1),(0,1))+.25*np.roll(noise,(1,0),(0,1)))
felt=Image.fromarray(np.clip([3,34,29]+light[:,:,None]*[8,74,40]+nap[:,:,None]*[3.5,7,5],0,255).astype('u1')).convert('RGBA')
felt.alpha_composite(raster(mark(),102,24,'6 51 226 53'),(29,7))
def pack(im):
 r,g,b=np.array(im.convert('RGB'),dtype='u2').transpose(2,0,1)
 return ((r>>3)<<11|(g>>2)<<5|(b>>3)).byteswap()
def digit(n):
 im=Image.new('L',(40,58));d=ImageDraw.Draw(im)
 l,t,r,b=font.getbbox(str(n))
 d.text(((40-r-l)//2,(52-b-t)//2),str(n),fill=255,font=font,stroke_width=1,stroke_fill=255)
 im=im.crop(im.getbbox()).resize((22 if n==1 else 32,45),Image.Resampling.LANCZOS)
 m=Image.new('L',(40,58));m.paste(im,((40-im.width)//2,4))
 top=np.array(m)>115
 out=Image.new('RGBA',m.size)
 for dy,color in [(6,'#042520'),(4,'#3d2131'),(2,'#5d2631'),(0,'#482230')]:
  out.paste(color,(0,dy,40,58+dy),m.filter(ImageFilter.MaxFilter(5)))
 for dy,color in [(4,'#bc4625'),(3,'#f57b27'),(2,'#e09525')]:
  out.paste(color,(0,dy,40,58+dy),m)
 y,x=np.mgrid[:58,:40]
 z=np.array(m.filter(ImageFilter.GaussianBlur(1.15)),dtype=float)/255
 gy,gx=np.gradient(z)
 a=(gx*.66+gy)*310
 colors=np.array([[255,255,215],[255,220,83],[255,189,37],[255,159,19],[255,222,60]])
 rgb=np.stack([np.interp(y+x*.12,[5,14,27,28,52],c) for c in colors.T],2)
 rgb+=a[:,:,None]*[.65,1,1.5]
 out.paste(Image.fromarray(np.clip(rgb,0,255).astype('u1')),(0,0),m)
 return np.where(np.array(out)[:,:,3]>96,pack(out),0)
with open(src/'table.h','w') as f:
 print('#pragma once\nnamespace table {',file=f)
 for name,data in [('cloth',pack(felt)),('digits',np.array([digit(n) for n in range(10)]))]:
  print('constexpr uint16_t '+name+'[]={',file=f)
  a=data.flatten()
  for j in range(0,len(a),36):print(','.join(map(str,a[j:j+36]))+',',file=f)
  print('};',file=f)
 print('}',file=f)


