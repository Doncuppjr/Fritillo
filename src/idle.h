#pragma once
#include "idle_policy.h"
#include <esp_sleep.h>
#include <driver/gpio.h>

namespace idle {
static IdlePolicy timer;
static uint8_t light=150;
static bool consume=false;
static uint32_t releasedAt;
static void setLight(uint8_t target){
  if(target==light)return;
  if(!light)M5.Display.wakeup();
  light=target;
  if(target)M5.Display.setBrightness(target);
  else M5.Display.sleep();
  Serial.printf("idle brightness=%u\n",light);
}
static void touch(){
  timer.activity(millis());setLight(150);
}
static void eatPress(){
  consume=true;releasedAt=millis();frontDown=false;gate.clear();
  quiet=millis();holds::selector.clear();
}
static void sleepSolo(){
  // StickS3 KEY1 and KEY2 are both active-low with external pull-ups.
  esp_err_t rc=gpio_wakeup_enable(GPIO_NUM_11,GPIO_INTR_LOW_LEVEL);
  if(rc==ESP_OK)rc=gpio_wakeup_enable(GPIO_NUM_12,GPIO_INTR_LOW_LEVEL);
  if(rc==ESP_OK)rc=esp_sleep_enable_gpio_wakeup();
  if(rc==ESP_OK){
    M5.Speaker.stop();M5.Speaker.end();
    Serial.flush();rc=esp_light_sleep_start();
    M5.Speaker.begin();M5.Speaker.setVolume(115);
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  }
  gpio_wakeup_disable(GPIO_NUM_11);gpio_wakeup_disable(GPIO_NUM_12);
  touch();M5.update();eatPress();
  Serial.printf("idle wake rc=%d\n",int(rc));
}
static bool tick(int c){
  bool down=M5.BtnA.isPressed()||M5.BtnB.isPressed();
  bool button=down||M5.BtnA.wasPressed()||M5.BtnB.wasPressed();
  bool packet=(pairing::incoming&&uxQueueMessagesWaiting(pairing::incoming))||
              (pairing::inbox&&uxQueueMessagesWaiting(pairing::inbox));
  bool setup=pairing::stage!=pairing::OFF&&pairing::stage!=pairing::LIVE;
  if(!light&&button)eatPress();
  if(button||rolling||packet||setup||(c>0&&c!='?'))touch();
  if(consume){
    if(down)releasedAt=millis();
    if(millis()-releasedAt<550){delay(3);return true;}
    consume=false;
  }
  uint8_t next=timer.brightness(millis());
  if(next==0&&light!=0){
    setLight(0);
    if(pairing::stage==pairing::OFF){
      if(pairing::started&&nimble_port_stop()==0){
        delay(30);
        if(nimble_port_deinit()==ESP_OK){
          pairing::started=false;
          xQueueReset(pairing::inbox);xQueueReset(pairing::incoming);
        }
      }
      if(!pairing::started){sleepSolo();return true;}
    }
  }else setLight(next);
  if(c=='?')Serial.printf("idle level=%u elapsed=%lu\n",light,(unsigned long)(millis()-timer.last));
  if(!light&&c!='?'){delay(30);return true;}
  return false;
}
}
