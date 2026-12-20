#pragma once
#include <stdint.h>
#include <math.h>
struct ShakeGate {
  static constexpr uint32_t sustainMs=60;
  uint32_t first=0,last=0;
  uint8_t hits=0;
  void clear(){hits=0;}
  bool update(uint32_t now,float g){
    // Allow two near-gravity readings while the hand reverses direction.
    if(hits && now-last>36)clear();
    if(!hits){
      if(g>1.85f){first=last=now;hits=1;}
      return false;
    }
    if(fabsf(g-1.f)<=.35f || now-last<10)return false;
    last=now;
    ++hits;
    if(hits<4 || now-first<sustainMs)return false;
    clear();
    return true;
  }
};
