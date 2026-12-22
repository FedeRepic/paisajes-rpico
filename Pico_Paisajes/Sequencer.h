#pragma once
#include <stdint.h>
// Four touch lanes; a set bit inverts the corresponding voice gate.
struct Sequencer {
  int32_t steps[16]={};
  int32_t currentStep=0;
  uint32_t elapsed=0;
  int previousMode=0;
  void clear() { for(int i=0;i<16;i++) __atomic_store_n(&steps[i],0,__ATOMIC_RELAXED); }
  uint32_t tick(int mode,int bpm,uint32_t touch) {
    if(mode==0) { previousMode=0; elapsed=0; __atomic_store_n(&currentStep,0,__ATOMIC_RELAXED); return touch; }
    if(previousMode==0) { elapsed=0; __atomic_store_n(&currentStep,0,__ATOMIC_RELAXED); }
    previousMode=mode;
    int step=__atomic_load_n(&currentStep,__ATOMIC_RELAXED);
    if(mode==2 && touch) __atomic_fetch_or(&steps[step],(int32_t)(touch & 15),__ATOMIC_RELAXED);
    uint32_t pattern=(uint32_t)__atomic_load_n(&steps[step],__ATOMIC_RELAXED);
    uint32_t duration=(32000u*60u)/(4u*(uint32_t)bpm);
    if(++elapsed>=duration) { elapsed=0; step=(step+1)&15; __atomic_store_n(&currentStep,step,__ATOMIC_RELAXED); }
    return pattern | touch;
  }
};
