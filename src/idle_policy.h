#pragma once
#include <stdint.h>
struct IdlePolicy {
  uint32_t last=0;
  static constexpr uint8_t level(uint32_t ms){
    return ms>=300000?0:ms>=60000?20:ms>=5000?84:150;
  }
  uint8_t brightness(uint32_t now)const{return level(now-last);}
  void activity(uint32_t now){last=now;}
};
