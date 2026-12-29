#define TUMBLE_AUDIO_TEST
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
namespace feel {
bool enabled=true;
int center=750;
uint32_t until=0;
void update(){
  if(until&&int32_t(millis()-until)>=0){M5.Speaker.setVolume(115);until=0;}
}
// Separate buffers so the audio task never reads a sample being synthesized.
void hit(int kind){
  if(muted)return;
  static int16_t pcm[2][1440];
  static int side=0;
  auto dst=pcm[side^=1];
  int n=kind==2?1440:kind==1?560:320;
  float phase=0;
  for(int i=0;i<n;i++){
    float t=i/16.f;
    float u=kind==2&&t>=48?t-48:t;
    float env=min(1.f,u/1.2f)*min(1.f,(n-i)/48.f);
    if(kind==2)env*=t<48?min(1.f,(48-t)/5.f)*expf(-u/135):.87f*expf(-u/56);
    else env*=expf(-u/(kind?17:10));
    float f=kind==2?center+10-20*u/48:center+20-105*u/(kind?35:20);
    phase+=f*(6.2831853f/16000);
    dst[i]=int16_t(31800*env*sinf(phase));
  }
  M5.Speaker.setVolume(kind==2?180:kind==1?175:155);
  until=millis()+n/16+12;
  if(M5.Speaker.playRaw(dst,n,16000,false,1,0,true))notes++;
}
void test(){
  auto& bus=M5.In_I2C;
  auto reg=[&](uint8_t r){return bus.readRegister8(0x68,r,400000);};
  if(reg(0)!=0x24||muted)return;
  int old=reg(0x40),range=reg(0x41)&3;
  bus.writeRegister8(0x68,0x40,0xac,400000);delay(40);
  for(int k=0;k<9;k++){
    int mode=k%3;
    if(mode==1)sound(784,90);
    if(mode==2)hit(2);
    delay(10);
    double sum[3]={},ss=0;int n=0;uint32_t start=micros();
    while(micros()-start<80000){
      int16_t a[3];
      if(!bus.readRegister(0x68,0x0c,(uint8_t*)a,6,400000))continue;
      for(int j=0;j<3;j++){sum[j]+=a[j];ss+=double(a[j])*a[j];}
      n++;
    }
    for(double v:sum)ss-=v*v/n;
    Serial.printf("feel mode=%d hz=%d mg=%.3f\n",mode,center,1000.0*(2<<range)/32768*sqrt(ss/n));
    delay(160);update();
  }
  bus.writeRegister8(0x68,0x40,old,400000);delay(30);quiet=millis();
}
}
int sides=6,keep=0;
int gameMode=0,pointsA=0,pointsB=0;
bool following=false,leftPlayer=false;
bool fairLink=false;
static void seal(int x,int y){
  screen.fillCircle(x,y,8,0x10c6);
  screen.drawCircle(x,y,8,yellow);
  screen.drawLine(x-4,y,x-1,y+3,yellow);screen.drawLine(x-1,y+3,x+4,y-3,yellow);
  screen.drawLine(x-4,y+1,x-1,y+4,yellow);screen.drawLine(x-1,y+4,x+4,y-2,yellow);
}
namespace pairing {static bool awaiting();static void beginThrow(bool);static void landed();}
bool finished(){return pointsA>=3||pointsB>=3;}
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
#include "tumble.h"
static Tumble tumble[8];
#include "holds.h"
#include "resin_draw.h"
#include "poly_draw.h"
bool classicTest=false;
unsigned pullN,pullPeak,pullLate;
unsigned spinN,spinUs,spinPeak,spinLate,firstSpin,lastSpin,worstGap;
void render(float spin=-1){
  uint32_t began=micros();
  bool stream=!classicTest&&(sides==6||poly::atlas);
  poly::Die pieces[8];
  // Compute once per frame so every DMA band sees the same pose.
  float pose[8]={};
  if(spin>=0)for(int i=0;i<countDice;i++){
    if(holds::locked(i))continue;
    pose[i]=tumble[i].pose(spin,phase[i],shaking,7+i);
  }
  if(!stream)screen.fillScreen(bg);
  if(layout>0){
    int shift=roundf(30*(1-layout));
    auto dst=poly::canvas();
    int edge=roundf(135*max(0.f,1-layout*3));
    std::fill_n(dst,240*edge,__builtin_bswap16(bg));
    table::drawCloth(dst,edge);
    if(fairLink&&layout>.97f)seal(12,12);
    if(gameMode){
      String score=String(pointsA)+" - "+String(pointsB);
      typeface::draw(score.c_str(),194,19-shift,3,86,16,0xffba,true);
      bool win=gameMode==2?pointsA==3:(leftPlayer?pointsA:pointsB)==3;
      typeface::draw(finished()?(win?"WIN":"LOSS"):gameMode==2?"HIT / MISS":leftPlayer?"YOU LEFT":"YOU RIGHT",194,117-shift,2,85,13,0xffba,true);
    }else typeface::draw(muted?"MUTE":modeName().c_str(),194,19-shift,3,88,16,0xffba,true);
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
    const bool held=holds::locked(i);
    const bool blank=fresh&&!held;
    const float turn=held?-1:spin;
    int edgeIn=turn<0?0:tumble[i].edge[min(6+i,int(pose[i]))];
    bool reverse=edgeIn&1, horizontal=edgeIn>=2;
    if(one && turn>=0)x+=tumble[i].sway(pose[i]);
    if(sides!=6&&stream){
      if(first==0){
        float q=pose[i];
        int j=min(6+i,int(q));
        int step=constrain(int((q-j)*poly::steps+.5f),0,poly::steps);
        pieces[i].prepare(i,reverse,horizontal,x,y,w,step,turn<0?(blank?0:dice[i]):seq[i][j],turn<0?dice[i]:seq[i][j+1]);
      }
      pieces[i].draw(first,first+band);
      holds::mark(i,x,y,w,first,first+band);
      continue;
    }
    if(sides==6&&!classicTest){
      if(turn<0&&aa::available(w))aa::cube(i,x,y,w,dice[i],first,first+band);
      else if(turn<0)drawResin(i,x,y,w,blank?0:dice[i],0,0,first,first+band);
      else{
        float q=pose[i];
        int j=min(6+i,(int)q);
        int step=constrain(int((q-j)*16+.5f),0,16);
        int a=blank&&j==0&&!shaking?0:seq[i][j],b=seq[i][j+1];
        if(horizontal && sideways && step>0 && step<16)
          drawAcross(i,x,y,w,reverse?b:a,reverse?a:b,reverse?16-step:step,first,first+band);
        else if(reverse)drawResin(i,x,y,w,b,a,16-step,first,first+band);
        else drawResin(i,x,y,w,a,b,step,first,first+band);
      }
      holds::mark(i,x,y,w,first,first+band);
      continue;
    }
    if(turn>=0){
      float q=pose[i];int j=min(6+i,(int)q);
      float a=(q-j)*1.5707963f;
      int h=roundf(w*cosf(a)/(cosf(a)+sinf(a)));
      int before=blank&&j==0&&!shaking?0:seq[i][j];
      if(horizontal){
        if(h>0)face(before,i,x+(reverse?0:w-h),y,h,w);
        if(h<w)face(seq[i][j+1],i,x+(reverse?h:0),y,w-h,w);
      }else{
        face(before,i,x,y+(reverse?0:w-h),w,h);
        face(seq[i][j+1],i,x,y+(reverse?h:0),w,w-h);
      }
    }else{
      if(layout>0&&countDice<=2&&sides==6)screen.fillRoundRect(x,y+roundf(5*layout),w,w,8,bone?0xb4ae:i?0xb22a:0x1c51);
      face(blank?0:dice[i],i,x,y,w,w);
    }
    holds::mark(i,x,y,w,first,first+band);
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
    if(!spinN){firstSpin=began;worstGap=0;}
    else worstGap=max(worstGap,unsigned(began-lastSpin));
    lastSpin=began;
    spinN++;spinUs+=dt;spinPeak=max(spinPeak,dt);spinLate+=dt>20000;
  }
}
void spinReport(){
  if(spinN>1 && lastSpin!=firstSpin)
    Serial.printf("motion fps=%.2f longest_gap_us=%u\n",1000000.0*(spinN-1)/(lastSpin-firstSpin),worstGap);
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
#include "roll_audio.h"
void roll(const char* cause){
  rollAudio::pending=false;
  if(rolling||!armed)return;
  if(gameMode&&gameMode!=3){holds::reset();countDice=2;sides=6;keep=0;if(finished())pointsA=pointsB=0;}
  holds::enabled=false;holds::cursor=-1;
  showReadyAt=0;frontDown=false;
  spinN=spinUs=spinPeak=spinLate=0;
  pullN=pullPeak=pullLate=0;
  gate.clear();shaking=braking=false;phase[0]=phase[1]=0;landAt=0;spinAt=millis()+int(layout*170);
  from=layout;rolling=true;armed=false;startMs=millis();lastTick=-1;rolls++;
  for(int i=0;i<countDice;i++){
    if(holds::locked(i))continue;
    phase[i]=0;seq[i][0]=fresh?randomDie():dice[i];
    for(int j=1;j<=7+i;j++)seq[i][j]=randomDie();
  }
  // Cosmetic variation only. Never write back into phase, dice or seq.
  int partner=-1;
  char directions[9]={};
  for(int i=0;i<countDice;i++){
    if(holds::locked(i)){directions[i]='-';continue;}
    auto& die=tumble[i];
    die.start(esp_random(),fresh && strcmp(cause,"shake") && strcmp(cause,"peer"));
    if(partner>=0 && die.edge[0]==tumble[partner].edge[0]){
      die.edge[0]^=1;
      if(die.edge[1]==die.edge[0])die.edge[1]^=2;
      for(int j=2;j<14;j++)if(die.edge[j]==die.edge[j-1])die.edge[j]=die.after(die.edge[j-1]);
    }
    partner=partner<0?i:-1;
    directions[i]="TBLR"[die.edge[0]];
  }
  Serial.printf("motion directions=%s\n",directions);
  if(strcmp(cause,"peer"))pairing::beginThrow(!strcmp(cause,"shake"));
  Serial.printf("roll %d via %s\n",rolls,cause);
}
void rearm(){
  if(rolling&&lastTick<20)return;
  if(holds::mask==(1u<<countDice)-1)holds::reset();
  holds::cursor=-1;holds::enabled=false;holds::selector.clear();
  rolling=shaking=braking=false;fresh=armed=true;
  showReadyAt=0;layout=0;gate.clear();quiet=millis();
  render();if(feel::enabled)feel::hit(1);else sound(1320,45);Serial.println("armed");
}
void motion(uint32_t now,float g){
  bool eligible=armed&&!rolling&&!frontDown&&!M5.BtnA.isPressed()&&!M5.BtnB.isPressed()&&now-quiet>=320;
  if(!eligible)gate.clear();
  if(eligible && gate.update(now,g)){
    roll("shake");
    shaking=true;motionAt=now;
  }
  if(!following && rolling && lastTick<20 && shaking && fabsf(g-1)>0.30f){
    if(braking)Serial.printf("toss resume ms=%u brake_ms=%u\n",now,now-brakeAt);
    motionAt=now;shaking=true;braking=false;
  }
}
void tilt(uint32_t now,float right,float down){
  if(!holds::enabled||frontDown||M5.BtnB.isPressed())return;
  int target=holds::selector.update(now,right,down,countDice,holds::cursor);
  if(target==holds::cursor)return;
  holds::cursor=target;render();holds::status();
}
void animate(uint32_t now){
  int ms=int(now-startMs)-int(from*170);
  if(ms<0){layout=-ms/170.f;render();return;}
  layout=0;
  if(shaking && lastTick<20){
    // Bridge the pauses between strokes. A fresh stroke cancels braking.
    if(!braking && now-motionAt>=240){
      braking=true;brakeAt=now;
      rollAudio::play(rollAudio::clack);
      for(int i=0;i<countDice;i++)brakePhase[i]=phase[i];
    }
    float k=braking?min(1.f,(now-brakeAt)/440.f):0;
    for(int i=0;i<countDice;i++){
      if(holds::locked(i))continue;
      float old=phase[i];
      float advance=braking?(ceilf(brakePhase[i])+2-brakePhase[i])*(2*k-k*k)
                           :(now-spinAt)*(7+i)/600.f;
      float next=braking?brakePhase[i]+advance:old+advance;
      if(int(next)!=int(old)){
        // Leave the release clack clear of tumble ticks. Face updates continue.
        if((!braking||now-brakeAt>=68) &&
           (holds::mask&((1u<<i)-1))==((1u<<i)-1)){
          if(feel::enabled)feel::hit(0);else sound(340+esp_random()%650,22);
        }
        seq[i][(int(next)+1)%(7+i)]=randomDie();
      }
      // Refresh each crossed boundary, including wraparound in long shakes.
      for(int j=int(old)+1;j<=int(next);j++)tumble[i].advance(j%(7+i),7+i);
      phase[i]=fmodf(next,float(7+i));
      if(braking && next>=7+i)brakePhase[i]-=7+i;
      seq[i][7+i]=seq[i][0];
      if(k>=1)dice[i]=seq[i][int(roundf(phase[i]))%(7+i)];
    }
    spinAt=now;
    if(k<1){render(0);return;}
  }else if(!shaking && ms<800){    float spin=1-powf(1-ms/800.f,1.7f);
    int tick=int(spin*11);
    if(tick!=lastTick){if(feel::enabled)feel::hit(0);else sound(340+esp_random()%650,16);lastTick=tick;}
    render(spin);return;
  }
  if(lastTick<20){
    if(pairing::awaiting())return;
    spinReport();fresh=false;landAt=now; if(!shaking)for(int i=0;i<countDice;i++)if(!holds::locked(i))dice[i]=seq[i][7+i];
    if(gameMode==3){
      lastTick=20;armed=false;
      rollAudio::land(now);
      pairing::landed();return;
    }
    pairing::landed();
    rollAudio::land(now);lastTick=20;render();
    Serial.print("landed");for(int i=0;i<countDice;i++)Serial.printf(" %d",dice[i]);Serial.println();
  }
  ms=800+int(now-landAt);
  if(ms>=930&&lastTick==20)lastTick++;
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
  if(k>=1){rolling=false;holds::selector.clear();holds::enabled=!gameMode&&countDice>1;Serial.printf("total %d notes %d pull=%u peak=%u late=%u\n",total(),notes,pullN,pullPeak,pullLate);}
}
#include "prompt_panel.h"
void banner(const char* title,const char* sub){
  prompt::felt();
  label(title,120,43,3,yellow);
  if(!strcmp(title,"BUMP TWICE"))prompt::bumps(false);
  else prompt::rule(71);
  label(sub,120,96,2,0xffff);
  screen.pushSprite(0,0);
}
int pendingID=0;
void selectDice(Option o){
    if(gameMode){banner("IN GAME","SAY FREE ROLL");delay(850);render();return;}
    holds::reset();fresh=true;countDice=o.count;sides=o.sides;keep=o.keep;
    for(int i=0;i<8;i++)dice[i]=1;
    layout=0;gate.clear();quiet=millis();showReadyAt=armed?quiet+700:0;
    Serial.printf("selected %s\n",modeName().c_str());
    prompt::felt();
    label("DICE SELECTED",120,17,2,0xc71a);
    typeface::draw(modeName().c_str(),120,62,12,224,52,yellow,true);
    if(!armed)label("HOLD [A] TO ARM",120,112,2,0xffff);
    screen.pushSprite(0,0);
    sound(1047,80);
}
#include "table_pair.h"
// Negative pending IDs are session changes. Never interpret them as dice.
static uint32_t controlAt;
void choose(int id,bool confirmed=false){
  if(!confirmed && (bluffVoice ? id>=62 && id<=63 : id>=pairCmd && id<=81)){
    static const char* const names[]={"PAIR UP","LEAVE TABLE","HIGH ROLL","SEVEN ELEVEN","FREE ROLL","LIAR'S DICE"};
    int cmd=bluffVoice?(id==62?80:leaveCmd):id;
    pendingID=-id;controlAt=millis();
    prompt::felt();
    label("DID YOU SAY",120,16,2,0xc71a);
    label(names[cmd-pairCmd],120,62,3,yellow);
    label("[A] YES    [B] CANCEL",120,110,2,0xffff);
    screen.pushSprite(0,0);
    return;
  }
  if(bluffVoice){
    if(id==62)pairing::setGame(0,true);
    else if(id==63)pairing::leave("LEFT TABLE");
    else pairing::bluff::propose(id);
    return;
  }
  if(id==81){pairing::setGame(3,true);return;}
  if(id>=78&&id<=80){pairing::setGame(id==80?0:id-77,true);return;}
  if(id==pairCmd){pairing::start();return;}
  if(id==leaveCmd){pairing::leave("LEFT TABLE");return;}
  if(id>0&&id<=phrases){
    if(needsCheck){
      pendingID=id;
      auto o=options[id];
      String title=o.keep?String(o.keep>0?"ADVANTAGE":"DISADVANTAGE"):String(o.count)+"D"+o.sides;
      prompt::felt();
      label("DID YOU SAY",120,16,2,0xc71a);
      label((title+"?").c_str(),120,62,3,yellow);
      label("[A] YES    [B] RETRY",120,110,2,0xffff);
      screen.pushSprite(0,0);
    }else selectDice(options[id]);
  }else{
    banner("TRY AGAIN","HOLD [B] TO SPEAK");sound(260,90);
  }
}
#ifdef TUMBLE_ENROLL
#include "guide.h"
#endif
void listen(){
  rollAudio::pending=false;
  if(!voiceReady()){banner("VOICE OFF","CHECK MODEL");return;}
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
    banner("LISTENING","RELEASE [B] WHEN DONE");
    while(M5.BtnB.isPressed()&&used+512<=capacity){
      if(!M5.Mic.record(pcm+used,512,16000,false))break;
      used+=512;M5.update();
      int meter=0;
      if(used>=1536)for(int j=used-1536;j<used-1024;j++)meter=max(meter,abs(int(pcm[j])));
      int bars=min(22,(meter+319)/320);
      for(int i=0;i<22;i++)
        screen.fillRect(11+i*10,118,8,5,i>=bars?0x1206:i<18?0x76bb:yellow);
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
  banner("CHECKING",bluffVoice?"TABLE COMMAND":"VOICE COMMAND");
  uint32_t started=micros();
  int id=decodeVoice(used);
  uint32_t decoded=micros();
  if(pcm)memset(pcm,0,capacity*sizeof(int16_t));
  if(bluffVoice)choose(id);
  else if(!id && !micFilter::stats.duration){
    banner("TRY AGAIN","HOLD [B] TO SPEAK");sound(260,90);
  }else choose(id);
  Serial.printf("timing decode_us=%u capture_to_ui_us=%u\n",unsigned(decoded-started),unsigned(micros()-finished));
  quiet=millis();gate.clear();
}
#include "linkMic.h"
#include "orientation.h"
#include "idle.h"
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
  poly::init();aa::init();initAcross();
  pairing::official=pairing::checkRelease();
  theme(false);
  Preferences tuning;
  if(tuning.begin("fritillo",true)){
    int hz=tuning.getUShort("pulseHz",750);
    if(hz>=570&&hz<=780)feel::center=hz;
    tuning.end();
  }
  bool skip=playIntro();
  uint32_t shown=millis();
  initSpeech();
  while(!skip&&millis()-shown<650){
    M5.update();
    if(M5.BtnA.isPressed()||M5.BtnB.isPressed())break;
    delay(5);
  }
  orientation::load();
  if(orientation::pending&&orientation::calibrate()){roll("setup");return;}
  quiet=millis();render();idle::touch();
}
void loop(){
  feel::update();
  rollAudio::update();
  M5.update();
  uint32_t now=millis();
  int c=Serial.available()?Serial.read():0;
  if(linkMic::active){linkMic::tick(c);return;}
  if(idle::tick(c))return;
  if(pairing::tick(c))return;
  if(c=='P'&&!rolling){Serial.write((uint8_t*)screen.getBuffer(),64800);return;}
  if(!rolling&&c>='!'&&c<='&'){int choices[]={570,680,710,740,760,780};feel::center=choices[c-'!'];return;}
  if(!rolling&&c=='|'){
    Preferences tuning;
    if(tuning.begin("fritillo",false)){
      if(tuning.putUShort("pulseHz",feel::center)==2)Serial.printf("saved pulse %d Hz\n",feel::center);
      tuning.end();
    }
    return;
  }
  if(c=='?')Serial.printf("pulse Hz=%d enabled=%d\n",feel::center,feel::enabled);
  if(!rolling&&c=='H'){feel::enabled=!feel::enabled;Serial.printf("pulse %d\n",feel::enabled);return;}
  if(!rolling&&c=='h'){feel::test();return;}
  if(!rolling&&c=='~'){if(feel::enabled)feel::hit(2);else sound(784,90);return;}
  now=millis();
  if(c=='Y'&&!rolling&&!pendingID){pairing::start();return;}
  if(c=='C'&&!rolling&&!pendingID){
    orientation::setPending(true);
    bool calibrated=orientation::calibrate();
    quiet=millis();gate.clear();holds::selector.clear();
    if(calibrated&&armed)roll("setup");else render();
    return;
  }
  if(c=='W'&&!rolling&&!pairing::started){linkMic::provision();return;}
  
  if(c=='?'&&gameMode==3)pairing::bluff::status();
  if(c=='?'&&gameMode!=3){holds::status();stats();Serial.printf("poly=%d dt=%d aa=%d\n",poly::atlas!=nullptr,sides,aa::tiles!=nullptr);}
  if(c=='?')Serial.printf("Fritillo v1.5 model=V6.1-standalone policy=coverage font=Manrope logo=DicePair shake_ms=60 board=%d LCD=%dx%d imu=%d g=%.2f armed=%d speaker=%d muted=%d rolls=%d notes=%d heap=%u\n",
    int(M5.getBoard()),int(M5.Display.width()),int(M5.Display.height()),M5.Imu.isEnabled(),gravity,armed,M5.Speaker.isEnabled(),muted,rolls,notes,unsigned(ESP.getFreeHeap()));
  if(c=='?')Serial.printf("voice=%d loaded=%d/%d psram=%u mode=%s\n",voiceReady(),loaded,phrases,unsigned(ESP.getFreePsram()),modeName().c_str());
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
    if(got==count)answer=c=='f'?diceNet::command(diceNet::infer(),bluffVoice):decodeVoice(count/2);
    Serial.printf("RESULT %d %d %.3f %.3f %d %u\n",answer,got,diceNet::gap,diceNet::top,needsCheck,unsigned(hash));
    if(bluffVoice||(answer>=pairCmd&&answer<=81))choose(answer);
    return;
  }
#endif
#ifdef TUMBLE_ENROLL
  static bool consent=false;
  if(c=='G'&&!rolling&&voiceReady()&&guide::indexNow<0&&!pendingID){
    banner("SAVE TO USB?","[A] YES    [B] NO");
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
  if(gameMode!=3&&!rolling&&!pendingID&&(c=='T'||c=='I'||(M5.BtnB.isPressed()&&M5.BtnA.wasPressed()))){
    if(c!='I')theme(true);
    frontDown=false;showReadyAt=0;
    playIntro();
    if(fresh&&!armed)banner(modeName().c_str(),"HOLD [A] TO ARM");else render();
    quiet=millis();gate.clear();return;
  }
  static uint32_t lastDown=0;
  if(M5.BtnB.isPressed())lastDown=now;
  else if(now-lastDown>100)voiceLatch=false;
  if(pendingID<0){
    bool cancel=now-controlAt>=10000 || M5.BtnB.wasPressed() ||
                rolling || (bluffVoice && pairing::bluff::review.value);
    if(cancel||M5.BtnA.wasSingleClicked()){
      int id=-pendingID;pendingID=0;
      if(!cancel)choose(id,true);
      else if(bluffVoice)pairing::bluff::paint();
      else render();
    }
    delay(2);return;
  }
  if(!rolling&&!voiceLatch&&!(bluffVoice&&pairing::bluff::review.value)&&M5.BtnB.wasHold()){
    holds::enabled=false;frontDown=false;showReadyAt=0;voiceLatch=true;pendingID=0;listen();return;
  }
  if(gameMode==3){
    if(pairing::bluff::input(c))return;
    now=millis();
    if(now-lastSample>=12){
      lastSample=now;float x,y,z;
      if(M5.Imu.getAccel(&x,&y,&z))motion(now,sqrtf(x*x+y*y+z*z));
    }
    if(rolling&&now-lastFrame>=20){lastFrame=now;animate(millis());}
    delay(2);return;
  }
  if(pendingID){
    if(M5.BtnA.wasPressed()){selectDice(options[pendingID]);pendingID=0;}
    else if(M5.BtnB.wasSingleClicked()){pendingID=0;banner("TRY AGAIN","HOLD [B] TO SPEAK");}
    delay(2);return;
  }
  if(armed&&!rolling&&c>='1'&&c<='7'){
    const int types[]={4,6,8,10,12,20,100};
    holds::reset();sides=types[c-'1'];keep=0;countDice=sides==100?1:2;layout=0;fresh=true;
    for(auto& v:dice)v=1;
    roll("USB");return;
  }
  // USB bench input uses the same tilt filter, click and shake paths as live play.
  if(!rolling&&c=='8'&&armed){
    holds::reset();countDice=5;sides=6;keep=0;fresh=true;layout=0;roll("USB");return;
  }
  static uint32_t lastSynthetic=0;
  if(holds::enabled&&(c=='<'||c=='>'||c=='^'||c=='_')){
    holds::selector.clear();
    lastSynthetic=now;
    for(int k=0;k<15;k++)tilt(now+k*12,c=='<'?-.5f:c=='>'?.5f:0,c=='^'?-.5f:c=='_'?.5f:0);
    holds::selector.clear();return;
  }
  if(c=='S'&&armed&&!rolling&&now-quiet>500){
    for(int k=6;k>=0;k--)motion(now-k*12,2.2f);
    return;
  }

  if(c=='J'&&!rolling){benchDice();return;}
  if(showReadyAt&&int32_t(now-showReadyAt)>=0){
    showReadyAt=0;if(armed&&!rolling)render();
  }
  // Only a press that began here can turn into a click. Consumed menu
  // presses and releases after a hold must never start a roll.
  if(M5.BtnA.wasPressed()){frontDown=true;gate.clear();holds::selector.clear();}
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
    else if(click&&holds::enabled&&holds::cursor>=0){
      holds::mask^=1u<<holds::cursor;
      if(feel::enabled)feel::hit(holds::locked(holds::cursor)?1:0);else sound(holds::locked(holds::cursor)?1480:740,42);
      render();holds::status();
    }
  }
  if(now-lastSample>=12&&M5.Imu.isEnabled()){
    lastSample=now;
    float x,y,z;
    if(M5.Imu.getAccel(&x,&y,&z)){
      gravity=sqrtf(x*x+y*y+z*z);
      if(fabsf(gravity-1)>0.20f)idle::touch();
      holds::ax=x;holds::ay=y;holds::az=z;
      if(holds::enabled&&now-lastSynthetic>950&&gravity>.83f&&gravity<1.17f){
        int before=holds::cursor;orientation::apply(now,x,y);
        if(before!=holds::cursor)idle::touch();
      }
      motion(now,gravity);
    }
  }
  if(rolling&&now-lastFrame>=20){lastFrame=now;animate(millis());}
  delay(2);
}
