#pragma once
#include <stdint.h>

struct Tumble {
  // Each transition owns an incoming edge until the next flat face.
  uint32_t state;
  uint8_t edge[14];
  uint8_t after(uint8_t previous){
    state=1664525u*state+1013904223u;
    return (previous+1+((uint64_t(state)*3)>>32))&3;
  }
  void advance(int j,int turns){
    edge[j]=after(edge[(j+turns-1)%turns]);
  }
  float bias, drift, beat[14];
  void start(uint32_t seed,bool logo){
    state=seed;
    // The unrolled F is upright in the vertical atlas.
    edge[0]=(seed>>16)&(logo?1:3);
    for(int j=1;j<14;j++)edge[j]=after(edge[j-1]);
    bias=(int((seed>>1)&255)-127.5f)*.0026f;
    drift=6+((seed>>9)&7);
    if(seed&4096)drift=-drift;
    for(float& b:beat){
      seed=1664525u*seed+1013904223u;
      b=(int(seed>>24)-127.5f)*.0048f;
    }
  }
  // Both curves are monotone, with fixed endpoints. During a shake
  // every face boundary still coincides with the logical tumble tick.
  float pose(float spin,float phase,bool shake,int turns) const {
    float q=shake?phase:turns*(spin+bias*spin*(1-spin));
    if(q<=0)return 0;
    if(q>=turns)return turns;
    int j=int(q);
    float f=q-j;
    return q+beat[j]*f*(1-f);
  }
  // Only single dice have lateral space. Return to center on each flat face.
  int sway(float q) const {
    float f=q-int(q);
    return int((int(q)&1?-drift:drift)*4*f*(1-f));
  }
};
