#pragma once
#include "resin.h"
// RGB565 in native sprite byte order. Each frame has two visible faces.
// A run encodes [begin,end), a pip membership bitset and a shading offset.
static void drawResin(int index,int x,int y,int w,int current,int next,int step,int first,int limit){
  if(step==16){step=0;current=next;}
  const int angle=step;
  const auto base=resin::base+(angle*3+(bone?2:index%2))*119*135;
  const int center=y+w/2;
  int extent=step?min(135,w*135/119):w;
  int side=step&&w>119?min(w,(step==1||step==15)?126:119):w;
  int left=x+(w-side)/2;
  const int scale=119*65536/side;
  int top=center-extent/2;
  auto buf=(uint16_t*)screen.getBuffer();
  uint16_t line[119];
  for(int row=max(0,first-top);row<min(extent,limit-top);row++){
    int src=67+(((row-extent/2)*scale+32768)>>16);
    if(src<0||src>=135)continue;
    int key=angle*135+src;
    auto dst=buf+240*(top+row)+left;
    auto pixels=side==119&&layout==0?dst:line;
    memcpy(pixels,base+119*src,238);
    for(auto p=resin::runs+4*resin::offset[key],end=resin::runs+4*resin::offset[key+1];p<end;p+=4){
      unsigned flags=p[2];
      if(flags&(1u<<((flags&128)?next:current)))
        memcpy(pixels+p[0],resin::ink+p[3],2*(p[1]-p[0]));
    }
    if(pixels==line){
      int u=scale/2;
      for(int dx=0;dx<side;dx++,u+=scale){
        uint16_t v=line[u>>16];
        if(!layout||v!=__builtin_bswap16(bg))dst[dx]=v;
      }
    }
  }
}






