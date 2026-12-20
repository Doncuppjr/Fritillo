from pathlib import Path
import itertools as it,numpy as np,zlib,math
from PIL import Image,ImageDraw
D=Path(__file__).parent
src=D.parent/'src'

W=116;N=12
def unit(a):return a/np.maximum(1e-9,np.linalg.norm(a,axis=-1,keepdims=True))
def axisrot(a,t):
 x,y,z=unit(np.array(a,dtype=float));A=np.array([[0,-z,y],[z,0,-x],[-y,x,0]])
 return np.eye(3)+np.sin(t)*A+(1-np.cos(t))*A@A
def model(n):
 g=(1+5**.5)/2
 cube=list(it.product([-1,1],repeat=3))
 axis=[1,0,0];angle=np.pi/2
 if n==4:p=[v for v in cube if np.prod(v)>0];angle=np.pi
 if n==8:p=cube
 if n==10:
  p=[[np.cos(i*np.pi/5),np.sin(i*np.pi/5),.83*(-1)**i] for i in range(10)]
  axis=[0,0,1];angle=2*np.pi/5
 if n==12:
  p=[np.roll([0,a,b*g],k) for k in range(3) for a,b in it.product([-1,1],repeat=2)]
  axis=p[4];angle=2*np.pi/5
 if n==20:
  p=cube+[np.roll([0,a*g,b/g],k) for k in range(3) for a,b in it.product([-1,1],repeat=2)]
  axis=[0,1,g];angle=2*np.pi/5
 if n==100:
  p=[]
  for i in range(10):
   z=.9-.2*i
   for j in range(10):
    t=(j+i*.5)*np.pi/5
    p.append([np.cos(t)*np.sqrt(1-z*z),np.sin(t)*np.sqrt(1-z*z),z])
  p[0],p[40]=p[40],p[0];axis=[0,0,1];angle=2*np.pi/5
 p=unit(np.array(p,float))
 if n!=100:
  tris=p[np.array(list(it.combinations(range(n),3)))]
  tris=tris[np.abs(np.linalg.det(tris))>1.e-6]
  v=np.linalg.inv(tris).sum(2);v=v[(v@p.T).max(1)<1.00001]
  v=np.unique(v.round(6),axis=0)
 else:v=unit(p)*1.06
 z=p[0];y=unit(v[np.argmax(v@z)]-z) if n!=100 else unit(np.cross(z,[1,0,0]))
 if n==10:y=unit(np.array([0,0,1])-z*z[2])
 x=unit(np.cross(y,z));y=np.cross(z,x)
 R=np.array([x,y,z])
 assert np.min((p@axisrot(axis,angle)@p.T).max(1))>.999
 return p,v,R,axis,angle
def render(n,j,W=W):
 p,v,R,axis,angle=model(n)
 f=j/N
 R=axisrot([0,0,1],.22*np.sin(2*np.pi*f))@axisrot([1,0,0],.27*np.sin(np.pi*f)**2)@R@axisrot(axis,angle*f)
 p=p@R.T;v=v@R.T
 size=(W*113/116)/(np.ptp(v[:,:2],axis=0).max() if n!=100 else 2.14)
 off=(v.max(0)+v.min(0))*.5 if n!=100 else np.zeros(3)
 Y,X=np.mgrid[:W,:W];X=(X+.5-W/2)/size+off[0];Y=-(Y+.5-W/2)/size+off[1]
 z=np.full_like(X,100.);rear=-z;ix=np.zeros_like(X,int)
 for i,(a,b,c) in enumerate(p):
  t=(1-a*X-b*Y)
  if c>1e-7:
   ix[t/c<z]=i;z=np.minimum(z,t/c)
  elif c< -1e-7:rear=np.maximum(rear,t/c)
  else:rear[t<0]=200
 inside=z>=rear
 P=np.stack((X,Y,z),2)
 normal=p[ix]
 dist=np.ones_like(z)*30;edge=normal.copy()
 for i,(a,b,c) in enumerate(p):
  d=(1-a*X-b*Y-c*z)*size*116/W
  use=(ix!=i)&(d<dist)
  edge[use]=p[i];dist[use]=d[use]
 blend=.48*np.clip(1-dist/2.7,0,1)[:,:,None]
 M=unit(normal*(1-blend)+edge*blend)
 L=unit(np.array([-.56,.82,1.1])-P*.1)
 light=np.clip((M*L).sum(2),0,1)
 facing=np.clip(M[:,:,2],0,1)
 H=unit(L+unit([0.,0.,8.]-P))
 spec=np.clip((H*M).sum(2),0,1)**56
 a=.28+.53*light+.09*facing+.13*Y+.38*spec+.16*(1-facing)**3
 a+=.25*np.exp(-((dist-1)/.79)**2)-.12*np.exp(-dist.clip(0))
 # Rounded silhouette picks up a cool rim.
 rim=inside.copy()
 delta=round(W/116)
 for dy,dx in [(delta,0),(-delta,0),(0,1*delta),(0,-delta)]:
  rim&=np.roll(inside,(dy,dx),(0,1))
 a+=np.where(inside&~rim,.28,0)
 a+=.035*np.sin((X*.7+Y)*3.5)
 return np.where(inside,np.clip(np.rint(a*48),1,62),0).astype('u1')
def palette(kind):
 t=np.arange(64)[:,None]/48
 color=np.array([[65,238,213],[255,155,48],[255,234,198]])[kind]
 a=color*t+np.clip((t-.86)*2.0,0,1)*(255-color)+np.clip(.75-t,0,1)*[0,12,38]
 a[0]=[16,24,48]
 return np.clip(a,0,255).astype('u1')
types=[4,8,10,12,20,100]
if __name__=='__main__':
 frames=np.array([[render(n,j) for j in range(N)] for n in types])
 blob=zlib.compress(frames.tobytes(),9)
 print(len(blob),frames.shape)
 pal=np.array([palette(k) for k in range(3)])
 r,g,b=pal.astype('u2').transpose(2,0,1)
 with open(src/'poly.h','w') as h:
  print('#pragma once\nnamespace poly { constexpr int size=',W,',steps=',N,';',file=h)
  for name,ty,data in [('colors','uint16_t',((r>>3)<<11|(g>>2)<<5|(b>>3)).byteswap().flatten()),('packed','uint8_t',blob)]:
   print('constexpr '+ty+' '+name+'[]={',file=h)
   for j in range(0,len(data),36):print(','.join(map(str,data[j:j+36]))+',',file=h)
   print('};',file=h)
  print('}',file=h)
 Image.fromarray(np.vstack([np.hstack([pal[k][row[j]] for k,j in [(2,0),(0,4),(1,8)]]) for row in frames])).save(D/'sheet.png')
 
 
 
 
