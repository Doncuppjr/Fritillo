#pragma once
#include <BLE.h>
#include <Preferences.h>
#include <psa/crypto.h>
#include <esp_random.h>
namespace linkMic {
static BLEStream radio;
static bool active=false,armed=false,online=false;
static uint32_t activity=0,armTime=0,bytes=0;
static uint8_t* raw=nullptr;
static psa_key_id_t key;
static uint8_t challenge[12],block[2080],reply[2120];
static constexpr int rate=16000,limit=rate*30;
static void show(const char* state,const char* hint){
  screen.fillScreen(bg);
  label("FRITILLO   BLE",120,18,2,0x6759);
  label(state,120,57,3,yellow);
  label(hint,120,96,2,0xffff);
  label("B   RETURN TO DICE",120,122,1,0x9cf3);
  screen.pushSprite(0,0);
}
static void status(){
  show(armed?"ARMED":bytes?"BUFFERED":online?"CONNECTED":"WIRELESS",armed?"A  DISARM":"A  ARM MIC");
}
static bool requested(){
  Preferences p;if(!p.begin("tumble",true))return false;
  bool on=p.getBool("wireless",false);p.end();return on;
}
static void remember(bool enabled){
  Preferences p;if(!p.begin("tumble",false))return;
  if(p.getBool("wireless",false)!=enabled)p.putBool("wireless",enabled);
  p.end();
}
static void leave(){
  remember(false);
  if(raw)memset(raw,0,limit*2);
  ESP.restart();
}
static void begin(uint8_t* secret){
  if(active)return;
  auto attr=psa_key_attributes_init();
  psa_set_key_type(&attr,PSA_KEY_TYPE_AES);
  psa_set_key_bits(&attr,256);
  psa_set_key_usage_flags(&attr,PSA_KEY_USAGE_ENCRYPT|PSA_KEY_USAGE_DECRYPT);
  psa_set_key_algorithm(&attr,PSA_ALG_GCM);
  bool ok=psa_crypto_init()==PSA_SUCCESS&&psa_import_key(&attr,secret,32,&key)==PSA_SUCCESS;
  memset(secret,0,32);
  raw=(uint8_t*)ps_malloc(limit*2);
  if(!ok||!raw||!radio.begin("Fritillo-B0")){
    Serial.printf("BLE failed crypto=%d heap=%u\\n",ok,unsigned(ESP.getFreeHeap()));
    banner("BLE ERROR","RESTARTING");delay(2000);leave();return;
  }
  M5.Speaker.end();
  remember(true);active=true;activity=millis();esp_fill_random(challenge,12);
  Serial.println("WIRELESS READY");status();
}
static bool provision(){
  uint8_t secret[32];
  if(Serial.readBytes((char*)secret,32)!=32)return false;
  Preferences p;
  if(!p.begin("tumble",false)||p.putBytes("mic",secret,32)!=32)return false;
  p.end();begin(secret);return active;
}
static bool resume(){
  Preferences p;uint8_t secret[32];
  if(!p.begin("tumble",true))return false;
  bool found=p.getBytes("mic",secret,32)==32;p.end();
  if(found)begin(secret);return active;
}
static bool sendBytes(uint8_t* data,int n){
  uint32_t start=millis();
  while(n>0&&millis()-start<1500&&radio.peerCount()){
    int count=n>180?180:n;
    int done=radio.write(data,count);
    n-=done;data+=done;delay(done?2:8);
  }
  return n==0;
}
static void capture(int seconds){
  armed=false;bytes=0;
  show("RECORDING","B  CANCEL");
  int16_t* samples=(int16_t*)raw;
  bool ok=M5.Mic.begin();
  uint32_t start=millis();
  int used=0;
  while(ok&&used<seconds*rate){
    int n=min(1024,seconds*rate-used);
    ok=M5.Mic.record(samples+used,n,rate,false);
    if(ok)used+=n;
    M5.update();
    if(M5.BtnB.isPressed()||millis()-start>seconds*1000+2000)ok=false;
  }
  while(ok&&M5.Mic.isRecording()&&millis()-start<seconds*1000+2000)delay(2);
  ok=ok&&!M5.Mic.isRecording();
  M5.Mic.end();bytes=ok?used*2:0;
  if(!ok)memset(raw,0,limit*2);
  activity=millis();status();
}
static void request(){
  int c=radio.read();
  if(c=='?'){esp_fill_random(challenge,12);sendBytes(challenge,12);return;}
  if(c!='!')return;
  uint8_t crypt[21],cmd[5];size_t len=0;
  radio.setTimeout(300);
  if(radio.readBytes((char*)crypt,21)!=21)return;
  if(psa_aead_decrypt(key,PSA_ALG_GCM,challenge,12,(const uint8_t*)"cmd",3,crypt,21,cmd,5,&len)!=PSA_SUCCESS||len!=5)return;
  esp_fill_random(challenge,12);activity=millis();
  uint32_t arg;memcpy(&arg,cmd+1,4);
  int extra=0;uint8_t rc=0;
  switch(cmd[0]){
    case 'S':break;
    case 'T':
      if(armed||bytes||arg>limit*2){rc=1;break;}
      for(unsigned i=0;i<arg;i++)raw[i]=uint8_t(i*37+11);
      bytes=arg;status();break;
    case 'R':
      if(!armed||arg<1||arg>30){rc=2;break;}
      capture(arg);if(!bytes)rc=3;break;
    case 'D':
      if(arg>=bytes){rc=4;break;}
      extra=min((uint32_t)2048,bytes-arg);memcpy(block+12,raw+arg,extra);break;
    case 'X':armed=false;bytes=0;memset(raw,0,limit*2);status();break;
    default:rc=5;
  }
  block[0]=rc;block[1]=armed;block[2]=cmd[0];block[3]=0;
  memcpy(block+4,&bytes,4);memcpy(block+8,&arg,4);
  esp_fill_random(reply+2,12);
  if(psa_aead_encrypt(key,PSA_ALG_GCM,reply+2,12,(const uint8_t*)"reply",5,block,12+extra,reply+14,sizeof(reply)-14,&len)==PSA_SUCCESS){
    reply[0]=len&255;reply[1]=len>>8;sendBytes(reply,14+len);
  }
  memset(block,0,sizeof block);
}
static void tick(int c){
  if(c=='?')Serial.printf("BLE peers=%d battery=%d mV=%d armed=%d heap=%u\n",int(radio.peerCount()),int(M5.Power.getBatteryLevel()),int(M5.Power.getBatteryVoltage()),armed,unsigned(ESP.getFreeHeap()));
  if(M5.BtnB.wasPressed()||c=='Q'||millis()-activity>1800000){leave();return;}
  if(M5.BtnA.wasPressed()&&millis()>1500){
    armed=!armed;armTime=activity=millis();status();
  }
  if(armed&&millis()-armTime>120000){armed=false;status();}
  if(online!=(radio.peerCount()>0)){online=!online;status();}
  if(radio.available())request();
  delay(2);
}
}

