#pragma once
#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#include <miniz.h>
#include "poly.h"
#include "table.h"
#include "score_aa.h"
namespace poly {
static uint8_t *atlas,*across;
static uint16_t *canvas(){return (uint16_t*)screen.getBuffer();}
// Cache ink coverage and the bevel direction from the Manrope alpha mask.
static uint8_t* carving[11][10];
static void carve(){
  size_t bytes=0;
  for(int l=0;l<=10;l++)for(char c='0';c<='9';c++){
    auto &g=typeface::get(c,l);bytes+=(g.w+2)*(g.h+2);
  }
  auto p=(uint8_t*)ps_malloc(bytes);
  if(!p)return;
  for(int l=0;l<=10;l++)for(char c='0';c<='9';c++){
    auto &g=typeface::get(c,l);
    carving[l][c-'0']=p;
    auto alpha=[&](int x,int y)->int{
      if(unsigned(x)>=g.w||unsigned(y)>=g.h)return 0;
      int n=y*g.w+x;
      auto v=typeface::bitmap[g.offset+n/2];
      return n&1?v&15:v>>4;
    };
    for(int y=-1;y<=g.h;y++)for(int x=-1;x<=g.w;x++){
      int a=alpha(x,y);
      int slope=2*(alpha(x,y-1)-alpha(x,y+1))+alpha(x-1,y)-alpha(x+1,y);
      int bevel=min(7,(abs(slope)+3)/6);
      if(l<4)bevel=bevel*2/3;
      *p++=a|(bevel<<4)|(slope<0?128:0);
    }
  }
}
static void init(){
  carve();
  constexpr size_t bytes=6*steps*size*size;
  atlas=(uint8_t*)ps_malloc(bytes);
  auto decoder=(tinfl_decompressor*)malloc(sizeof(tinfl_decompressor));
  size_t in=sizeof packed,out=bytes;
  if(decoder)tinfl_init(decoder);
  if(!atlas||!decoder||tinfl_decompress(decoder,packed,&in,atlas,atlas,&out,TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF)!=TINFL_STATUS_DONE||out!=bytes){
    free(atlas);atlas=nullptr;
  }
  free(decoder);
  if(atlas && (across=(uint8_t*)ps_malloc(bytes))){
    for(size_t j=0;j<bytes;j+=size*size)
      for(int y=0;y<size;y++)for(int x=0;x<size;x++)
        across[j+y*size+x]=atlas[j+x*size+y];
  }
}
static int kind(){return sides==4?0:sides==8?1:sides==10?2:sides==12?3:sides==20?4:5;}
struct Die {
  int x,y,w,index,frame,number,cx,cy,level,textWidth,stretch;
  bool horizontal;
  char str[5];
  void prepare(int i,bool reverse,bool sidewaysRoll,int left,int top,int width,int step,int a,int b){
    index=i;x=left;y=top;w=width;
    int t=step>steps/2?step-steps:step;
    frame=(reverse?steps-step:step)%steps;
    horizontal=sidewaysRoll&&frame&&across;
    number=step>steps/2?b:a;
    snprintf(str,sizeof str,"%d",number);
    int shift=(reverse?-t:t)*w/19;
    cx=x+w/2+(horizontal?shift:shift/2);
    cy=y+w/2+(horizontal?shift/2:shift)+(sides==4?w/10:sides==10?w/16:0);
    stretch=12-abs(t);
    for(level=10;level>=0;--level){
      textWidth=0;
      for(auto s=str;*s;s++)textWidth+=typeface::get(*s,level).advance;
      if(!level||(textWidth<=w*(sides==20?47:53)/100&&typeface::get('0',level).h<=w*(sides==4?33:30)/100))break;
    }
  }
  void draw(int first,int limit){
    if(first>=y+w||limit<=y)return;
    auto pixels=(horizontal?across:atlas)+(kind()*steps+frame)*size*size;
    auto palette=colors+64*(bone?2:index%2);
    int scale=size*65536/w;
    if(aa::available(w))aa::face(kind(),x,y,w,palette,first,limit);
    else for(int row=max(y,first);row<min(y+w,limit);row++){
      auto src=pixels+size*(((row-y)*scale+scale/2)>>16);
      auto dst=canvas()+row*240+x;
      int u=scale/2;
      for(int k=0;k<w;k++,u+=scale){
        auto c=src[u>>16];
        if(c)dst[k]=palette[c];
      }
    }
    if(!number){
      // Reuse the title-style F from the unrolled D6 artwork.
      int side=w*(sides==4?65:sides==20?60:73)/100;
      int top=cy-side/2;
      for(int row=max(first,top);row<min(limit,top+side);row++){
        int sy=8+(row-top)*119/side;
        auto dst=canvas()+240*row+cx-side/2;
        for(auto p=resin::runs+4*resin::offset[sy],end=resin::runs+4*resin::offset[sy+1];p<end;p+=4){
          if(p[2]!=1)continue;
          for(int k=(p[0]*side+118)/119;k<int((p[1]*side+118)/119);k++)
            dst[k]=resin::ink[p[3]+k*119/side-p[0]];
        }
      }
      return;
    }
    int left=cx-textWidth/2;
    int vertical=horizontal?12:stretch;
    for(auto s=str;*s;s++){
      auto& g=typeface::get(*s,level);
      auto map=carving[level][*s-'0'];
      int top=cy+g.y*vertical/12;
      for(int row=max(first,top-1);row<min(limit,top+g.h*vertical/12+1);row++){
        int yy=row<top?-1:(row-top)*12/vertical;
        auto dst=canvas()+row*240;
        for(int k=-1;k<=g.w;k++){
          int xx=left+g.x+k;
          if(horizontal)xx=cx+(xx-cx)*stretch/12;
          if(unsigned(xx)>=240)continue;
          int m=0;
          if(map)m=map[(yy+1)*(g.w+2)+k+1];
          else if(unsigned(k)<g.w&&unsigned(yy)<g.h){
            int n=g.w*yy+k,v=typeface::bitmap[g.offset+n/2];
            m=n&1?v&15:v>>4;
          }
          if(!m)continue;
          int a=m&15,b=(m>>4)&7;
          bool shadow=m&128;
          uint16_t base=__builtin_bswap16(dst[xx]);
          // Dark upper cut, reflected light on the lower lip, painted recess.
          uint16_t ink=shadow?0x0022:0x10e5;
          if(b){
            base=typeface::mix(base,shadow?0x28c2:0xfffd,b+(shadow?0:b/2));
            if(!shadow)ink=typeface::mix(ink,0x84b4,b);
          }
          dst[xx]=__builtin_bswap16(a==15?ink:typeface::mix(base,ink,a));
        }
      }
      left+=g.advance;
    }
  }
};
static void score(int cx,int cy,int value,int first,int limit){
  int n=value<10?1:value<100?2:3;
  int w=n==3?28:40,h=n==3?41:58,spacing=w-2;
  int top=cy-h/2;
  for(int i=0;i<n;i++,value/=10){
    int x=cx+(n-1)*spacing/2-i*spacing-w/2;
    if(x>=240)continue;
    for(int row=max(top,first);row<min(limit,top+h);row++){
      auto src=table::digits+value%10*2320+40*((row-top)*58/h);
      auto dst=canvas()+row*240+x;
      for(int j=0;j<w&&x+j<240;j++){
        auto color=src[j*40/w];
        if(color)dst[j]=color;
      }
    }
  }
}
}
