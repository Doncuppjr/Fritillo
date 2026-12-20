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
static void plain(const char* str,int cx,int cy,int level,int maxWidth,int maxHeight,uint16_t ink,bool die=false){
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
    // The small Manrope atlas has no apostrophe. Borrow its space advance.
    if(*s==39){
      int top=cy+get('A',level).y;
      screen.fillRect(left,top,2,3,ink);
      screen.drawPixel(left,top+3,ink);
    }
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
// Explicit [A] and [B] tokens keep the article in "LOSE A DIE" plain.
static bool button(const char* p){
  return p[0]=='['&&(p[1]=='A'||p[1]=='B')&&p[2]==']';
}
static void draw(const char* str,int cx,int cy,int level,int maxWidth,int maxHeight,uint16_t ink,bool die=false){
  if(!strchr(str,'[')){
    plain(str,cx,cy,level,maxWidth,maxHeight,ink,die);
    return;
  }
  // Measure and paint with the same advances. The border is outside the cap height.
  int width,side;
  for(;;--level){
    int h=get('A',level).h;
    side=h+(h<10?5:8);
    width=0;
    for(auto s=str;*s;){
      if(button(s)){width+=side;s+=3;}
      else width+=get(*s++,level).advance;
    }
    if(!level||(width<=maxWidth&&h<=maxHeight))break;
  }
  int x=cx-width/2;
  for(auto s=str;*s;){
    if(button(s)){
      int y=cy-side/2;
      bool front=s[1]=='A';
      uint16_t rim=front?0x8e7f:0xb5d7;
      uint16_t face=front?0x039d:0x39e8;
      screen.fillRoundRect(x,y,side,side,side/3,face);
      screen.drawRoundRect(x,y,side,side,side/3,rim);
      char key[]={s[1],0};
      plain(key,x+side/2,cy,level,side-3,side-3,0xffff,true);
      x+=side;s+=3;
    }else{
      char letter[]={*s++,0};
      int w=get(letter[0],level).advance;
      plain(letter,x+w/2,cy,level,w,64,ink,true);
      x+=w;
    }
  }
}
}
void label(const char* t,int x,int y,int size,uint16_t color){
  int width=x==46?88:x==194?90:size>=4?85:228;
  int level=size==1?1:size==2?4:size==3?8:11;
  typeface::draw(t,x,y,level,width,size==1?12:size==2?17:size==3?26:46,color,true);
}
