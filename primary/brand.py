from pathlib import Path
from PIL import Image,ImageFont,ImageDraw
import resvg_py,io,math
D=Path(__file__).parent
# Original athletic lettering, with a softened square counter on the O.
shapes=['M0 0H28V9H11V14H25V23H11V35H0Z',
'M31 0H49Q61 0 61 12Q61 20 54 22L62 35H49L43 24H42V35H31Z M42 9V16H47Q50 16 50 12.5T47 9Z',
'M64 0H75V35H64Z','M78 0H107V10H98V35H87V10H78Z',
'M110 0H121V35H110Z','M125 0H136V25H149V35H125Z',
'M152 0H163V25H176V35H152Z',
'M193 -1Q210 -1 210 15V20Q210 36 193 36Q178 36 178 21V14Q178 -1 193 -1Z M194 9Q189 9 189 15V20Q189 26 194 26Q199 26 199 20V15Q199 9 194 9Z']
def mark():
 layers=''
 for dx,dy,c,width in [(0,5,'#090e27',6),(0,4,'#f36b44',1.2),(0,2,'#ffb640',.65),(0,0,'url(#cream)',.4)]:
  for i,p in enumerate(shapes):
   color='#ffcf46' if i==7 and dy==0 else c
   layers+=f'<path d="{p}" transform="translate({dx} {dy})" fill="{color}" stroke="{color if dy else "#fff1ae"}" stroke-linejoin="round" stroke-width="{width}" fill-rule="evenodd"/>'
 return '<g transform="translate(18 60) rotate(-3 105 18) skewX(-10)">'+layers+'</g>'
def die(x,y,angle,c,side,n):
 pips=[(-8,-8),(8,8),(0,0)]+([(-8,8),(8,-8)] if n==5 else [])
 svg=f'<g transform="translate({x} {y}) rotate({angle})"><rect x="-21" y="-20" width="42" height="46" rx="10" fill="#0b1027"/><rect x="-19" y="-18" width="38" height="42" rx="8" fill="{side}"/><rect x="-19" y="-18" width="38" height="37" rx="8" fill="{c}"/><path d="M-17 -9Q-17 -16 -9 -16H10" fill="none" stroke="#fff" stroke-opacity=".6" stroke-width="1.6" stroke-linecap="round"/>'
 for a,b in pips:svg+=f'<circle cx="{a}" cy="{b}" r="3.35" fill="#101934"/>'
 return svg+'</g>'
def sparkle(x,y,r,color):
 return f'<path transform="translate({x} {y}) scale({r/10})" fill="{color}" d="M0 -11Q1 -1 9 0Q1 1 0 11Q-1 1 -9 0Q-1 -1 0 -11"/>'
defs='<defs><radialGradient id="back"><stop stop-color="#234365"/><stop offset="1" stop-color="#101730"/></radialGradient><linearGradient id="cream" x2="0" y2="1"><stop stop-color="#fffcf6"/><stop offset="1" stop-color="#ffe8b6"/></linearGradient></defs>'
art='<rect width="240" height="135" fill="url(#back)"/>'
for i in range(18):
 a=i*math.pi/9
 pt=lambda r,t:f'{120+r*math.cos(t)} {60+r*math.sin(t)}'
 art+=f'<path d="M120 60L{pt(170,a)}L{pt(170,a+.13)}Z" fill="#459ab5" opacity=".055"/>'
for x,y,r,c in [(40,37,5,'#ffce49'),(75,16,4,'#70e2ce'),(183,27,7,'#ffce49'),(213,20,3,'#64e3dc'),(27,107,3,'#64e3dc'),(200,103,3,'#ffcc51')]:art+=sparkle(x,y,r,c)
art+='<path fill="#53dacf" d="M49 42L80 36L81 41Z M59 49L83 44L84 48Z M162 45L196 38L164 49Z"/>'
art+=die(100,33,-17,'#61e6d6','#168e9d',5)+die(140,28,14,'#ffba44','#e75d3d',3)+mark()
art+='<path d="M63 111Q116 98 185 103Q121 104 63 111" fill="#61e6d6"/>'
def raster(body,w,h,view):
 svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*4}" height="{h*4}" viewBox="{view}">{defs}{body}</svg>'
 return Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_string=svg))).convert('RGB').resize((w,h),Image.Resampling.LANCZOS)
hero=raster(art,240,135,'0 0 240 135')
small=raster('<rect width="240" height="135" fill="#101831"/>'+mark(),102,24,'6 51 226 53')
f=ImageFont.truetype(str(D/'manrope.ttf'),11)
f.set_variation_by_axes([800])
dr=ImageDraw.Draw(hero)
for x,t in [(65,'SHAKE'),(120,'ROLL'),(172,'PLAY')]:dr.text((x,120),t,font=f,anchor='mm',fill='#a0f6ea')
for x in [94,145]:dr.ellipse((x-1,119,x+1,121),fill='#ffcb43')
with open(D.parent/'src/brand.h','w') as o:
 o.write('#pragma once\nnamespace brand {\n')
 for name,im in [('splash',hero),('badge',small)]:
  colors=[(r>>3)*2048+(g>>2)*32+(b>>3) for r,g,b in im.get_flattened_data()]
  o.write('constexpr uint16_t '+name+'[]={\n')
  for i in range(0,len(colors),32):o.write(','.join(map(str,colors[i:i+32]))+',\n')
  o.write('};\n')
  im.putdata([((v>>11)*255//31,((v>>5)&63)*255//63,(v&31)*255//31) for v in colors])
  im.save(D/(name+'.png'))
 o.write('}\n')
hero.resize((720,405),Image.Resampling.NEAREST).save(D/'proof.png')
