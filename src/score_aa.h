#pragma once
#include "aa.h"
namespace aa {
// Native-size score tiles. Polyhedra store light and edge coverage;
// cubes store separate face and inset pip layers shared by all themes.
static uint8_t *tiles;
static void init(){
  auto decoder=(tinfl_decompressor*)malloc(sizeof(tinfl_decompressor));
  if(!decoder)return;
  tiles=(uint8_t*)ps_malloc(bytes);
  size_t in=sizeof packed,out=bytes;
  tinfl_init(decoder);
  if(!tiles||tinfl_decompress(decoder,packed,&in,tiles,tiles,&out,TINFL_FLAG_PARSE_ZLIB_HEADER|TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF)!=TINFL_STATUS_DONE||out!=bytes){
    free(tiles);tiles=nullptr;
  }
  free(decoder);
}
constexpr int stride=62*62+45*45+35*35;
static int offset(int w){return w==62?0:w==45?62*62:62*62+45*45;}
static bool available(int w){
  return tiles&&layout>=.995f&&!fresh&&(w==62||w==45||w==35);
}
static inline void blend(uint16_t& pixel,uint16_t color,int a){
  if(a==15)pixel=__builtin_bswap16(color);
  else if(a)pixel=__builtin_bswap16(typeface::mix(__builtin_bswap16(pixel),color,a));
}
static void face(int shape,int x,int y,int w,const uint16_t* palette,int first,int limit){
  auto tile=(const uint16_t*)tiles+shape*stride+offset(w);
  for(int row=max(first,y);row<min(limit,y+w);row++){
    auto dst=(uint16_t*)screen.getBuffer()+row*240+x;
    auto src=tile+(row-y)*w;
    for(int j=0;j<w;j++){
      unsigned value=src[j];
      if(value)blend(dst[j],__builtin_bswap16(palette[value&63]),value>>6);
    }
  }
}
static void cube(int i,int x,int y,int w,int n,int first,int limit){
  const int layers[]={bone?2:i%2,n+2};
  for(int layer:layers){
    auto src=tiles+cubeOffset+3*(layer*stride+offset(w));
    auto alpha=src+2*w*w;
    for(int row=max(first,y);row<min(limit,y+w);row++){
      auto dst=(uint16_t*)screen.getBuffer()+row*240+x;
      int pos=(row-y)*w;
      for(int j=0;j<w;j++,pos++){
        if(alpha[pos])blend(dst[j],src[pos*2]|(src[pos*2+1]<<8),alpha[pos]);
      }
    }
  }
}
}
