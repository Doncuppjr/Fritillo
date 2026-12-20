#pragma once
#include "ending.h"
#include "network.h"
#include "mic_filter.h"
int twelveID=0,twentyID=0;
bool checkEnding[100]={};
#ifdef TUMBLE_AUDIO_TEST
int rawID=0;float ending=0;bool oldPrompt=false;
#endif
extern "C" {
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include "model_path.h"
#include "flite_g2p.h"
}
struct Option { int count,sides,keep; };
Option options[100];
int phrases=0,loaded=0;
bool ambiguous=false;
static float mnConfidence=0;
const esp_mn_iface_t* mn=nullptr;
model_iface_data_t* net=nullptr;
constexpr int capacity=48000;
int16_t* pcm=nullptr;
void addPhrase(String text,int n,int d,int keep=0){
  int id=++phrases;
  options[id]={n,d,keep};
  if(text=="one dee twelve")twelveID=id;
  if(text=="one dee twenty")twentyID=id;
  checkEnding[id]=(text=="one dee twelve"||text=="dee twelve"||
                   text=="one dee twenty"||text=="dee twenty");

  if(!net)return;
  char* ph=flite_g2p(text.c_str(),1);
  if(!ph)return;
  if(esp_mn_commands_phoneme_add(id,text.c_str(),ph)==ESP_OK){
    loaded++;
  }
  free(ph);
}
void initFallback(){
  auto models=esp_srmodel_init("model");
  if(!models||!esp_srmodel_filter(models,"fst",nullptr))return;
  char* name=esp_srmodel_filter(models,ESP_MN_PREFIX,ESP_MN_ENGLISH);
  if(!name || !(mn=esp_mn_handle_from_name(name)))return;

  if(!pcm || !(net=mn->create(name,5000)))return;
  esp_mn_commands_alloc(const_cast<esp_mn_iface_t*>(mn),net);
}
bool v3Ready(){return pcm&&phrases==75;}
void initSpeech(){
  pcm=(int16_t*)ps_calloc(capacity+20000,sizeof(int16_t));
  if(!pcm)return;
  initFallback();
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
  if(!net)return;
  auto errors=esp_mn_commands_update();
  if(errors)loaded-=errors->num;
}
int originalVoice(int samples){
  mnConfidence=0;
  ambiguous=false;
#ifdef TUMBLE_AUDIO_TEST
  rawID=0;ending=0;oldPrompt=false;
#endif
  if(!net||samples<2400)return 0;
  while(samples>2400&&abs(int(pcm[samples-1]))<70)samples--;
  mn->clean(net);mn->set_det_threshold(net,0.115f);
  memmove(pcm+3200,pcm,samples*2);memset(pcm,0,6400);samples+=3200;
  int frame=mn->get_samp_chunksize(net);
  int peak=0;
  for(int i=0;i<samples;i++)peak=max(peak,abs(int(pcm[i])));
  Serial.printf("samples=%d peak=%d frame=%d\n",samples,peak,frame);
  if(peak<150||frame<=0||frame>2048)return 0;
  int gain=min(12,24000/peak);
  if(gain>1)for(int i=0;i<samples;i++)pcm[i]*=gain;
  memset(pcm+samples,0,16600*sizeof(int16_t));
  for(int j=0;j<samples+14400;j+=frame){
    if(mn->detect(net,pcm+j)==ESP_MN_STATE_DETECTED){
      auto r=mn->get_results(net);
      if(r&&r->num){
        Serial.printf("id=%d confidence=%.3f\n",int(r->command_id[0]),r->prob[0]);
        int id=r->command_id[0];
        if(id<=0||id>phrases)return 0;
        mnConfidence=r->prob[0];
        // Short D12 and D20 phrases share a prefix. Do not commit a weak match.
        ambiguous=id!=phrases && options[id].sides==12 && r->prob[0]<0.23f;
#ifdef TUMBLE_AUDIO_TEST
        rawID=id;oldPrompt=ambiguous;
#else
        float ending=0;
#endif
        if(checkEnding[id] && twelveID && twentyID){
          ending=endingScore(pcm+3200,samples-3200);
          ambiguous=fabsf(ending)<0.28f;
          if(!ambiguous)return ending>0?twentyID:twelveID;
        }
        return id;
      }
    }
    if(j%(frame*10)==0)delay(1);
  }
  return 0;
}






static bool needsCheck=false;
static int choiceCount=0,otherCountID=0;
bool sameDice(int i,int j){
  return i&&j&&options[i].count==options[j].count&&options[i].sides==options[j].sides&&options[i].keep==options[j].keep;
}
bool similarEnding(int id){
  auto o=options[id];
  return !o.keep&&(o.sides==10||o.sides==12||o.sides==20);
}
int decide(int id,int alt,float gap,float top){
  needsCheck=false;choiceCount=0;otherCountID=0;
  bool sure=gap>=7 && top>=12;
  if(sameDice(id,alt)&&!ambiguous)return id;
  // A synthetic classifier can get the whole prefix wrong on live speech.
  // Keep MultiNet's count on weak predictions, and ask about similar endings.
  int pick=alt&&!sure?alt:id;
  if(!alt&&!sure&&gap<2)return 0;
  if(!alt&&sure)return id;
  needsCheck=true;
  if(alt&&options[id].sides==options[alt].sides&&options[id].count!=options[alt].count
     &&!options[id].keep&&!options[alt].keep)otherCountID=pick==alt?id:alt;
  else if(similarEnding(pick))choiceCount=options[pick].count;
  return pick;
}
int decodeVoice(int samples){
  ambiguous=false;needsCheck=false;choiceCount=0;otherCountID=0;
  mnConfidence=0;
  uint32_t start=millis();
  samples=micFilter::clean(pcm,samples);
  auto st=micFilter::stats;
  Serial.printf("filter ms=%u kept=%d span=%d floor=%d edge=%d denoise=%d\n",unsigned(millis()-start),samples,st.duration,st.floorRms,st.impulses,st.denoised);
  if(!samples||!v3Ready()||!diceNet::extract(pcm,samples))return 0;
  uint32_t netStart=micros();
  int id=diceNet::infer();
  Serial.printf("V3 us=%u reject=%d\n",unsigned(micros()-netStart),id==0);
  if(!id)return 0;
  Serial.printf("guess %d margin %.2f duration %d\n",id,diceNet::gap,diceNet::lastDuration);
  if(diceNet::gap>=5.f && diceNet::top>=12.f){
    Serial.printf("route V3 final %d ask 0\n",id);
    return id;
  }
  if(!net||loaded!=75){
    int pick=decide(id,0,diceNet::gap,diceNet::top);
    Serial.printf("route unavailable final %d ask %d\n",pick,needsCheck);
    return pick;
  }
  uint32_t fallbackStart=micros();
  int alt=originalVoice(samples);
  int answer=decide(id,alt,diceNet::gap,diceNet::top);
  Serial.printf("decision %d alternate %d confirm %d choices %d other %d\n",answer,alt,needsCheck,choiceCount,otherCountID);
  Serial.printf("route fallback final %d ask %d mn=%.4f fallback_us=%u\n",answer,needsCheck,mnConfidence,unsigned(micros()-fallbackStart));
  return answer;
}




