#pragma once
#include "plain_felt.h"
// Static prompts only. Leave the rolling renderer and DMA tile buffers alone.
namespace prompt {
static void felt(){
  auto dst=static_cast<uint16_t*>(screen.getBuffer());
  table::drawCloth(dst,0);
  for(int i=0;i<24;i++)memcpy(dst+240*(i+7)+29,unbranded[i],204);
}
static void rule(int y){
  screen.fillRect(65,y,46,1,0x7d0f);
  screen.fillRect(129,y,46,1,0x7d0f);
  for(int j=-3;j<=3;j++)screen.fillRect(117+abs(j),y+j,7-2*abs(j),1,yellow);
}
static void bumps(bool one){
  for(int x=110;x<=130;x+=20){
    screen.fillCircle(x,71,5,one&&x==110?yellow:bg);
    screen.drawCircle(x,71,5,yellow);
  }
}
}
