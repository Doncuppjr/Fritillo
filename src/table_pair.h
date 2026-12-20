#pragma once
#include "authority.h"
#include "tinycrypt/ecc_dsa.h"
extern "C" {
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "sha/sha_core.h"
#include "esp_ota_ops.h"
}
namespace pairing {
enum Stage { OFF, BUMP, FIND, LINK, MATCH, WAIT, LIVE, VERIFY };
static Stage stage=OFF;
static bool started=false;
static uint32_t local=0,peer=0,deadline=0,first=0,last=0,found=0;
static uint16_t conn=BLE_HS_CONN_HANDLE_NONE,interval=0;
static bool reconnecting=false;
static ble_addr_t address={},self={};
static constexpr uint8_t prefix[]={2,1,6,27,0x21,0xe7,0x02,0x3c,0x9f,0xf4,0xb4,0x44,0xb0,0xab,0x46,0x27,0x98,0x8f,0xd3,0xb7,0x3a};
struct Event {
  int type,rc;
  uint16_t handle,dt;
  uint32_t id,target;
  ble_addr_t addr;
};
static QueueHandle_t inbox;
static int gap(ble_gap_event *e,void*){
  Event m={};m.type=e->type;
  switch(e->type){
    case BLE_GAP_EVENT_EXT_DISC:{
      auto& d=e->ext_disc;
      if(d.length_data!=31||!d.data||memcmp(d.data,prefix,sizeof prefix)||d.rssi<-83||d.rssi==127)return 0;
      memcpy(&m.id,d.data+21,4);memcpy(&m.dt,d.data+25,2);memcpy(&m.target,d.data+27,4);
      m.addr=d.addr;break;
    }
    case BLE_GAP_EVENT_CONNECT:m.handle=e->connect.conn_handle;m.rc=e->connect.status;break;
    case BLE_GAP_EVENT_DISCONNECT:m.handle=e->disconnect.conn.conn_handle;m.rc=e->disconnect.reason;break;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
      m.rc=e->passkey.params.action;m.id=e->passkey.params.numcmp;m.handle=e->passkey.conn_handle;break;
    case BLE_GAP_EVENT_ENC_CHANGE:m.rc=e->enc_change.status;m.handle=e->enc_change.conn_handle;break;
    default:return 0;
  }
  xQueueSend(inbox,&m,0);return 0;
}
static void host(void*){nimble_port_run();nimble_port_freertos_deinit();}
static void restore();
// A single ATT write fits the default 23-byte MTU. Identical firmware
// registers this service in the same order on both sides.
struct Packet {
  uint16_t turn;
  uint8_t kind,n,d,mask;
  int8_t keep;
  uint8_t game,a,b,v[8],extra[2];
};
static_assert(sizeof(Packet)<=20);
static Packet current;
static uint16_t handle;
static QueueHandle_t incoming;
static int access(uint16_t link,uint16_t,ble_gatt_access_ctxt *ctx,void*){
  struct Rx {Packet p;uint16_t link;};
  Rx r={};r.link=link;
  if(OS_MBUF_PKTLEN(ctx->om)!=sizeof(Packet)||
     os_mbuf_copydata(ctx->om,0,sizeof(Packet),&r.p))return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  return xQueueSend(incoming,&r,0)?0:BLE_ATT_ERR_INSUFFICIENT_RES;
}
static bool service(){
  static const ble_uuid128_t uuid=BLE_UUID128_INIT(0xe7,2,60,159,244,180,68,176,171,70,39,152,143,211,183,59);
  static const ble_uuid128_t data=BLE_UUID128_INIT(0xe7,2,60,159,244,180,68,176,171,70,39,152,143,211,183,60);
  static ble_gatt_chr_def ch[2]={};
  static ble_gatt_svc_def sv[2]={};
  ch[0].uuid=&data.u;ch[0].access_cb=access;ch[0].val_handle=&handle;
  ch[0].flags=BLE_GATT_CHR_F_WRITE_NO_RSP|BLE_GATT_CHR_F_WRITE_ENC|BLE_GATT_CHR_F_WRITE_AUTHEN;
  sv[0].type=BLE_GATT_SVC_TYPE_PRIMARY;sv[0].uuid=&uuid.u;sv[0].characteristics=ch;
  if(!incoming)incoming=xQueueCreate(12,sizeof(Packet)+2);
  return incoming&&!ble_gatts_count_cfg(sv)&&!ble_gatts_add_svcs(sv);
}
static void transmit(Packet p){
  if(stage!=LIVE&&stage!=VERIFY)return;
  int rc=ble_gattc_write_no_rsp_flat(conn,handle,&p,sizeof p);
  if(rc)Serial.printf("shared write error %d\n",rc);
}
static uint8_t firmware[32],session[32],nonce[16],remoteNonce[16],parts;
static bool official;
static uint32_t retryAt;
static void leave(const char*);
static uint8_t* body(Packet& p){return reinterpret_cast<uint8_t*>(&p)+4;}
static void message(int kind,const uint8_t* data){
  Packet p={};p.turn=current.turn;p.kind=kind;
  memcpy(body(p),data,16);transmit(p);
}
static bool signature(const uint8_t* key,const uint8_t* bytes,int n){
  uint8_t digest[32];
  esp_sha(SHA2_256,bytes,n,digest);
  return uECC_verify(key,digest,32,bytes+n,uECC_secp256r1())==1;
}
// ESP application digest covers the bootable image. The last 240 bytes
// of the app partition contain the separate signed release record.
static bool checkRelease(){
  auto app=esp_ota_get_running_partition();
  uint8_t rec[240],hash[32];
  if(!app||app->size<sizeof rec||esp_partition_read(app,app->size-sizeof rec,rec,sizeof rec)||
     memcmp(rec,"FRITFP01",8)||esp_partition_get_sha256(app,hash)!=ESP_OK||
     memcmp(hash,rec+16,32)||!signature(releaseRoot,rec,112)||!signature(rec+48,rec,176))return false;
  esp_sha(SHA2_256,rec,sizeof rec,firmware);
  Serial.printf("Fair Play signed release %02x%02x%02x%02x\n",firmware[0],firmware[1],firmware[2],firmware[3]);
  return true;
}
// Public transcript binds a pair to a release and fresh nonces. This is
// version agreement, not remote attestation or a proof of secret ownership.
static void response(bool left,uint8_t* result){
  uint8_t material[33];memcpy(material,session,32);material[32]=left;
  esp_sha(SHA2_256,material,sizeof material,result);
}
static void hello(){
  message(201,nonce);
  if(parts&1){uint8_t out[32];response(leftPlayer,out);message(202,out);}
  retryAt=millis()+450;
}
static void verifyBuild(){
  struct Rx {Packet p;uint16_t link;};
  Rx r;
  while(xQueueReceive(incoming,&r,0)){
    Packet p=r.p;
    if(r.link!=conn)continue;
    if(p.kind==201){
      if(!memcmp(body(p),nonce,16)||((parts&1)&&memcmp(body(p),remoteNonce,16))){leave("PAIR AGAIN");return;}
      if(!(parts&1)){
        memcpy(remoteNonce,body(p),16);
        uint8_t material[64];memcpy(material,firmware,32);
        memcpy(material+32,leftPlayer?nonce:remoteNonce,16);
        memcpy(material+48,leftPlayer?remoteNonce:nonce,16);
        esp_sha(SHA2_256,material,sizeof material,session);parts|=1;hello();
      }
    }else if(p.kind==202&&(parts&1)){
      uint8_t expected[32];response(!leftPlayer,expected);
      if(memcmp(body(p),expected,16)){leave("BUILD MISMATCH");return;}
      parts|=2;message(203,session);
    }else if(p.kind==203&&(parts&1)&&!memcmp(body(p),session,16))parts|=4;
    if(parts==7){
      stage=LIVE;fairLink=true;holds::reset();
      Serial.println("pair live encrypted=1 authenticated=1 bonded=0 release=match");
      sound(1319,100);banner("FAIR PLAY","RELEASE MATCH");
      seal(120,18);screen.pushSprite(0,0);delay(950);restore();return;
    }
  }
  if(int32_t(millis()-retryAt)>=0)hello();
}

#include "games.h"
namespace draw {
enum Step { Idle, NeedCommit, NeedSalt, NeedSeed, NeedReceipt, Verified };
static Step step;
static uint8_t seed[16],salt[16],commitment[16],receipt[32];
static uint32_t expires;
static Packet previous;
static bool busy(){return step!=Idle&&step!=Verified;}
static void reset(){previous={};step=Idle;}
static bool validHolds(const Packet& p){
  if(!p.mask)return true;
  return previous.n==p.n&&previous.d==p.d&&previous.keep==p.keep&&previous.game==p.game
    &&p.mask<(1<<p.n)-1;
}
// Both peers hash the same roll context, including who initiated it,
// the agreed game, previous held faces, scores and the session transcript.
static void hash(uint8_t tag,uint8_t block,uint8_t* out){
  uint8_t buf[88]={tag,block,uint8_t(leftPlayer!=following)};
  memcpy(buf+3,session,32);memcpy(buf+35,&current,10);
  for(int i=0;i<current.n;i++)if(current.mask&(1<<i))buf[45+i]=previous.v[i];
  memcpy(buf+53,seed,16);
  if(tag!=1)memcpy(buf+69,salt,16);
  esp_sha(SHA2_256,buf,sizeof buf,out);
}
static void calculate(){
  uint8_t bytes[32],block=0;
  int limit=256-256%current.d;
  for(int i=0;i<current.n;){
    hash(2,block++,bytes);
    for(int j=0;j<32&&i<current.n;j++){
      if(current.mask&(1<<i))current.v[i]=previous.v[i];
      else if(bytes[j]<limit)current.v[i]=1+bytes[j]%current.d;
      else continue;
      seq[i][7+i]=current.v[i];i++;
    }
  }
  hash(3,0,receipt);
}
static void start(bool remote){
  expires=millis()+3500;
  if(remote){step=NeedCommit;return;}
  step=NeedSalt;
  esp_fill_random(seed,16);
  uint8_t digest[32];hash(1,0,digest);
  transmit(current);message(204,digest);
}
static void receive(Packet& p){
  if(p.turn!=current.turn||gameMode==3)return;
  if(p.kind==204&&step==NeedCommit){
    memcpy(commitment,body(p),16);esp_fill_random(salt,16);
    step=NeedSeed;message(205,salt);
  }else if(p.kind==205&&step==NeedSalt){
    memcpy(salt,body(p),16);calculate();step=NeedReceipt;message(206,seed);
  }else if(p.kind==206&&step==NeedSeed){
    uint8_t digest[32];memcpy(seed,body(p),16);hash(1,0,digest);
    if(memcmp(digest,commitment,16)){leave("BAD PROOF");return;}
    calculate();message(207,receipt);step=Verified;
  }else if(p.kind==207&&step==NeedReceipt){
    if(memcmp(body(p),receipt,16)){leave("BAD RESULT");return;}
    step=Verified;
  }
  if(step==Verified)Serial.printf("fair turn=%u proof OK\n",current.turn);
}
}
static uint32_t heartbeat;
static void beginThrow(bool moving){
  if(stage!=LIVE||gameMode==3)return;
  uint16_t turn=current.turn+1;current={};current.turn=turn;current.kind=moving?2:1;
  current.n=countDice;current.d=sides;current.mask=holds::mask;current.keep=keep;
  current.game=gameMode;current.a=pointsA;current.b=pointsB;
  if(!draw::validHolds(current)){leave("RESET HOLDS");return;}
  following=false;heartbeat=millis();draw::start(false);
}

static void endGame(){
  pendingID=0;
  fairLink=false;draw::reset();
  if(rolling){rolling=shaking=false;fresh=armed=true;holds::reset();layout=0;}
  games::reset();
  if(bluffVoice){
    rolling=shaking=false;holds::reset();countDice=2;sides=6;keep=0;armed=fresh=true;layout=0;
    for(auto& v:dice)v=1;
    setVocabulary(false);
  }
  gameMode=0;
}
static void setGame(int mode,bool send){
  if(stage!=LIVE){banner("PAIR FIRST","SAY PAIR UP");delay(800);restore();return;}
  games::reset();draw::reset();
  if(bluffVoice!=(mode==3))setVocabulary(mode==3);
  gameMode=mode;pointsA=pointsB=0;pendingID=0;following=false;
  holds::reset();sides=6;countDice=2;keep=0;
  if(send){current={uint16_t(current.turn+1)};current.kind=4;current.game=mode;transmit(current);}
  Serial.printf("shared game %d\n",mode);
  if(mode==3){bluff::start(true);return;}
  rearm();banner(mode==1?"HIGH ROLL":mode==2?"SEVEN ELEVEN":"FREE ROLL",
    mode==1?(local<peer?"YOU LEFT":"YOU RIGHT"):mode==2?"3 HITS TO WIN":"SHARED");
  showReadyAt=millis()+1500;
}
static void sharedTick(){
  struct Rx {Packet p;uint16_t link;};
  Rx r;
  while(xQueueReceive(incoming,&r,0)){
    Packet p=r.p;
    if(r.link!=conn)continue;
    if(p.kind==201||p.kind==202){message(203,session);continue;}
    if(p.kind==203)continue;
    if(p.kind>=204&&p.kind<=207){
      draw::receive(p);if(stage!=LIVE)return;continue;
    }
    if(p.kind>=210){
      if(gameMode==3)bluff::proofRx(p);
      if(stage!=LIVE)return;
      continue;
    }
    if(p.game>3)continue;
    if(p.kind>=games::Ready){if(gameMode==3)bluff::receive(p);continue;}
    if((gameMode==3||p.game==3)&&p.kind!=4)continue;
    if(p.kind==3){
      if(following&&rolling&&shaking&&p.turn==current.turn&&lastTick<20){
        motionAt=millis();braking=false;
      }
      continue;
    }
    // Simultaneous starts have the same turn. Lower session ID wins.
    if(int16_t(p.turn-current.turn)<0||(p.turn==current.turn&&(following||local<peer)))continue;
    if(p.turn!=uint16_t(current.turn+1)&&!(p.turn==current.turn&&!following&&local>peer&&draw::step==draw::NeedSalt))continue;
    if(p.kind==4){current=p;rolling=false;setGame(p.game,false);continue;}
    if((p.kind!=1&&p.kind!=2)||!p.n||p.n>8||p.mask>=(1<<p.n)-1||
       !(p.d==4||p.d==6||p.d==8||p.d==10||p.d==12||p.d==20||(p.d==100&&p.n==1))||
       (p.keep&&(p.n!=2||p.d!=20))||(p.game&&(p.n!=2||p.d!=6||p.mask)))continue;
    if(p.game!=gameMode||!draw::validHolds(p)||p.a!=(finished()?0:pointsA)||p.b!=(finished()?0:pointsB)||
       (p.keep!=0&&p.keep!=1&&p.keep!=-1)){leave("RULE MISMATCH");return;}
    current=p;following=true;
    holds::reset();holds::mask=p.mask;pendingID=0;
    countDice=p.n;sides=p.d;keep=p.keep;armed=fresh=true;rolling=false;layout=0;
    for(int i=0;i<countDice;i++)dice[i]=holds::locked(i)?draw::previous.v[i]:1;
    roll("peer");shaking=p.kind==2;motionAt=millis();
    draw::start(true);
  }
  if(gameMode==3){games::pump();return;}
  if(draw::busy()&&int32_t(millis()-draw::expires)>=0){leave("NO PROOF");return;}
  if(rolling&&shaking&&!following&&lastTick<20&&millis()-motionAt<110&&millis()-heartbeat>=85){
    Packet p=current;p.kind=3;transmit(p);heartbeat=millis();
  }
}
static void landed(){
  if(gameMode==3){for(int i=0;i<countDice;i++)dice[i]=bluff::hand[i];rolling=false;bluff::rolled(false);return;}
  if(stage!=LIVE)return;
  for(int i=0;i<countDice;i++)dice[i]=current.v[i];
  draw::previous=current;draw::step=draw::Idle;
  if(gameMode==1){
    if(dice[0]>dice[1])pointsA++;
    if(dice[1]>dice[0])pointsB++;
  }else if(gameMode==2){
    if(total()==7||total()==11)pointsA++;else pointsB++;
  }
  Serial.printf("shared turn=%u game=%d score=%d-%d\n",current.turn,gameMode,pointsA,pointsB);
}
static bool boot(){
  if(started)return ble_hs_synced();
  if(!inbox)inbox=xQueueCreate(18,sizeof(Event));
  if(!inbox||nimble_port_init()!=ESP_OK)return false;
  // No bonding, no key distribution and no store callbacks. No peer NVS.
  ble_hs_cfg.sm_bonding=0;ble_hs_cfg.sm_mitm=1;ble_hs_cfg.sm_sc=1;
  ble_hs_cfg.sm_io_cap=BLE_SM_IO_CAP_DISP_YES_NO;
  ble_hs_cfg.sm_our_key_dist=ble_hs_cfg.sm_their_key_dist=0;
  if(!service())return false;
  nimble_port_freertos_init(host);started=true;
  for(int i=0;i<300&&!ble_hs_synced();i++)delay(10);
  return ble_hs_synced();
}
static void stopRF(){
  if(!started)return;
  if(ble_gap_disc_active())ble_gap_disc_cancel();
  if(ble_gap_ext_adv_active(0))ble_gap_ext_adv_stop(0);
  if(ble_gap_conn_active())ble_gap_conn_cancel();
}
static void restore(){
  gate.clear();quiet=millis();frontDown=false;
  holds::enabled=!armed&&!fresh&&countDice>1;
  if(!armed&&fresh)banner("HOLD [A]",modeName().c_str());else render();
}
static void leave(const char *why){
  endGame();following=false;stage=OFF;stopRF();
  if(conn!=BLE_HS_CONN_HANDLE_NONE)ble_gap_terminate(conn,BLE_ERR_REM_USER_CONN_TERM);
  conn=BLE_HS_CONN_HANDLE_NONE;peer=local=first=last=found=interval=0;address={};reconnecting=false;
  Serial.printf("pair off %s\n",why);
  banner(why,"SOLO");delay(850);restore();
}
static bool broadcast(){
  if(ble_gap_ext_adv_active(0))ble_gap_ext_adv_stop(0);
  uint8_t data[31];memcpy(data,prefix,21);
  memcpy(data+21,&local,4);memcpy(data+25,&interval,2);memcpy(data+27,&peer,4);
  ble_gap_ext_adv_params p={};
  p.connectable=p.scannable=p.legacy_pdu=1;
  p.primary_phy=p.secondary_phy=1;p.own_addr_type=BLE_OWN_ADDR_RANDOM;
  p.itvl_min=48;p.itvl_max=64;p.channel_map=7;
  ble_gap_ext_adv_remove(0);
  int rc=ble_gap_ext_adv_configure(0,&p,nullptr,gap,nullptr);
  if(!rc)rc=ble_gap_ext_adv_set_addr(0,&self);
  if(!rc){
    auto buf=ble_hs_mbuf_from_flat(data,sizeof data);
    rc=buf?ble_gap_ext_adv_set_data(0,buf):BLE_HS_ENOMEM;
  }
  if(!rc)rc=ble_gap_ext_adv_start(0,0,0);
  if(rc)Serial.printf("pair adv rc=%d\n",rc);
  return !rc;
}
static void discover(){
  found=0;
  stage=FIND;deadline=millis()+(reconnecting?25000:1700);
  ble_gap_ext_disc_params scan={};scan.passive=1;scan.itvl=48;scan.window=40;
  int rc=ble_gap_ext_disc(BLE_OWN_ADDR_RANDOM,0,0,0,0,0,&scan,nullptr,gap,nullptr);
  Serial.printf("pair scan rc=%d dt=%d\n",rc,interval);
  if(rc||!broadcast()){leave("RADIO ERROR");return;}
  banner(reconnecting?"RECONNECT":"CHECKING","[B] CANCEL");
}
static void ready(){
  stopRF();stage=BUMP;peer=first=interval=found=0;last=millis();deadline=last+45000;
  banner("BUMP TWICE","[B] CANCEL");
  Serial.println("pair ready");
}
static void start(){
  frontDown=false;showReadyAt=0;gate.clear();
  if(stage==LIVE){banner("PAIRED","SAY LEAVE TABLE");delay(800);restore();return;}
  banner("PAIR UP","STARTING");
  if(!boot()){leave("BLE ERROR");return;}
  self={};
  if(ble_hs_id_gen_rnd(0,&self)||ble_hs_id_set_rnd(self.val)){leave("ADDRESS ERROR");return;}
  do{local=esp_random();}while(!local);
  reconnecting=false;ready();
}
static void hit(uint32_t t){
  if(stage!=BUMP||t-last<180)return;
  last=t;
  if(!first||t-first>1200){
    first=t;Serial.println("pair tap 1");
    prompt::bumps(true);screen.pushSprite(0,0);return;
  }
  interval=t-first;first=0;discover();
}
static void compare(uint32_t value){
  char digits[8];snprintf(digits,sizeof digits,"%06u",unsigned(value));
  prompt::felt();label("SAME CODE?",120,19,2,0xc71a);
  typeface::draw(digits,120,64,10,224,42,yellow,true);
  label("[A] YES    [B] NO",120,114,2,0xffff);screen.pushSprite(0,0);
  stage=MATCH;deadline=millis()+28000;Serial.println("pair compare");
}
static void event(const Event& m){
  if(m.type==BLE_GAP_EVENT_EXT_DISC){
    if(stage!=FIND||!m.id||m.id==local||(m.target&&m.target!=local))return;
    if(reconnecting){
      if(m.id!=peer||m.target!=local||m.dt)return;
    }else if(!m.dt||abs(int(m.dt)-int(interval))>95)return;
    if(peer&&peer!=m.id){leave("TRY AGAIN");return;}
    if(!found){
      found=millis();peer=m.id;address=m.addr;
      if(!broadcast()){leave("BLE ERROR");return;}
    }
    // Give other candidates time to appear. The smaller session ID initiates.
    if(m.target==local&&millis()-found>330&&local<peer){
      stopRF();stage=LINK;deadline=millis()+9000;
      int rc=ble_gap_ext_connect(BLE_OWN_ADDR_RANDOM,&address,6000,1,nullptr,nullptr,nullptr,gap,nullptr);
      Serial.printf("pair connecting rc=%d\n",rc);
      if(rc)leave("RETRY");
    }
    return;
  }
  if(m.type==BLE_GAP_EVENT_CONNECT){
    if(m.rc){if(stage==LINK)leave("TRY AGAIN");return;}
    ble_gap_conn_desc d={};
    if((stage!=FIND&&stage!=LINK)||!found||ble_gap_conn_find(m.handle,&d)||
       memcmp(address.val,d.peer_ota_addr.val,6)||conn!=BLE_HS_CONN_HANDLE_NONE){
      ble_gap_terminate(m.handle,BLE_ERR_REM_USER_CONN_TERM);return;
    }
    conn=m.handle;stage=LINK;stopRF();deadline=millis()+10000;
    Serial.printf("pair connected role=%d\n",d.role);
    if(local<peer&&ble_gap_security_initiate(conn))leave("PAIR FAILED");
    return;
  }
  if(stage==OFF||conn==BLE_HS_CONN_HANDLE_NONE||m.handle!=conn)return;
  if(m.type==BLE_GAP_EVENT_DISCONNECT){
    conn=BLE_HS_CONN_HANDLE_NONE;
    Serial.printf("pair disconnect rc=%d\n",m.rc);
    if(stage==LIVE&&m.rc!=BLE_HS_HCI_ERR(BLE_ERR_REM_USER_CONN_TERM)){
      endGame();reconnecting=true;interval=0;discover();
    }else leave("DISCONNECTED");
  }else if(m.type==BLE_GAP_EVENT_PASSKEY_ACTION){
    if(stage==LINK&&m.rc==BLE_SM_IOACT_NUMCMP)compare(m.id);
    else leave("PAIR FAILED");
  }else if(m.type==BLE_GAP_EVENT_ENC_CHANGE){
    ble_gap_conn_desc d={};
    if(stage!=WAIT||m.rc||ble_gap_conn_find(conn,&d)||!d.sec_state.encrypted||
       !d.sec_state.authenticated||d.sec_state.bonded){leave("PAIR FAILED");return;}
    stage=VERIFY;reconnecting=false;current={};following=false;gameMode=0;leftPlayer=local<peer;
    banner("CHECKING","FIRMWARE");parts=0;deadline=millis()+12000;
    official=checkRelease();
    if(!official){leave("UNSIGNED");return;}
    esp_fill_random(nonce,16);hello();
  }
}
static bool awaiting(){return stage==LIVE&&gameMode!=3&&draw::busy();}
static bool tick(int c){
  if(c=='?')Serial.printf("signed=%d fair=%d proof=%d\n",official,fairLink,draw::step);
  if(inbox){
    Event msg;
    for(int i=0;i<18&&xQueueReceive(inbox,&msg,0);i++)event(msg);
  }
  if(c=='?')Serial.printf("pair stage=%d live=%d\n",stage,stage==LIVE);
  if(c=='X'&&stage!=OFF){leave("LEFT TABLE");return true;}
  if(stage==VERIFY)verifyBuild();
  if(stage==LIVE)sharedTick();
  if(stage==OFF||stage==LIVE)return false;
  uint32_t now=millis();
  if(M5.BtnB.wasPressed()){leave("CANCELLED");return true;}
  if(int32_t(now-deadline)>=0){
    if(stage==FIND&&!reconnecting){ready();return true;}
    leave("TIMED OUT");return true;
  }
  if(stage==BUMP){
    float x,y,z;
    if(first&&now-first>1200){first=0;banner("BUMP TWICE","[B] CANCEL");}
    if(c=='K')hit(now);
    else if(M5.Imu.getAccel(&x,&y,&z)){
      static float px,py,pz;
      float j=(x-px)*(x-px)+(y-py)*(y-py)+(z-pz)*(z-pz);
      px=x;py=y;pz=z;
      if(j>.22f&&fabsf(x*x+y*y+z*z-1)>.38f)hit(now);
    }
  }
  if(stage==MATCH&&M5.BtnA.wasPressed()){
    ble_sm_io input={};input.action=BLE_SM_IOACT_NUMCMP;input.numcmp_accept=1;
    stage=WAIT;deadline=now+29000;
    if(ble_sm_inject_io(conn,&input))leave("PAIR FAILED");
    else banner("WAITING","[B] CANCEL");
  }
  delay(2);return true;
}
}
