#pragma once
#include "manrope.h"
namespace typeface {
static const Glyph& get(char c,int level){
  auto p=strchr(chars,c);
  return glyphs[level*(sizeof(chars)-1)+(p?p-chars:0)];
}
static uint16_t mix(uint16_t a,uint16_t b,int t){
  int r=((a>>11)*(15-t)+(b>>11)*t+7)/15;
  int g=(((a>>5)&63)*(15-t)+((b>>5)&63)*t+7)/15;
  int blue=((a&31)*(15-t)+(b&31)*t+7)/15;
  return (r<<11)|(g<<5)|blue;
}
static void draw(const char* str,int cx,int cy,int level,int maxWidth,int maxHeight,uint16_t ink,bool die=false){
  int w,tracking;
  for(;;level--){
    tracking=!die && level<=5?1:0;
    w=-tracking;int h=0;
    for(auto s=str;*s;s++){
      auto& g=get(*s,level);
      w+=g.advance+tracking;
      if(g.h>h)h=g.h;
    }
    if(!level||(w<=maxWidth&&h<=maxHeight))break;
  }
  int left=cx-w/2;
  for(auto s=str;*s;s++){
    auto& g=get(*s,level);
    auto data=bitmap+g.offset;
    for(int y=0;y<g.h;y++){
      int py=cy+g.y+y;
      if(unsigned(py)>=135)continue;
      for(int x=0;x<g.w;x++){
        int pos=y*g.w+x;
        int alpha=(pos&1)?data[pos/2]&15:data[pos/2]>>4;
        int px=left+g.x+x;
        if(!alpha||unsigned(px)>=240)continue;
        screen.drawPixel(px,py,alpha==15?ink:mix(die?screen.readPixel(px,py):bg,ink,alpha));
      }
    }
    left+=g.advance+tracking;
  }
}
}
void label(const char* t,int x,int y,int size,uint16_t color){
  int width=x==46?88:x==194?90:size>=4?85:228;
  int level=size==1?1:size==2?4:size==3?8:11;
  typeface::draw(t,x,y,level,width,size==1?12:size==2?17:size==3?26:46,color);
}
