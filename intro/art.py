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
def sparkle(x,y,r,color):
 return f'<path transform="translate({x} {y}) scale({r/10})" fill="{color}" d="M0 -11Q1 -1 9 0Q1 1 0 11Q-1 1 -9 0Q-1 -1 0 -11"/>'
defs='<defs><radialGradient id="back"><stop stop-color="#234365"/><stop offset="1" stop-color="#101730"/></radialGradient><linearGradient id="cream" x2="0" y2="1"><stop stop-color="#fffcf6"/><stop offset="1" stop-color="#ffe8b6"/></linearGradient></defs>'
art='<rect width="240" height="135" fill="url(#back)"/>'
for i in range(18):
 a=i*math.pi/9
 pt=lambda r,t:f'{120+r*math.cos(t)} {60+r*math.sin(t)}'
 art+=f'<path d="M120 60L{pt(170,a)}L{pt(170,a+.13)}Z" fill="#459ab5" opacity=".055"/>'

def raster(body,w=240,h=135,view="0 0 240 135"):
 svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{w*4}" height="{h*4}" viewBox="{view}">{defs}{body}</svg>'
 return Image.open(io.BytesIO(resvg_py.svg_to_bytes(svg_string=svg))).convert('RGBA').resize((w,h),Image.Resampling.LANCZOS)

