#pragma once
// Inside pairing. Shared session envelope, ordered events, duplicate suppression.
namespace games {
enum Mode { Free, High, Seven, Bluff };
enum Action { Ready=5, Raise, Call, Show, Next, Ack, Heard, RetryBid };
struct Pending {Packet packet;uint32_t due;};
static Pending outbox[4];
static uint8_t sent,received;
static void reset(){
  sent=received=0;
  for(auto& o:outbox)o={};
}
static void emit(Packet p){
  for(auto& o:outbox)if(!o.packet.kind){
    p.turn=current.turn;p.game=gameMode;p.mask=++sent;
    o={p,millis()+360};transmit(p);return;
  }
}
static void pump(){
  for(auto& o:outbox)if(o.packet.kind&&int32_t(millis()-o.due)>=0){
    transmit(o.packet);o.due=millis()+360;
  }
}
static bool accept(Packet p){
  if(p.game!=gameMode||p.turn!=current.turn)return false;
  if(p.kind==Ack){
    for(auto& o:outbox)if(o.packet.mask==p.mask)o={};
    return false;
  }
  if(uint8_t(p.mask-received)>1&&uint8_t(p.mask-received)<128)return false;
  Packet ack={};ack.turn=p.turn;ack.game=p.game;ack.kind=Ack;ack.mask=p.mask;
  transmit(ack);
  if(p.mask!=uint8_t(received+1))return false;
  received=p.mask;return true;
}
}
namespace bluff {
#include "bid_review.h"
static BidReview review;
static uint32_t checkAt;
using namespace games;
enum Phase { Cups, Bidding, Opening, Review };
static Phase state;
static bool mine,ready,otherReady,lost;
static int me,them,bid,draft,roundNo,matches;
static uint8_t other[5];
static uint32_t revealAt;
static uint8_t seed[16],blind[16],peerCommit[16],peerBlind[16],hand[5];
static bool committed,prepared;
static uint32_t cutoff;
static void proof(uint8_t kind,const uint8_t* data){
  Packet p={};p.kind=kind;p.turn=current.turn;p.n=roundNo;
  memcpy(reinterpret_cast<uint8_t*>(&p)+4,data,16);transmit(p);
}
static void commit(const uint8_t* key,bool left,uint8_t* digest){
  uint8_t buf[53]={0x43,uint8_t(left)};
  memcpy(buf+18,session,32);memcpy(buf+50,&current.turn,2);buf[52]=roundNo;
  memcpy(buf+2,key,16);
  esp_sha(SHA2_256,buf,sizeof buf,digest);
}
static void derive(const uint8_t* key,const uint8_t* salt,bool left,uint8_t* result){
  uint8_t buf[70]={0x44,uint8_t(left),0},digest[32];
  memcpy(buf+35,session,32);memcpy(buf+67,&current.turn,2);buf[69]=roundNo;
  memcpy(buf+3,key,16);memcpy(buf+19,salt,16);
  for(int i=0;i<5;){
    esp_sha(SHA2_256,buf,sizeof buf,digest);buf[2]++;
    for(int j=0;j<32&&i<5;j++)if(digest[j]<252)result[i++]=1+digest[j]%6;
  }
}
static void prepare(){
  committed=prepared=false;cutoff=millis()+9000;
  uint8_t digest[32];esp_fill_random(seed,16);
  commit(seed,leftPlayer,digest);proof(210,digest);
}
static int qty(int k){return (k+5)/6;}
static int face(int k){return (k-1)%6+1;}
static String words(int k){
  if(k==61)return "CHALLENGE";
  if(!k)return "OPEN BID";
  const char* names[]={"","ONE","TWO","THREE","FOUR","FIVE","SIX"};
  return String(qty(k))+" "+names[face(k)]+(qty(k)>1?(face(k)==6?"ES":"S"):"");
}
static void title(String s,int y,int h,uint16_t color){
  typeface::draw(s.c_str(),120,y,4,229,h,color,true);
}
#include "mascots.h"
static void row(int n,int y,bool opponent,bool reveal){
  int w=reveal?35:41;
  if(reveal){
    const uint16_t *portrait=faces[opponent];
    for(int dy=0;dy<36;dy++)for(int dx=0;dx<36;dx++){
      uint16_t pixel=*portrait++;
      if(pixel)screen.drawPixel(2+dx,y-1+dy,pixel);
    }
  }
  for(int j=0;j<n;j++){
    int x=reveal?42+(195-39*n)/2+j*39:(240-(w+5)*n+5)/2+j*(w+5);
    int value=opponent?other[j]:ready?dice[j]:0;
    if(reveal&&aa::tiles)aa::cube(j,x,y,w,value,0,135);
    else drawResin(j,x,y,w,value,0,0,0,135);
    if(value&&bid&&value==face(bid)){
      screen.drawRoundRect(x-2,y-2,w+4,w+4,6,yellow);
      screen.drawRoundRect(x-1,y-1,w+2,w+2,5,yellow);
    }
  }
}
static int nextChoice(){return bid>=6*(me+them)?61:bid+1;}
// Keep the hand visible and the hint readable until the player's next input.
static void paint(const char* hint=nullptr){
  if(rolling)return;
  prompt::felt();
  if(review.value){
    title(review.outgoing?"BID SENT":"HEARD THIS?",22,20,yellow);
    typeface::draw(words(review.value).c_str(),120,63,8,226,28,0xffff,true);
    title(review.outgoing?"WAITING FOR PLAYER":"[A] YES    [B] RETRY",109,17,0xffff);
  }else if(state==Review){
    typeface::draw((words(bid)+" / "+String(matches)+" FOUND").c_str(),128,10,4,212,15,yellow,true);
    row(me+lost,22,false,true);row(them+!lost,63,true,true);
    bool end=!me||!them;
    title(end?(lost?"DEFEAT":"VICTORY"):(lost?"YOU LOSE A DIE":"THEY LOSE A DIE"),110,16,0xffff);
    title(end?"[A] REMATCH":"[A] NEXT ROUND",127,9,0xcef9);
  }else if(hint){
    int next=nextChoice();
    title(hint,14,19,yellow);
    row(me,34,false,false);
    title(next==61?String("CHALLENGE"):String(bid?"MIN RAISE  ":"MIN BID  ")+words(next),95,20,0xffff);
    title(next==61?"HOLD [B] TO SPEAK":bid?"OR SAY CHALLENGE":"HOLD [B] TO BID",122,13,0xcef9);
  }else{
    title(state==Cups?"LIAR'S DICE":state==Opening?"CHALLENGE":mine?"YOUR BID":"THEIR BID",14,19,yellow);
    row(me,34,false,false);
    title(draft?words(draft):bid?words(bid):String(me)+"  VS  "+String(them),95,22,0xffff);
    title(state==Cups?(ready?"WAITING FOR ROLL":prepared?"SHAKE OR TAP [A]":"SEALING CUPS"):state==Opening?"REVEALING":draft?(draft==61?"[A] CALL    [B] CANCEL":"[A] SEND    [B] CANCEL"):mine?"HOLD [B] TO SPEAK":"WAITING",122,13,0xcef9);
  }
  if(fairLink)seal(11,12);
  screen.pushSprite(0,0);
}
static void status(){
  Serial.printf("bluff round=%d phase=%d mine=%d dice=%d/%d ready=%d/%d bid=%d draft=%d review=%d\n",roundNo,state,mine,me,them,ready,otherReady,bid,draft,review.value);
}
static void note(const char* msg){
  banner(msg,"LIAR'S DICE");delay(650);paint();
}
static void start(bool first){
  if(first){me=them=5;mine=leftPlayer;roundNo=0;}
  else mine=lost;
  review={};++roundNo;state=Cups;ready=otherReady=false;draft=bid=0;
  holds::reset();sides=6;countDice=me;keep=0;rolling=shaking=braking=false;
  frontDown=false;layout=0;fresh=armed=true;showReadyAt=0;quiet=millis();gate.clear();
  for(auto& v:dice)v=1;
  memset(other,0,sizeof other);prepare();
  paint();status();
}
static void rolled(bool remote){
  if(remote)otherReady=true;
  else {ready=true;Packet p={};p.kind=Ready;p.n=roundNo;emit(p);}
  if(ready&&otherReady)state=Bidding;
  paint();status();
}
static void resolve(bool challenger){
  matches=0;
  for(int i=0;i<me;i++)matches+=dice[i]==face(bid);
  for(int i=0;i<them;i++)matches+=other[i]==face(bid);
  lost=challenger==(matches>=qty(bid));
  if(lost)--me;else --them;
  state=Review;revealAt=millis();draft=0;
  sound(lost?330:1320,115);paint();status();
  Serial.printf("bluff found=%d lost=%d\n",matches,lost);
}
static void proofRx(Packet p){
  if(p.turn!=current.turn||p.n!=roundNo)return;
  auto data=reinterpret_cast<uint8_t*>(&p)+4;
  if(p.kind==210&&!committed&&state==Cups){
    memcpy(peerCommit,data,16);committed=true;
    esp_fill_random(blind,16);proof(211,blind);
  }else if(p.kind==211&&committed&&!prepared&&state==Cups){
    memcpy(peerBlind,data,16);derive(seed,peerBlind,leftPlayer,hand);prepared=true;
    Serial.println("bluff sealed");paint();
  }else if(p.kind==212&&!review.value&&prepared&&bid&&(state==Opening||(state==Bidding&&!mine))){
    uint8_t digest[32];commit(data,!leftPlayer,digest);
    if(memcmp(digest,peerCommit,16)){leave("BAD PROOF");return;}
    derive(data,blind,!leftPlayer,other);
    Serial.println("bluff proof verified");
    if(state!=Opening)proof(212,seed);
    resolve(state==Opening);
  }
}
static bool legal(int k){return k>bid&&k<=6*(me+them);}
static void receive(Packet p){
  if(!accept(p)||p.n!=roundNo)return;
  if(p.kind==Ready&&state==Cups){rolled(true);return;}
  if(state==Review&&p.kind==Next){start(!me||!them);return;}
  if(state==Bidding&&!mine&&p.kind==Raise&&review.begin(false,p.d,bid,me+them)){
    draft=0;checkAt=millis();sound(1047,65);paint();status();return;
  }
  if(state==Bidding&&(p.kind==Heard||p.kind==RetryBid)&&review.finish(true,p.d,p.kind==Heard,bid,mine)){
    if(p.kind==Heard){sound(1319,60);paint();}
    else{sound(360,70);note("SAY AGAIN");}
    status();return;
  }
}
static void propose(int k){
  if(review.value){paint();return;}
  if(state!=Bidding||!mine){note(state==Cups?"ROLL FIRST":"WAIT");return;}
  draft=0;
  if(!k){note("TRY AGAIN");return;}
  if(k==61&&!bid){paint("BID FIRST");return;}
  if(k!=61&&!legal(k)){
    paint(nextChoice()==61?"MAX BID REACHED":k<=bid?"BID TOO LOW":"TOO MANY DICE");
    return;
  }
  draft=k;paint();status();
}
static bool input(int c){
  if((!prepared||state==Opening)&&int32_t(millis()-cutoff)>=0){leave("CUP TIMEOUT");return true;}
  if(!prepared)return true;
  if(rolling)return false;
  bool a=M5.BtnA.wasPressed()||c=='A';
  bool b=M5.BtnB.wasSingleClicked()||c=='x';
  if(review.value){
    if(!review.outgoing&&millis()-checkAt>300&&(a!=b)){
      Packet p={};p.kind=a?Heard:RetryBid;p.n=roundNo;p.d=review.value;
      if(review.finish(false,p.d,a,bid,mine)){
        emit(p);sound(a?1319:440,55);paint();status();
      }
    }
    delay(2);return true;
  }
  if(state==Cups&&!ready){
    if(a)roll("cup");
    return false;
  }
  if(state==Review&&a&&millis()-revealAt>550){
    Packet p={};p.kind=Next;p.n=roundNo;emit(p);start(!me||!them);
  }else if(state==Bidding&&mine){
    if(b){draft=0;paint();}
    if(a){
      if(!draft){propose(nextChoice());return true;}
      int k=draft;draft=0;
      if(k==61){state=Opening;cutoff=millis()+9000;proof(212,seed);}
      else if(review.begin(true,k,bid,me+them)){Packet p={};p.kind=Raise;p.n=roundNo;p.d=k;emit(p);}
      paint();status();
    }
  }
  delay(2);return true;
}
}
