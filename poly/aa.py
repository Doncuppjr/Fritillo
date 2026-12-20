# Generate score-size faces separately from the animated atlas.
from pathlib import Path
import numpy as np,zlib,re
from PIL import Image
D=Path(__file__).parent
src=D.parent/'src'

# Use the same geometry, with the bevel radius held constant in object space.
from poly import render,types
widths=[62,45,35]
def tile(n,w):
 a=render(n,0,w*6).reshape(w,6,w,6)
 count=(a!=0).sum((1,3))
 light=np.rint(a.sum((1,3))/np.maximum(1,count))
 coverage=np.rint(15*count/36)
 return (light+coverage*64).astype('<u2').tobytes()
faces=b''.join(tile(n,w) for n in types for w in widths)
text=(src/'resin.h').read_text()
def array(name):
 return np.fromstring(text.split(name+'[]={')[1].split('};')[0].strip().rstrip(','),sep=',',dtype='u4')
base=array('base')[:119*135*3].reshape(3,135,119).astype('u2').byteswap()
runs=array('runs').reshape(-1,4);off=array('offset');ink=array('ink').astype('u2').byteswap()
def resized(a,w):
 return np.asarray(Image.fromarray(a.astype('f')).resize((w,w),Image.Resampling.LANCZOS))
def six(i,w):
 if i<3:a=base[i,8:127]
 else:
  a=np.zeros((119,119),'u2')
  for y in range(119):
   for x,end,mask,k in runs[off[y+8]:off[y+9]]:
    if mask&(1<<(i-2)):a[y,x:end]=ink[k:k+end-x]
 valid=(a!=0)&(a!=0x10c6)
 alpha=resized(valid,w)
 def c(channel,cap):
  return np.rint(np.clip(resized(channel*valid,w)/np.maximum(.01,alpha),0,cap)).astype('u2')
 color=c(a>>11,31)<<11|c((a>>5)&63,63)<<5|c(a&31,31)
 cover=np.rint(np.clip(alpha,0,1)*15).astype('u1')
 return np.where(cover,color,0).astype('<u2').tobytes()+cover.tobytes()
cubes=b''.join(six(i,w) for i in range(9) for w in widths)
data=faces+cubes
blob=zlib.compress(data,9)
print(len(faces),len(cubes),len(zlib.compress(faces,9)),len(zlib.compress(cubes,9)),len(blob))
with open(src/'aa.h','w') as h:
 print('#pragma once\nnamespace aa { constexpr int bytes=',len(data),',cubeOffset=',len(faces),'; constexpr uint8_t packed[]={',file=h)
 for j in range(0,len(blob),40):print(','.join(map(str,blob[j:j+40]))+',',file=h)
 print('};}',file=h)


