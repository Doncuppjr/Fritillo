#pragma once
#include "gate_weights.h"
// State j can stay at word j or advance by one. No skipped or reordered words.
// Keep evidence on the winning path so no backtracking buffer is needed.
static float evidence;
static int matched;
static bool ordered;
static bool validPhrase(int id,float rejectLead){
  const auto* tokens=phrases51[id-1];
  int n=0;
  while(n<4 && tokens[n]!=255)++n;
  if(!n)return false;
  struct State { float sum; unsigned hits,seen; };
  State path51[4]={};
  for(int j=1;j<4;j++)path51[j].sum=-1.e6f;
  for(int t=0;t<16;t++){
    float logits[46];
    dense(a+t*80,80,46,gw0,gs0,gw1,gs1,logits,false);
    float peak=logits[0];
    for(int j=1;j<46;j++)if(logits[j]>peak)peak=logits[j];
    for(int j=n-1;j>=0;j--){
      auto &s=path51[j];
      if(t&&j&&path51[j-1].sum>s.sum)s=path51[j-1];
      float q=logits[tokens[j]];
      s.sum+=q;
      s.hits+=(peak-q<=1.25f);
      if(peak-q<=2.5f)s.seen|=1u<<j;
    }
  }
  matched=path51[n-1].hits;
  ordered=path51[n-1].seen==((1u<<n)-1);
  float intermediate[16],validity;
  dense(hidden,256,16,gw2,gs2,gw3,gs3,intermediate,true);
  dense(intermediate,16,1,gw4,gs4,gw5,gs5,&validity,false);
  evidence=rejectLead+.4f*validity+3.f*matched/16.f+.12f*gap-(ordered?0.f:2.f);
  return evidence>=1.f;
}
