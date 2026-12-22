#pragma once
#include <Arduino.h>
#include <hardware/gpio.h>

// Capacitive input: electrode on GPIO, external 1 MOhm from GPIO to GND.
// Charge high briefly, then count how long the electrode takes to discharge.
// The values are hardware dependent; calibrate at boot with hands away.
class TouchPads {
  static constexpr int N=4, REPEATS=8, LIMIT=1000;
  static constexpr uint32_t INTERVAL_MS=10, CAL_SAMPLES=100, DEBOUNCE_MS=30;
  const uint8_t pins[N]={14,15,16,17};
  uint32_t baseline[N]={}, sum[N]={};
  uint32_t since[N]={}, lastScan=0;
  bool candidate[N]={}, state[N]={};
  unsigned count=0;
  int measure(uint pin) {
    int total=0;
    for(int n=0;n<REPEATS;n++) {
      gpio_put(pin,1); gpio_set_dir(pin,GPIO_OUT);
      delayMicroseconds(3);
      gpio_set_dir(pin,GPIO_IN);
      int ticks=0;
      while(gpio_get(pin) && ticks<LIMIT) ticks++;
      total+=ticks;
    }
    return total;
  }
public:
  void begin() {
    for(int i=0;i<N;i++) { gpio_init(pins[i]); gpio_disable_pulls(pins[i]); gpio_set_dir(pins[i],GPIO_IN); }
  }
  bool calibrating() const { return count<CAL_SAMPLES; }
  uint32_t scan(uint32_t now) {
    uint32_t mask=0;
    if((uint32_t)(now-lastScan)<INTERVAL_MS) {
      for(int i=0;i<N;i++) if(state[i]) mask|=1u<<i;
      return mask;
    }
    lastScan=now;
    for(int i=0;i<N;i++) {
      uint32_t raw=(uint32_t)measure(pins[i]);
      if(calibrating()) { sum[i]+=raw; if(count==CAL_SAMPLES-1) baseline[i]=(sum[i]/CAL_SAMPLES)<<8; continue; }
      uint32_t base=baseline[i]>>8;
      // Hysteresis and minimum difference keep jitter from toggling the gate.
      uint32_t delta=state[i] ? max(8u,base/8) : max(12u,base/4);
      bool hit=raw>base+delta;
      if(hit!=candidate[i]) { candidate[i]=hit; since[i]=now; }
      if(candidate[i]!=state[i] && (uint32_t)(now-since[i])>=DEBOUNCE_MS) state[i]=candidate[i];
      if(!state[i] && !candidate[i]) baseline[i]=(baseline[i]*255u+(raw<<8))/256u;
      if(state[i]) mask|=1u<<i;
    }
    if(calibrating()) count++;
    return mask;
  }
};
