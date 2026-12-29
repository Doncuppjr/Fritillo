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







// Each visible band reads contiguous rows. Build once per die per frame,
// before DMA touches its rows. Max 2x119^2, 1x135^2 or 8x65^2 pixels.
static uint16_t *sideways;
static void initAcross(){
  sideways=(uint16_t*)ps_malloc(8*65*65*sizeof(uint16_t));
}
static void drawAcross(int i,int x,int y,int w,int a,int b,int step,int first,int limit){
  auto tile=sideways+i*w*w;
  if(!first){
    auto base=resin::base+(step*3+(bone?2:i%2))*119*135;
    // Fit the entire tipped face into its cell. Transpose in small blocks
    // so adjacent writes share cache lines even on the largest dice.
    uint16_t block[8][119];
    for(int col=0;col<w;col+=8){
      int n=min(8,w-col);
      for(int k=0;k<n;k++){
        int src=((2*(col+k)+1)*135)/(2*w);
        auto line=block[k];
        memcpy(line,base+119*src,119*sizeof(uint16_t));
        int key=step*135+src;
        for(auto p=resin::runs+4*resin::offset[key],end=resin::runs+4*resin::offset[key+1];p<end;p+=4){
          if(p[2]&(1u<<((p[2]&128)?b:a)))
            memcpy(line+p[0],resin::ink+p[3],2*(p[1]-p[0]));
        }
      }
      for(int row=0;row<w;row++){
        int v=((2*row+1)*119)/(2*w);
        for(int k=0;k<n;k++)tile[row*w+col+k]=block[k][v];
      }
    }
  }
  auto dst=(uint16_t*)screen.getBuffer();
  for(int row=max(first,y);row<min(limit,y+w);row++)
    memcpy(dst+240*row+x,tile+(row-y)*w,2*w);
}
