#define TUMBLE_ENROLL


#include <M5Unified.h>
#include "voice.h"
M5Canvas screen(&M5.Display);
constexpr uint16_t bg=0x10c6, yellow=0xfe6a;
int dice[8]={5,3},countDice=2,seq[8][15];
bool muted=false, rolling=false, armed=true;
float layout=0, from=0, gravity=0;
uint32_t startMs=0, quiet=0, lastFrame=0, lastSample=0;
int lastTick=-1, notes=0,rolls=0;
void sound(int hz,int ms){
  if(!muted && M5.Speaker.tone(hz,ms)) notes++;
}
int sides=6,keep=0;
String modeName(){
  if(keep)return keep>0?"ADVANTAGE":"DISADVANTAGE";
  return String(countDice)+"D"+String(sides);
}
int total(){
  if(keep)return keep>0?max(dice[0],dice[1]):min(dice[0],dice[1]);
  int sum=0;for(int i=0;i<countDice;i++)sum+=dice[i];return sum;
}
bool crit(){return sides==20 && (keep?total()==20:countDice==1&&dice[0]==20);}
int randomDie(){
  uint32_t v;do{v=esp_random();}while(v>=UINT32_MAX-UINT32_MAX%sides);
  return 1+v%sides;
}
#include "typeface.h"
#include "brand.h"
#include "intro.h"
#include <Preferences.h>
bool bone=true, fresh=true;
bool frontDown=false;
uint32_t showReadyAt=0;
void theme(bool change){
  Preferences pref;
  if(pref.begin("fritillo",false)){
    if(change)bone=pref.putBool("bone",!bone)?!bone:bone;
    else bone=pref.getBool("bone",true);
    pref.end();
  }
}
unsigned shownFrames,peakUs,sumUs,late;
bool music;
void stats(){
  Serial.printf("theme=%s frames=%u avg_us=%u max_us=%u over20ms=%u audio=%d\n",bone?"Bone":"Jewel",shownFrames,sumUs/max(1u,shownFrames),peakUs,late,music);
}
bool playIntro(){
  auto pixels=(uint16_t*)screen.getBuffer();
  screen.drawPixel(0,0,0xf800);
  bool swapped=pixels[0]==0x00f8;
  auto frames=bone?intro::Bone:intro::Jewel;
  shownFrames=peakUs=sumUs=late=0;
  music=!muted&&M5.Speaker.playRaw(intro::audio,sizeof(intro::audio)/2,16000,false,1,0,true);
  uint32_t base=micros();
  for(unsigned i=0;i<sizeof(intro::Bone)/4;i++){
    auto start=micros();
    auto p=intro::words+frames[i];
    while(*p!=65535){
      auto dst=pixels+*p++;
      unsigned n=*p++;
      if(swapped)memcpy(dst,p,n*2);
      else for(unsigned j=0;j<n;j++)dst[j]=__builtin_bswap16(p[j]);
      p+=n;
    }
    screen.pushSprite(0,0);
    unsigned dt=micros()-start;
    peakUs=max(peakUs,dt);sumUs+=dt;shownFrames++;late+=dt>20000;
    M5.update();
    if(M5.BtnA.wasPressed()||M5.BtnB.wasPressed()){
      M5.Speaker.stop();stats();return true;
    }
    while(uint32_t(micros()-base)<(i+1)*20000)delay(1);
  }
  stats();return false;
}
static void art(const uint16_t* pixels,int width,int height,int x,int y){
  for(int j=0;j<height;j++){
    if(j+y<0||j+y>=135)continue;
    for(int i=0;i<width;i++)screen.drawPixel(x+i,y+j,pixels[j*width+i]);
  }
}
void face(int n,int i,int x,int y,int w,int h){
  if(h<1)return;
  if(sides!=6){
    int cy=y+h/2,cx=x+w/2;
    int pts=sides==4?3:sides==8?4:sides==12?5:6;
    int color=bone?0xff38:i%2?0xfcb0:0x6759;
    for(int j=0;j<pts;j++){
      float a=j*6.283185f/pts,b=(j+1)*6.283185f/pts;
      screen.fillTriangle(cx,cy,cx+sin(a)*w*.48f,cy-cos(a)*h*.48f,
        cx+sin(b)*w*.48f,cy-cos(b)*h*.48f,j%2?color:(bone?0xe650:i%2?0xfbaa:0x4df7));
    }
    if(h>=16){
      char value[5];snprintf(value,sizeof value,"%d",n);
      int width=pts==3?w*49/100:pts==4?w*52/100:w*67/100;
      typeface::draw(value,cx,cy+(pts==3?h/8:0),12,width,h*(pts==3?27:39)/100,bg,true);
    }
    return;
  }
  screen.fillRoundRect(x,y,w,h,min(h/2,w/8),bone?0xff38:i%2?0xfcb0:0x6759);
  if(!n){
    // Slanted F from the wordmark, scaled with the die.
    for(int row=0;row<h;row++){
      int t=row*100/h;
      if(t>=23&&t<77)screen.drawFastHLine(x+w*(31+(77-t)/6)/100,y+row,max(1,w*(t<36?41:t>=45&&t<57?33:15)/100),bg);
    }
    return;
  }
  const int masks[]={0,16,257,273,325,341,365};
  for(int j=0;j<9;j++) if(masks[n]&(1<<j))
    screen.fillEllipse(x+w*(13+18*(j%3))/62,y+h*(13+18*(j/3))/62,w*6/62,max(1,h*6/62),bg);
}
uint32_t motionAt,landAt,spinAt,brakeAt;
bool shaking=false,braking=false;
float phase[8],brakePhase[8];
#include "resin_draw.h"
#include "poly_draw.h"
bool classicTest=false;
unsigned pullN,pullPeak,pullLate;
unsigned spinN,spinUs,spinPeak,spinLate;
void render(float spin=-1){
  uint32_t began=micros();
  bool stream=!classicTest&&(sides==6||poly::atlas);
  poly::Die pieces[8];
  if(!stream)screen.fillScreen(bg);
  if(layout>0){
    int shift=roundf(30*(1-layout));
    auto dst=poly::canvas();
    int edge=roundf(135*max(0.f,1-layout*3));
    std::fill_n(dst,240*edge,__builtin_bswap16(bg));
    memcpy(dst+edge*240,table::cloth+240*edge,(135-edge)*480);
    typeface::draw(muted?"MUTE":modeName().c_str(),194,19-shift,3,88,16,0xffba,true);
    int cx=194+roundf((1-layout)*82);
    if(crit()||keep)typeface::draw(crit()?"NAT 20!":"KEEP",cx,48,2,82,14,0xffba,true);
  }
  // DMA reads each completed band while the CPU shades the next.
  if(stream)M5.Display.startWrite();
  int band=stream?15:135;
  for(int first=0;first<135;first+=band){
  auto stripe=(uint16_t*)screen.getBuffer()+240*first;
  if(stream&&layout==0)std::fill_n(stripe,240*band,__builtin_bswap16(bg));
  if(layout>0)poly::score(194+roundf((1-layout)*82),crit()||keep?90:78,total(),first,first+band);
  for(int i=0;i<countDice;i++){
    bool one=countDice==1;
    int w=roundf((one?135:119)*(1-layout)+62*layout);
    int x=roundf((one?52:121*i)*(1-layout)+(one?49:13+72*i)*layout);
    int y=roundf((one?0:8)*(1-layout)+47*layout);
    if(countDice>2){
      int cols=(countDice+1)/2;
      int cell=roundf(67-layout*20);
      w=min(cell-2,int((240-90*layout)/cols)-2);
      int rowCount=i<cols?cols:countDice-cols;
      x=(240-int(layout*90)-rowCount*(w+2))/2+1+(i%cols)*(w+2);
      y=67+roundf(11*layout)-(w+1)+(i/cols)*(w+2);
    }
    if(sides!=6&&stream){
      if(first==0){
        float q=spin<0?0:shaking?phase[i]:spin*(7+i);
        int j=min(6+i,int(q));
        int step=constrain(int((q-j)*poly::steps+.5f),0,poly::steps);
        pieces[i].prepare(i,x,y,w,step,spin<0?(fresh?0:dice[i]):seq[i][j],spin<0?dice[i]:seq[i][j+1]);
      }
      pieces[i].draw(first,first+band);
      continue;
    }
    if(sides==6&&!classicTest){
      if(spin<0&&aa::available(w))aa::cube(i,x,y,w,dice[i],first,first+band);
      else if(spin<0)drawResin(i,x,y,w,fresh?0:dice[i],0,0,first,first+band);
      else{
        float q=shaking?phase[i]:spin*(7+i);
        int j=min(6+i,(int)q);
        int step=constrain(int((q-j)*16+.5f),0,16);
        int a=fresh&&j==0&&!shaking?0:seq[i][j],b=seq[i][j+1];
        if((i&1)&&(!fresh||shaking))drawResin(i,x,y,w,b,a,16-step,first,first+band);
        else drawResin(i,x,y,w,a,b,step,first,first+band);
      }
      continue;
    }
    if(spin>=0){
      float q=shaking?phase[i]:spin*(7+i);int j=min(6+i,(int)q);
      float a=(q-j)*1.5707963f;
      int h=roundf(w*cosf(a)/(cosf(a)+sinf(a)));
      face(fresh&&j==0&&!shaking?0:seq[i][j],i,x,y+(i?0:w-h),w,h);
      face(seq[i][j+1],i,x,y+(i?h:0),w,w-h);
    }else{
      if(layout>0&&countDice<=2&&sides==6)screen.fillRoundRect(x,y+roundf(5*layout),w,w,8,bone?0xb4ae:i?0xb22a:0x1c51);
      face(fresh?0:dice[i],i,x,y,w,w);
    }
  }
    if(stream){
      M5.Display.waitDMA();
      M5.Display.pushImageDMA(0,first,240,band,(const lgfx::swap565_t*)stripe);
    }
  }
  if(stream){M5.Display.waitDMA();M5.Display.endWrite();}
  else screen.pushSprite(0,0);
  if(layout>0&&rolling){unsigned dt=micros()-began;pullN++;pullPeak=max(pullPeak,dt);pullLate+=dt>20000;}
  if(spin>=0){
    unsigned dt=micros()-began;
    spinN++;spinUs+=dt;spinPeak=max(spinPeak,dt);spinLate+=dt>20000;
  }
}
void spinReport(){
  Serial.printf("D%d dice=%d classic=%d frames=%u avg_us=%u max_us=%u over20ms=%u\n",sides,countDice,classicTest,spinN,spinUs/max(1u,spinN),spinPeak,spinLate);
}
void benchDice(){
  int saved=countDice;
  float savedLayout=layout;bool savedShake=shaking,savedFresh=fresh;
  shaking=false;fresh=false;layout=0;
  for(int i=0;i<8;i++)for(int j=0;j<15;j++)seq[i][j]=1+(i+j)%sides;
  for(int n:{2,8,1}){
    if(sides==100&&n!=1)continue;
    countDice=n;
    for(int test=1;test>=0;test--){
      classicTest=test;
      spinN=spinUs=spinPeak=spinLate=0;
      for(int j=0;j<18;j++){render(j/18.f);delay(1);}
      spinReport();
    }
  }
  countDice=saved;layout=savedLayout;shaking=savedShake;fresh=savedFresh;render();
}
#include "shake_gate.h"
ShakeGate gate;
void roll(const char* cause){
  if(rolling||!armed)return;
  showReadyAt=0;frontDown=false;
  spinN=spinUs=spinPeak=spinLate=0;
  pullN=pullPeak=pullLate=0;
  gate.clear();shaking=braking=false;phase[0]=phase[1]=0;landAt=0;spinAt=millis()+int(layout*170);
  from=layout;rolling=true;armed=false;startMs=millis();lastTick=-1;rolls++;
  for(int i=0;i<countDice;i++){
    phase[i]=0;seq[i][0]=fresh?randomDie():dice[i];
    for(int j=1;j<=7+i;j++)seq[i][j]=randomDie();
  }
  Serial.printf("roll %d via %s\n",rolls,cause);
}
void rearm(){
  if(rolling&&lastTick<20)return;
  rolling=shaking=braking=false;fresh=armed=true;
  showReadyAt=0;layout=0;gate.clear();quiet=millis();
  render();sound(1320,45);Serial.println("armed");
}
void motion(uint32_t now,float g){
  bool eligible=armed&&!rolling&&!frontDown&&!M5.BtnA.isPressed()&&!M5.BtnB.isPressed()&&now-quiet>=320;
  if(!eligible)gate.clear();
  if(eligible && gate.update(now,g)){
    roll("shake");
    shaking=true;motionAt=now;
  }
  if(rolling && lastTick<20 && shaking && fabsf(g-1)>0.30f){
    motionAt=now;shaking=true;braking=false;
  }
}
void animate(uint32_t now){
  int ms=int(now-startMs)-int(from*170);
  if(ms<0){layout=-ms/170.f;render();return;}
  layout=0;
  if(shaking && lastTick<20){
    // Bridge the pauses between strokes. A fresh stroke cancels braking.
    if(!braking && now-motionAt>=240){
      braking=true;brakeAt=now;
      for(int i=0;i<countDice;i++)brakePhase[i]=phase[i];
    }
    float k=braking?min(1.f,(now-brakeAt)/440.f):0;
    for(int i=0;i<countDice;i++){
      float old=phase[i];
      float advance=braking?(ceilf(brakePhase[i])+2-brakePhase[i])*(2*k-k*k)
                           :(now-spinAt)*(7+i)/600.f;
      float next=braking?brakePhase[i]+advance:old+advance;
      if(int(next)!=int(old)){
        if(i==0)sound(340+esp_random()%650,22);
        seq[i][(int(next)+1)%(7+i)]=randomDie();
      }
      phase[i]=fmodf(next,float(7+i));
      if(braking && next>=7+i)brakePhase[i]-=7+i;
      seq[i][7+i]=seq[i][0];
      if(k>=1)dice[i]=seq[i][int(roundf(phase[i]))%(7+i)];
    }
    spinAt=now;
    if(k<1){render(0);return;}
  }else if(!shaking && ms<800){    float spin=1-powf(1-ms/800.f,1.7f);
    int tick=int(spin*11);
    if(tick!=lastTick){sound(340+esp_random()%650,16);lastTick=tick;}
    render(spin);return;
  }
  if(lastTick<20){
    spinReport();fresh=false;landAt=now; if(!shaking)for(int i=0;i<countDice;i++)dice[i]=seq[i][7+i];
    sound(crit()?1319:784,90);lastTick=20;render();
    Serial.print("landed");for(int i=0;i<countDice;i++)Serial.printf(" %d",dice[i]);Serial.println();
  }
  ms=800+int(now-landAt);
  if(ms>=930&&lastTick==20){sound(crit()?2093:countDice==2&&dice[0]==dice[1]?1568:1175,145);lastTick++;}
  if(ms<2300){
    if(crit()){
      int r=(ms-800)/16%60;
      screen.drawRect(0,0,240,135,r<30?yellow:bg);
      for(int x=4;x<240;x+=12){
        screen.fillRect(x,1,7,5,((x/12+r/4)%3)?bg:yellow);
        screen.fillRect(x,129,7,5,((x/12+r/4)%3)?bg:0x6759);
      }
      screen.pushSprite(0,0);
    }
    return;
  }
  float k=min(1.f,(ms-2300)/480.f);layout=k*k*(3-2*k);render();
  if(k>=1){rolling=false;Serial.printf("total %d notes %d pull=%u peak=%u late=%u\n",total(),notes,pullN,pullPeak,pullLate);}
}
void banner(const char* title,const char* sub){
  screen.fillScreen(bg);label(title,120,49,3,yellow);label(sub,120,95,2,0x6759);screen.pushSprite(0,0);
}
int pendingID=0;
void selectDice(Option o){
    fresh=true;countDice=o.count;sides=o.sides;keep=o.keep;
    for(int i=0;i<8;i++)dice[i]=1;
    layout=0;gate.clear();quiet=millis();showReadyAt=armed?quiet+700:0;
    Serial.printf("selected %s\n",modeName().c_str());
    screen.fillScreen(bg);
    label("MIC OFF",120,17,2,0x6759);
    typeface::draw(modeName().c_str(),120,62,12,224,52,yellow);
    screen.pushSprite(0,0);
    sound(1047,80);
}
void choose(int id){
  if(id>0&&id<=phrases){
    if(needsCheck){
      pendingID=id;
      if(otherCountID){
        auto a=options[id],b=options[otherCountID];
        screen.fillScreen(bg);
        label("MIC OFF   HOW MANY?",120,16,1,0x6759);
        label((String("A   ")+a.count+"D"+a.sides).c_str(),120,53,3,yellow);
        label((String("B   ")+b.count+"D"+b.sides).c_str(),120,99,3,0xffff);
        screen.pushSprite(0,0);return;
      }
      if(choiceCount){
        screen.fillScreen(bg);
        label("MIC OFF   WHICH DIE?",120,14,1,0x6759);
        label((String("A    ")+choiceCount+"D20").c_str(),120,45,3,yellow);
        label((String("B    ")+choiceCount+"D10").c_str(),120,79,3,0xffff);
        label((String("2x B  ")+choiceCount+"D12").c_str(),120,114,2,0x6759);
        screen.pushSprite(0,0);return;
      }
      auto o=options[id];
      String title=o.keep?String(o.keep>0?"ADVANTAGE":"DISADVANTAGE"):String(o.count)+"D"+o.sides;
      screen.fillScreen(bg);
      label("MIC OFF",120,16,2,0x6759);
      label((title+"?").c_str(),120,62,3,yellow);
      label("A YES   B RETRY",120,110,2,0xffff);
      screen.pushSprite(0,0);
    }else selectDice(options[id]);
  }else{
    banner("MIC OFF","TRY HOLDING B");sound(260,90);
  }
}
#ifdef TUMBLE_ENROLL
#include "guide.h"
#endif
void listen(){
  if(!v3Ready()){banner("VOICE OFF","CHECK MODEL");return;}
  M5.Speaker.stop();M5.Speaker.end();
  int used=0;
  if(M5.Mic.begin()){
    // Discard codec startup before the listening cue.
    if(M5.Mic.record(pcm,2048,16000,false)){
      uint32_t waitStart=millis();
      while(M5.Mic.isRecording()&&millis()-waitStart<240)delay(1);
    }
    M5.update();
#ifdef TUMBLE_ENROLL
    if(guide::indexNow>=0)guide::show(true);else
#endif
    banner("LISTENING","RELEASE TO SET");
    while(M5.BtnB.isPressed()&&used+512<=capacity){
      if(!M5.Mic.record(pcm+used,512,16000,false))break;
      used+=512;M5.update();
      int meter=0;
      if(used>=1536)for(int j=used-1536;j<used-1024;j++)meter=max(meter,abs(int(pcm[j])));
      screen.fillRect(10,118,220,5,bg);
      screen.fillRect(10,118,min(220,meter/32),5,0x6759);
      screen.pushSprite(0,0);
    }
    // Finish just the frame in flight to retain the final syllable.
    uint32_t stamp=millis();
    while(M5.Mic.isRecording()&&millis()-stamp<70)delay(1);
    used=max(0,used-512*int(M5.Mic.isRecording()));
  }
  uint32_t finished=micros();
  M5.Mic.end();
  // The shared filter now rejects edge clicks without a fixed cutoff.
  M5.Speaker.begin();M5.Speaker.setVolume(115);
#ifdef TUMBLE_ENROLL
  if(guide::indexNow>=0){guide::submit(used);return;}
#endif
  banner("MIC OFF","CHECKING DICE");
  uint32_t started=micros();
  int id=decodeVoice(used);
  uint32_t decoded=micros();
  if(pcm)memset(pcm,0,(capacity+20000)*sizeof(int16_t));
  if(!id && !micFilter::stats.duration){
    banner("MIC OFF","SPEAK AND RETRY");sound(260,90);
  }else choose(id);
  Serial.printf("timing decode_us=%u capture_to_ui_us=%u\n",unsigned(decoded-started),unsigned(micros()-finished));
  quiet=millis();gate.clear();
}
#include "linkMic.h"
void setup(){
#ifdef TUMBLE_AUDIO_TEST
  Serial.setRxBufferSize(8192);
#endif
  Serial.begin(115200);
  auto cfg=M5.config();
  cfg.internal_mic=true;cfg.internal_imu=true;cfg.internal_spk=true;
  M5.begin(cfg);M5.BtnB.setHoldThresh(350);M5.BtnA.setHoldThresh(600);
  M5.Display.setRotation(1);
  M5.Display.setBrightness(150);
  M5.Speaker.begin();M5.Speaker.setVolume(115);
  screen.setColorDepth(16);screen.createSprite(240,135);
  screen.setTextDatum(middle_center);
  M5.update();
  if(M5.BtnB.isPressed())linkMic::remember(false);
  else if((M5.BtnA.isPressed()||linkMic::requested())&&linkMic::resume())return;
  poly::init();aa::init();
  theme(false);
  bool skip=playIntro();
  uint32_t shown=millis();
  initSpeech();
  while(!skip&&millis()-shown<650){
    M5.update();
    if(M5.BtnA.isPressed()||M5.BtnB.isPressed())break;
    delay(5);
  }
  quiet=millis();render();
}
void loop(){
  M5.update();
  uint32_t now=millis();
  int c=Serial.available()?Serial.read():0;
  if(linkMic::active){linkMic::tick(c);return;}
  if(c=='W'&&!rolling){linkMic::provision();return;}
  
  if(c=='?'){stats();Serial.printf("poly=%d dt=%d aa=%d\n",poly::atlas!=nullptr,sides,aa::tiles!=nullptr);}
  if(c=='?')Serial.printf("Fritillo model=V3-3485552b policy=V3first font=Manrope logo=DicePair shake_ms=60 board=%d LCD=%dx%d imu=%d g=%.2f armed=%d speaker=%d muted=%d rolls=%d notes=%d heap=%u\n",
    int(M5.getBoard()),int(M5.Display.width()),int(M5.Display.height()),M5.Imu.isEnabled(),gravity,armed,M5.Speaker.isEnabled(),muted,rolls,notes,unsigned(ESP.getFreeHeap()));
  if(c=='?')Serial.printf("voice=%d loaded=%d/%d psram=%u mode=%s\n",v3Ready(),loaded,phrases,unsigned(ESP.getFreePsram()),modeName().c_str());
#ifdef TUMBLE_AUDIO_TEST
  if((c=='f'||c=='u'||c=='v')&&!rolling){
    Serial.setTimeout(1000);
    int count=c=='f'?2560:96000;
    if(c=='v'){
      uint8_t length[2];
      if(Serial.readBytes((char*)length,2)!=2)return;
      count=2*(length[0]+256*length[1]);
      if(count<6400||count>96000)return;
    }
    auto ptr=c=='f'?diceNet::input:(uint8_t*)pcm;
    Serial.println("READY");
    int got=Serial.readBytes((char*)ptr,count);
    uint32_t hash=2166136261u;
    for(int k=0;k<got;k++)hash=(hash^ptr[k])*16777619u;
    int answer=0;
    if(got==count)answer=c=='f'?diceNet::infer():decodeVoice(count/2);
    Serial.printf("RESULT %d %d %.3f %.3f %d %u\n",answer,got,diceNet::gap,diceNet::top,needsCheck,unsigned(hash));
    return;
  }
#endif
#ifdef TUMBLE_ENROLL
  static bool consent=false;
  if(c=='G'&&!rolling&&v3Ready()&&guide::indexNow<0&&!pendingID){
    banner("SAVE TO USB?","A YES    B NO");
    consent=true;guide::touched=now;Serial.println("CONSENT");return;
  }
  if(consent){
    if(M5.BtnB.wasPressed()||c=='x'||now-guide::touched>60000){
      consent=false;guide::stop(false);return;
    }
    if(!M5.BtnA.wasPressed()){delay(2);return;}
    consent=false;
    guide::indexNow=0;guide::locked=false;pendingID=0;guide::touched=now;guide::show();
    Serial.println("PROMPT 0 20");
  }
  if(guide::indexNow>=0){
    if(c=='x'||M5.BtnA.wasPressed()||now-guide::touched>240000){guide::stop(false);return;}
    if(!M5.BtnB.isPressed())guide::locked=false;
    if(!guide::locked&&M5.BtnB.wasHold()){guide::locked=true;listen();}
    delay(2);return;
  }
#endif
  // A timed-out capture cannot start again until a separate physical press.
  static bool voiceLatch=false;
  if(!rolling&&!pendingID&&(c=='T'||c=='I'||(M5.BtnB.isPressed()&&M5.BtnA.wasPressed()))){
    if(c!='I')theme(true);
    frontDown=false;showReadyAt=0;
    playIntro();
    if(fresh&&!armed)banner("MIC OFF",modeName().c_str());else render();
    quiet=millis();gate.clear();return;
  }
  static uint32_t lastDown=0;
  if(M5.BtnB.isPressed())lastDown=now;
  else if(now-lastDown>100)voiceLatch=false;
  if(!rolling&&!voiceLatch&&M5.BtnB.wasHold()){
    frontDown=false;showReadyAt=0;voiceLatch=true;pendingID=0;listen();return;
  }
  if(pendingID&&otherCountID){
    if(M5.BtnA.wasPressed()||M5.BtnB.wasSingleClicked()){
      selectDice(options[M5.BtnA.wasPressed()?pendingID:otherCountID]);
      pendingID=otherCountID=0;
    }
    delay(2);return;
  }
  if(pendingID&&choiceCount){
    int side=M5.BtnA.wasPressed()?20:M5.BtnB.wasDoubleClicked()?12:M5.BtnB.wasSingleClicked()?10:0;
    if(side){selectDice({choiceCount,side,0});pendingID=choiceCount=0;}
    delay(2);return;
  }
  if(pendingID){
    if(M5.BtnA.wasPressed()){selectDice(options[pendingID]);pendingID=0;}
    else if(M5.BtnB.wasSingleClicked()){pendingID=0;banner("MIC OFF","HOLD B TO RETRY");}
    delay(2);return;
  }
  if(armed&&!rolling&&c>='1'&&c<='7'){
    const int types[]={4,6,8,10,12,20,100};
    sides=types[c-'1'];keep=0;countDice=sides==100?1:2;layout=0;fresh=true;
    for(auto& v:dice)v=1;
    roll("USB");return;
  }
  if(c=='P'&&!rolling){Serial.write((uint8_t*)screen.getBuffer(),64800);return;}
  if(c=='J'&&!rolling){benchDice();return;}
  if(showReadyAt&&int32_t(now-showReadyAt)>=0){
    showReadyAt=0;if(armed&&!rolling)render();
  }
  // Only a press that began here can turn into a click. Consumed menu
  // presses and releases after a hold must never start a roll.
  if(M5.BtnA.wasPressed()){frontDown=true;gate.clear();}
  bool click=(frontDown&&M5.BtnA.wasReleased()&&!M5.BtnA.wasReleasedAfterHold())||c=='A';
  if((frontDown&&M5.BtnA.wasHold())||c=='R'){
    frontDown=false;rearm();return;
  }
  if(M5.BtnA.wasReleased()){
    frontDown=false;quiet=now;gate.clear();
  }
  if(M5.BtnB.wasDoubleClicked()){
    muted=!muted;
    if(muted)M5.Speaker.stop();else sound(988,80);
    if(!rolling&&(!fresh||armed)){layout=fresh?0:1;render();}
  }
  if(!rolling){
    if(M5.BtnB.wasSingleClicked()){
      selectDice({countDice==1?2:1,6,0});return;
    }
    if(click&&armed)roll("A");
  }
  if(now-lastSample>=12&&M5.Imu.isEnabled()){
    lastSample=now;
    float x,y,z;
    if(M5.Imu.getAccel(&x,&y,&z)){
      gravity=sqrtf(x*x+y*y+z*z);
      motion(now,gravity);    }
  }
  if(rolling&&now-lastFrame>=20){lastFrame=now;animate(millis());}
  delay(2);
}




































