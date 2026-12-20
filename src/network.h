#pragma once
#include "features.h"
namespace diceNet {
#include "parameters.h"
static float gap,top,score[203];
static float a[16*80],tmp[16*80],hidden[256];
static void dense(const float *x,int n,int m,const int8_t *w,float scale,
                  const int8_t *b,float bs,float *out,bool relu,bool residual=false){
  for(int j=0;j<m;j++)out[j]=b[j]*bs+(residual?out[j]:0.f);
  for(int i=0;i<n;i++)if(x[i]!=0){
    float s=x[i]*scale;
    for(int j=0;j<m;j++)out[j]+=s*w[i*m+j];
  }
  if(relu)for(int j=0;j<m;j++)if(out[j]<0)out[j]=0;
}
static void block(const int8_t *dw,float ds,const int8_t *w,float ws,const int8_t *b,float bs){
  for(int i=0;i<1280;i++){
    int j=i%80;
    float v=a[i]*dw[80+j];
    if(i>=80)v+=a[i-80]*dw[j];
    if(i<1200)v+=a[i+80]*dw[160+j];
    tmp[i]=v*ds;
  }
  for(int t=0;t<16;t++)dense(tmp+t*80,80,80,w,ws,b,bs,a+t*80,true,true);
}
#include "coverage.h"
static int slotWinner(int start,int n,float& margin){
  int best=0;float second=-1.e20f;
  for(int i=1;i<n;i++){
    float value=score[start+i];
    if(value>score[start+best]){second=score[start+best];best=i;}
    else if(value>second)second=value;
  }
  margin=score[start+best]-second;
  return best;
}
// 1..142 stable legacy IDs, 143..167 new intents, zero for retry.
int infer(){
  gap=top=0;
  bool active=false;
  for(int i=0;i<2560;i++)if(input[i]){active=true;break;}
  if(!active)return 0;
  float means[40]={};
  for(int i=0;i<2560;i++)means[i%40]+=(int(input[i])-140)*(.60f/64);
  for(int t=0;t<16;t++){
    for(int k=0;k<6;k++){
      int frame=4*t+k-1;
      if(frame<0)frame=0;
      if(frame>63)frame=63;
      for(int j=0;j<40;j++)tmp[40*k+j]=(int(input[40*frame+j])-140-means[j])/55.f;
    }
    dense(tmp,240,80,param0,scale0,param1,scale1,a+t*80,true);
  }
  block(param2,scale2,param3,scale3,param4,scale4);
  block(param5,scale5,param6,scale6,param7,scale7);
  block(param8,scale8,param9,scale9,param10,scale10);
  for(int i=0;i<640;i++){
    int j=(i/80)*160+i%80;
    tmp[i]=.5f*(a[j]+a[j+80]);
  }
  dense(tmp,640,256,param11,scale11,param12,scale12,hidden,true);
  dense(hidden,256,203,param13,scale13,param14,scale14,score,false);
  float cm,sm;
  int cat=slotWinner(171,9,cm),sub=slotWinner(180,23,sm);
  if(cat<4||sub<22){
    if(cm<SLOT_MIN||sm<SLOT_MIN||cat>=4||sub>=22)return 0;
    return intentMap[cat*22+sub];
  }
  if(REJECT_MIN>0 && cat==8 && cm>REJECT_MIN)return 0;
  top=-1.e6f;float second=top,bestPhrase=top;int id=0;
  for(int j=0;j<142;j++){
    if(score[j]>bestPhrase)bestPhrase=score[j];
    float v=score[j]+W_COUNT*score[143+slots[3*j]]+W_FACE*score[154+slots[3*j+1]]+W_FORM*score[166+slots[3*j+2]];
    score[j]=v;
    if(v>top){second=top;top=v;id=j+1;}
    else if(v>second)second=v;
  }
  gap=top-second;
  float lead=bestPhrase-score[142];
  if(gap<MIN_GAP)return 0;
  if(lead>0){
    validPhrase(id,lead);
    if(evidence>=EVIDENCE_MIN)return id;
  }
  return 0;
}
// Only playable commands can reach the table. IDs 143â€“167 are research only.
static int command(int id,bool bluff){
  if(!bluff)return id>0&&id<=81?id:0;
  if(id==80)return 62;
  if(id==77)return 63;
  return id>=82&&id<=142?id-81:0;
}
}
