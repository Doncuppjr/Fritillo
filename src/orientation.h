#pragma once
namespace orientation {
// M5Unified reports right-handed axes with positive Z when the screen faces up.
// Record which signed horizontal axis points up when screen-right is down.
static int axis=2;
static bool pending=false;
static void load(){
  Preferences p;
  if(p.begin("fritillo",true)){
    int v=p.getInt("tiltAxis",2);
    if(v==1||v==-1||v==2||v==-2)axis=v;
    pending=p.getBool("tiltSetup",false);
    p.end();
  }
}
static void setPending(bool value){
  Preferences p;
  if(p.begin("fritillo",false)){p.putBool("tiltSetup",value);p.end();}
  pending=value;
}
static void apply(uint32_t now,float x,float y){
  switch(axis){
    case  1:tilt(now,x,-y);break;
    case -1:tilt(now,-x,y);break;
    case -2:tilt(now,-y,-x);break;
    default:tilt(now,y,x);break;
  }
}
static bool calibrate(){
  frontDown=false;
  int candidate=0,shown=-1;
  uint32_t since=millis();
  Serial.println("tilt setup: lower RIGHT end, A confirms");
  while(true){
    M5.update();
    float x,y,z;
    int key=Serial.available()?Serial.read():0;
    if(key=='x'||M5.BtnB.wasPressed()){
      setPending(false);Serial.println("tilt setup cancelled");return false;
    }
    if(M5.Imu.getAccel(&x,&y,&z)){
      float mag=x*x+y*y+z*z;
      int found=0;
      if(mag>.75f&&mag<1.25f){
        if(fabsf(x)>.65f&&fabsf(y)<.40f)found=x>0?1:-1;
        if(fabsf(y)>.65f&&fabsf(x)<.40f)found=y>0?2:-2;
      }
      if(found!=candidate){candidate=found;since=millis();}
    }
    bool steady=candidate&&millis()-since>320;
    if(shown!=int(steady)){
      shown=steady;
      screen.fillScreen(bg);
      label("RIGHT END DOWN",120,23,2,0xffba);
      screen.fillRoundRect(28,59,160,10,5,steady?0x5ff9:yellow);
      screen.fillTriangle(179,41,179,87,218,64,steady?0x5ff9:yellow);
      label(steady?"PRESS [A] TO SAVE":"TILT AND HOLD",120,108,2,steady?0x5ff9:yellow);
      screen.pushSprite(0,0);
      Serial.printf("cal ready=%d axis=%d\n",steady,candidate);
    }
    if(steady&&M5.BtnA.wasPressed()){
      Preferences p;
      if(p.begin("fritillo",false)){
        bool ok=p.putInt("tiltAxis",candidate)==sizeof(int);
        p.end();
        if(ok){
          axis=candidate;setPending(false);
          Serial.printf("saved axis=%d\n",axis);
          sound(1450,80);banner("SAVED","TILT TO SELECT");
          while(M5.BtnA.isPressed()){delay(10);M5.update();}
          delay(450);return true;
        }
      }
      banner("SAVE FAILED","PRESS [B]");shown=-1;delay(900);
    }
    delay(12);
  }
}
}
