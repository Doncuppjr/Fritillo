#pragma once
#include "weights.h"
// 24 lag correlations in four 60 ms regions aligned to the last voiced frame.
// Use only after MultiNet has proposed the D12/D20 command family.
float endingScore(const int16_t* x,int n){
  auto power=[&](int at){
    float sum=0;
    for(int k=at;k<at+320;++k)sum+=float(x[k])*x[k];
    return sum;
  };
  float peak=0;
  int end=(n-320)/160;
  for(int t=0;t<=end;t++)peak=max(peak,power(160*t));
  while(end>=23 && power(end*160)<=peak*.012f)--end;
  if(end<23||peak<1)return 0;
  float score=intercept;
  for(int t=0;t<24;t++){
    int at=(end-23+t)*160;
    float z[311];
    for(int j=0;j<311;j++)z[j]=x[at+j+1]-.95f*x[at+j];
    float scale=1;
    for(int lag=0;lag<=24;lag++){
      float v=0;
      for(int j=0;j<287;j++)v+=z[j]*z[j+lag];
      if(!lag)scale=1.f/(6*(v+1));
      else score+=weights[t/6*24+lag-1]*v*scale;
    }
  }
  return score;
}
