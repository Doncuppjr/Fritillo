import numpy as np
from math import sin,cos,pi
from PIL import Image
def unit(v):return v/np.maximum(1e-9,np.linalg.norm(v,axis=-1,keepdims=True))
def rot(ax,ay,az):
 x,y,z=np.radians([ax,ay,az])
 return np.array([[cos(z),-sin(z),0],[sin(z),cos(z),0],[0,0,1]])@np.array([[cos(y),0,sin(y)],[0,1,0],[-sin(y),0,cos(y)]])@np.array([[1,0,0],[0,cos(x),-sin(x)],[0,sin(x),cos(x)]])
dots=[[],[(0,0)],[(-1,1),(1,-1)],[(-1,1),(0,0),(1,-1)],[(-1,1),(1,1),(-1,-1),(1,-1)]]
dots.extend([dots[4]+dots[1],dots[4]+[(-1,0),(1,0)]])
def render(R,kind,size=36,ss=3,bone=False,canvas=72,blank=False):
 n=canvas*ss
 yy,xx=np.mgrid[:n,:n]
 # Rays from the viewer through a rounded cube.
 ray=np.stack([(xx+.5-n/2)*2/(size*ss),-(yy+.5-n/2)*2/(size*ss),np.full_like(xx,1)*2],-1).reshape(-1,3).astype('f')
 R=R.astype('f')
 p=ray@R
 for i in range(18):
  q=np.maximum(abs(p)-.785,0)
  dist=np.sqrt((q*q).sum(-1))-.215
  p-=np.maximum(0,dist[:,None])*R[2]
  if i==1:
   valid=np.where((p@R[2])> -1.8)[0];p=p[valid]
 m=(abs(p).max(1)<1.0005)&(np.linalg.norm(np.maximum(abs(p)-.785,0),axis=1)<.216)
 valid=valid[m];p=p[m]
 normal=unit(np.maximum(abs(p)-.785,0)*np.sign(p))
 axis=abs(p).argmax(1)
 numbers=([1,3,5],[5,1,3])[kind]
 colors=([.024,.76,.60],[1.,.416,.034])[kind]
 base=np.tile(colors,(len(normal),1))
 if bone:base=np.array([.99,.84,.64])*(1+.012*np.sin(p@[37,84,93])[:,None]+.015*np.sin(p@[7,3,5])[:,None])
 pip=np.zeros(len(normal),bool)
 for a in range(0 if blank else 3):
  u,v=(a+1)%3,(a+2)%3
  for side,num in [(1,numbers[a]),(-1,7-numbers[a])]:
   ids=np.where((axis==a)&(p[:,a]*side>.999))[0]
   for iu,iv in dots[num]:
    du=p[ids,u]-.486*iu;dv=p[ids,v]-.486*iv
    d=np.sqrt(du*du+dv*dv)/.174
    use=d<1.10
    ix=ids[use];dr=d[use]
    factor=np.where(dr<.86,-.64,-1.05*np.maximum(0,(1.1-dr)/.24))
    normal[ix,u]=du[use]/.174*factor
    normal[ix,v]=dv[use]/.174*factor
    pip[ix[dr<.92]]=True
    base[ix]*=np.where(dr[:,None]>.92,.62,1)
 N=unit(normal)@R.T
 P=p@R.T
 V=unit(np.array([0,0,9])-P)
 L=unit(np.array([-3.,4.,5.])-P*.55)
 light=np.clip((N*L).sum(1),0,1)
 facing=np.clip((N*V).sum(1),0,1)
 refl=N*(2*facing[:,None])-V
 # Warm key, cool rim, soft reflection cards and color through the edge.
 body=base*(.24+.82*light[:,None]+.09*N[:,1:2])
 body+=base**.55*(.06+.22*(1-facing[:,None])**3)
 body*=np.clip(.89+.17*P[:,1:2],.62,1.05)
 body+=np.array([.13,.035,.003] if kind else [.002,.055,.048])*np.clip(1-P[:,1:2],0,2)
 body[pip]=np.array([.005,.009,.025])*(.65+light[pip,None]*1.5)
 for vec,shade,power in [([-.52,.72,.53],[1.,.99,.94],44),([1,.1,-.65],[.4,.65,1],18),([-.95,-.22,-.53],[.43,.65,.83],32),([0,1,-.3],[.75,.95,1.],10)]:
  spec=np.clip(refl@unit(np.array(vec)),0,1)**power
  body+=np.array(shade)*spec[:,None]*np.where(pip[:,None],.08,.68)
 card=np.exp(-((refl[:,0]+.28)/.61)**8-((refl[:,1]-.64)/.12)**6)*(refl[:,2]>0)
 body+=card[:,None]*np.where(pip[:,None],.1,.5)
 body+=((1-facing[:,None])**4)*np.array([.24,.36,.49])
 pix=np.zeros((n*n,4),'u1')
 pix[valid,:3]=np.clip(255*body**.49,0,255).astype('u1')
 pix[valid,3]=255
 return Image.fromarray(pix.reshape(n,n,4)).resize((canvas,canvas),Image.Resampling.LANCZOS)
if __name__=='__main__':
 im=Image.new('RGBA',(240,135),'#101830')
 for j,R in enumerate([rot(-17,-20,13),rot(-17,21,-12)]):
  im.alpha_composite(render(R,j),(58+50*j,22))
 im.resize((960,540),0).save('work/intro/test.png')





