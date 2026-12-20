#pragma once
#include "network.h"
#include "mic_filter.h"
struct Option { int count,sides,keep; };
Option options[100];
constexpr int pairCmd=76,leaveCmd=77;
int phrases=0,loaded=0;
constexpr int capacity=48000;
int16_t* pcm=nullptr;
void addPhrase(const String&,int n,int d,int keep=0){
  int id=++phrases;
  options[id]={n,d,keep};
}
bool bluffVoice=false;
bool voiceReady(){return pcm&&phrases==(bluffVoice?63:81);}
void setVocabulary(bool);
void initSpeech(){
  pcm=(int16_t*)ps_calloc(capacity,sizeof(int16_t));
  if(!pcm)return;
  setVocabulary(false);
}
void setVocabulary(bool bluff){
  bluffVoice=bluff;
  phrases=loaded=0;
  if(bluff){
    const char* qty[]={"one","two","three","four","five","six","seven","eight","nine","ten"};
    const char* face[]={"one","two","three","four","five","six","ones","twos","threes","fours","fives","sixes"};
    for(int q=0;q<10;q++)for(int f=0;f<6;f++)
      addPhrase(String(qty[q])+" "+face[f+(q?6:0)],q+1,f+1);
    addPhrase("challenge",0,0);addPhrase("free roll",0,0);addPhrase("leave table",0,0);
  }else{
  const char* nums[]={"","one","two","three","four","five","six","seven","eight"};
  const char* words[]={"four","six","eight","ten","twelve","twenty","one hundred"};
  int ds[]={4,6,8,10,12,20,100};
  for(int n=1;n<=8;n++){
    if(n>1)addPhrase(String(nums[n])+" dice",n,6);
    for(int i=0;i<7;i++){
      if(ds[i]==100&&n>1)continue;
      addPhrase(String(nums[n])+" dee "+words[i],n,ds[i]);
      if(n==1)addPhrase(String("dee ")+words[i],1,ds[i]);
    }
  }
  addPhrase("single die",1,6);addPhrase("yahtzee",5,6);addPhrase("farkle",6,6);
  addPhrase("percentile",1,100);addPhrase("advantage",2,20,1);
  addPhrase("disadvantage",2,20,-1);addPhrase("fireball",8,6);
  addPhrase("twenty sided die",1,20);addPhrase("five dice game",5,6);
  addPhrase("yacht see",5,6);
  addPhrase("dragon",1,20);addPhrase("dozen",1,12);
  addPhrase("pair up",0,0);addPhrase("leave table",0,0);
  addPhrase("high roll",0,0);addPhrase("seven eleven",0,0);addPhrase("free roll",0,0);
  addPhrase("liars dice",0,0);
  }
  loaded=phrases;
  Serial.printf("speech bluff=%d loaded=%d\n",bluff,loaded);
}

static bool needsCheck=false;
int decodeVoice(int samples){
  needsCheck=false;
  diceNet::gap=diceNet::top=0;
  if(!voiceReady()||samples<=0||samples>capacity)return 0;
  uint32_t start=millis();
  samples=micFilter::clean(pcm,samples);
  auto st=micFilter::stats;
  Serial.printf("filter ms=%u kept=%d span=%d floor=%d edge=%d denoise=%d\n",unsigned(millis()-start),samples,st.duration,st.floorRms,st.impulses,st.denoised);

  if(!samples||!diceNet::extract(pcm,samples))return 0;
  uint32_t netStart=micros();
  int raw=diceNet::infer();
  int id=diceNet::command(raw,bluffVoice);
  // A low-margin dice choice needs approval. Bids already have a preview.
  needsCheck=!bluffVoice && id>0 && id<pairCmd && diceNet::gap<3.f;
  Serial.printf("V6.1 us=%u raw=%d id=%d gap=%.2f check=%d\n",
                unsigned(micros()-netStart),raw,id,diceNet::gap,needsCheck);
  return id;
}
