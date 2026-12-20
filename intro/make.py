from art import *
from dice import render,rot
import numpy as np, wave,subprocess,imageio_ffmpeg
out=D.parent/'outputs'
bg=raster(art)
logo=raster(mark()+'<path d="M63 111Q116 98 185 103Q121 104 63 111" fill="#61e6d6"/>')
stars=raster(sparkle(52,39,6,'#ffd145')+sparkle(184,22,5,'#70ffe5'))
N=92
t=np.arange(32000)/16000
audio=t*0
rng=np.random.default_rng(124)
for tm,vol,f in [(.4,1,840),(.5,.91,1030),(.68,.68,944),(.78,.6,1130),(.84,.4,972),(.94,.35,1110),(1.06,.28,659),(1.19,.3,988),(1.3,.33,1318)]:
 u=np.maximum(t-tm,0)
 audio+=vol*(u>0)*(np.exp(-u*185)*rng.normal(size=len(t))*.48+sum(np.sin(6.283185*u*f*k)*np.exp(-u*k*(64 if tm<1 else 7))/k for k in [1,1.57 if tm<1 else 2,2.84 if tm<1 else 3]))
pcm=(audio*30000/max(abs(audio))).astype('<i2')
with wave.open(str(D/'intro.wav'),'wb') as a:
 a.setparams((1,2,16000,0,'NONE','NONE'));a.writeframes(pcm.tobytes())
data=bytearray();seen={}
with open(D.parent/'src/intro.h','w') as h:
 def arr(name,a,typ='uint16_t'):
  print('constexpr '+typ+' '+name+'[]={',file=h)
  for i in range(0,len(a),32):print(','.join(map(str,a[i:i+32]))+',',file=h)
  print('};',file=h)
 print('namespace intro {',file=h)
 arr('audio',pcm,'int16_t')
 for bone,name in enumerate(['Jewel','Bone']):
  frames=[];prev=np.zeros(32400,'<u2');ids=[]
  for i in range(N):
   im=bg.copy()
   for j in range(2):
    k=min(42,i-5*j)
    if k<0:continue
    a,b,H=next(v for v in [(0,20,67),(20,34,18),(34,42,6)] if k<=v[1])
    u=(k-a)/(b-a);z=H*(1-u*u if not a else 4*u*(1-u))
    d=(1-k/42)**1.55;s=1-2*j
    R=rot(-17+360*d*s,-20+41*j+450*d*s,13-25*j-170*d*s)
    x=round(120-s*(27+115*d));y=round(55-18*(.215+.785*abs(R[1]).sum())-z)
    ImageDraw.Draw(im).ellipse((x-22,51,x+22,57),fill='#081329')
    im.alpha_composite(render(R,j,bone=bone),(x-36,y-36))
   if i>=48:
    u=min(1,(i-48)/18)
    im.alpha_composite(logo,(0,round(85*(1-u)**3-6*math.sin(math.pi*u)**3)))
   if i>=65:im.alpha_composite(stars)
   if i>=70:
    f=ImageFont.truetype(str(D.parent/'primary/manrope.ttf'),11);f.set_variation_by_axes([800])
    dr=ImageDraw.Draw(im)
    for x,word in [(65,'SHAKE'),(120,'ROLL'),(172,'PLAY')]:dr.text((x,120),word,font=f,anchor='mm',fill='#a0f6ea')
    for x in [94,145]:dr.ellipse((x-1,119,x+1,121),fill='#ffcb43')
   r,g,b=np.asarray(im.convert('RGB'),dtype='u2').transpose(2,0,1)
   v=((r>>3)<<11|(g>>2)<<5|b>>3).flatten().byteswap()
   diff=np.flatnonzero(v!=prev);chunk=bytearray()
   if len(diff):
    for run in np.split(diff,np.flatnonzero(np.diff(diff)>4)+1):
     l=int(run[0]);end=int(run[-1])+1
     chunk+=np.array([l,end-l],'<u2').tobytes()+v[l:end].tobytes()
   chunk+=b'\xff\xff';key=bytes(chunk)
   if key not in seen:seen[key]=len(data)//2;data.extend(chunk)
   ids.append(seen[key]);p=ids[-1]*2
   while True:
    l=int.from_bytes(data[p:p+2],'little')
    if l==65535:break
    n=int.from_bytes(data[p+2:p+4],'little');p+=4
    prev[l:l+n]=np.frombuffer(data,'<u2',n,p);p+=2*n
   assert np.array_equal(prev,v)
   frames.append(np.stack([r&248,g&252,b&248],2).astype('u1').tobytes())
  arr(name,ids,'uint32_t')
  Image.frombytes('RGB',(240,135),frames[-1]).resize((720,405),0).save(out/(name+'.png'))
  subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-loglevel','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s','240x135','-r','50','-i','-','-i',str(D/'intro.wav'),'-vf','scale=960:540:flags=neighbor','-pix_fmt','yuv420p','-c:v','libx264','-crf','14',str(out/(name+'.mp4'))],input=b''.join(frames+[frames[-1]]*35),check=True)
 print(len(data));arr('words',np.frombuffer(data,'<u2'));print('}',file=h)

