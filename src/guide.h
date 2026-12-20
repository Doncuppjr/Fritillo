#pragma once
// Optional enrollment build only. No transmission during normal play.
namespace guide {
const int order[]={20,10,12, 12,20,10, 10,12,20, 20,12,10, 12,10,20};
int indexNow=-1;
uint32_t touched=0;
bool locked=false;
void show(bool recording=false){
  screen.fillScreen(bg);
  String line="TRAINING   "+String(indexNow+1)+"/15";
  label(line.c_str(),120,15,2,0x6759);
  int d=order[indexNow];
  label(d==20?"TWO D TWENTY":d==10?"TWO D TEN":"TWO D TWELVE",120,55,3,yellow);
  label(recording?"LISTENING":"HOLD B TO SPEAK",120,94,2,recording?0xfcb0:0xffff);
  if(!recording)label("A TO CANCEL",120,119,1,0x9cf3);
  screen.pushSprite(0,0);
}
void stop(bool done){
  indexNow=-1;armed=false;quiet=millis();
  banner(done?"ALL DONE":"CANCELLED","MIC OFF");
  Serial.println(done?"COMPLETE":"CANCELLED");
}
void submit(int used){
  banner("MIC OFF","CHECKING");
  int16_t *work=(int16_t*)ps_malloc(used*2);
  int kept=0;
  if(work&&used>0&&used<47500){
    memcpy(work,pcm,used*2);
    kept=micFilter::clean(work,used);
    if(kept&&(!diceNet::extract(work,kept)||diceNet::lastDuration<380))kept=0;
    memset(work,0,used*2);
  }
  free(work);
  bool accepted=false;
  if(kept){
    uint8_t* raw=(uint8_t*)pcm;
    uint32_t hash=2166136261u;
    for(int i=0;i<used*2;i++)hash=(hash^raw[i])*16777619u;
    Serial.printf("CLIP %d %d %d %u %d\n",indexNow,order[indexNow],used*2,unsigned(hash),diceNet::lastDuration);
    for(int i=0;i<used*2;i+=256){
      if(Serial.write(raw+i,256)!=256)break;
      delay(1);
    }
    Serial.flush();
    uint32_t wait=millis();
    while(!Serial.available()&&millis()-wait<4000)delay(2);
    accepted=Serial.read()=='+';
  }
  memset(pcm,0,(capacity+20000)*sizeof(int16_t));
  if(accepted){indexNow++;sound(1000,70);}
  else{Serial.printf("RETRY %d %d\n",indexNow,used);banner("RETRY","SAY WHOLE PHRASE");delay(900);}
  if(indexNow==15)stop(true);
  else{show();Serial.printf("PROMPT %d %d\n",indexNow,order[indexNow]);}
  touched=millis();
}
}
