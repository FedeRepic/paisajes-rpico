#pragma once
#include <stdint.h>
#include <math.h>

// Motor independiente del hardware; todos los parámetros se actualizan por bloques.
static const int8_t sineTable[256] = {
  0, 3, 6, 9, 12, 16, 19, 22, 25, 28, 31, 34, 37, 40, 43, 46,
  49, 51, 54, 57, 60, 63, 65, 68, 71, 73, 76, 78, 81, 83, 85, 88,
  90, 92, 94, 96, 98, 100, 102, 104, 106, 107, 109, 111, 112, 113, 115, 116,
  117, 118, 120, 121, 122, 122, 123, 124, 125, 125, 126, 126, 126, 127, 127, 127,
  127, 127, 127, 127, 126, 126, 126, 125, 125, 124, 123, 122, 122, 121, 120, 118,
  117, 116, 115, 113, 112, 111, 109, 107, 106, 104, 102, 100, 98, 96, 94, 92,
  90, 88, 85, 83, 81, 78, 76, 73, 71, 68, 65, 63, 60, 57, 54, 51,
  49, 46, 43, 40, 37, 34, 31, 28, 25, 22, 19, 16, 12, 9, 6, 3,
  0, -3, -6, -9, -12, -16, -19, -22, -25, -28, -31, -34, -37, -40, -43, -46,
  -49, -51, -54, -57, -60, -63, -65, -68, -71, -73, -76, -78, -81, -83, -85, -88,
  -90, -92, -94, -96, -98, -100, -102, -104, -106, -107, -109, -111, -112, -113, -115, -116,
  -117, -118, -120, -121, -122, -122, -123, -124, -125, -125, -126, -126, -126, -127, -127, -127,
  -127, -127, -127, -127, -126, -126, -126, -125, -125, -124, -123, -122, -122, -121, -120, -118,
  -117, -116, -115, -113, -112, -111, -109, -107, -106, -104, -102, -100, -98, -96, -94, -92,
  -90, -88, -85, -83, -81, -78, -76, -73, -71, -68, -65, -63, -60, -57, -54, -51,
  -49, -46, -43, -40, -37, -34, -31, -28, -25, -22, -19, -16, -12, -9, -6, -3,
};

struct VoiceParams { int pitch, wave, rate, depth, target, enabled; };
struct Params { VoiceParams v[4]; int mix[3], topology, cutoff, resonance, drift, volume; };
static inline int lim(int v,int lo,int hi) { return v<lo?lo:v>hi?hi:v; }
struct Synth {
  static constexpr int FS=32000;
  uint32_t phase[4]={}, lphase[4]={}, rng=0x1234abcd;
  int32_t low=0, band=0, dc=0, last=0;
  uint32_t increments[4]={}, lfoInc[4]={};
  Params p{};
  int8_t voiceSample[4]={};
  int32_t voiceGain[4]={};
  uint32_t rnd() { rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5; return rng; }
  void configure(const Params &q) {
    p=q;
    for(int i=0;i<4;i++) {
      // 0..127 corresponds approximately to 25..1600 Hz.
      float hz=25.0f*powf(64.0f,p.v[i].pitch/127.0f);
      increments[i]=hz*(4294967296.0f/FS);
      float lhz=0.025f*powf(400.0f,p.v[i].rate/127.0f);
      lfoInc[i]=lhz*(4294967296.0f/FS);
    }
  }
  int osc(uint32_t ph,int wave) {
    int x=ph>>24;
    switch(wave) {
      case 0: return x-128; // sierra
      case 1: return x<128 ? 127 : -128;
      case 2: return x<128 ? x*2-128 : 383-x*2;
      case 3: return x<64 ? 127 : -128;
      case 4: return ((x ^ (x<<1)) & 255)-128;
      case 5: return ((x * (x>>4 | 1)) & 255)-128;
      case 6: return x<128 ? (x*4 & 255)-128 : (x*2 & 255)-128;
      case 7: return int(rnd()>>24)-128;
      case 8: { // Tabla senoidal de 256 puntos, sin calculos de coma flotante por muestra.
        return sineTable[x];
      }
      default: return 0;
    }
  }
  int combine(int a,int b,int mode) {
    switch(mode) {
      case 0: return (a+b)/2;
      case 1: return ((a+b+128)&255)-128;
      case 2: return lim(a-b,-128,127);
      case 3: return (a*b)/128;
      case 4: return ((a+128)^(b+128))-128;
      case 5: { int z=(a+b)/2; return lim((z*3)-(z*z*z)/(128*128),-128,127); }
      default: return (a+b)/2;
    }
  }
  int16_t sample() {
    int v[4];
    for(int i=0;i<4;i++) {
      lphase[i]+=(uint32_t)lfoInc[i];
      int l=(int)(lphase[i]>>24); l=l<128 ? l*2-128 : 383-l*2;
      int depth=p.v[i].depth;
      int mod=p.v[i].target==0 ? l*depth/127 : 0;
      // pitch modulation is limited to about +/- 50% of the base frequency.
      int32_t delta=(int32_t)(increments[i]>>8)*mod;
      phase[i]+=(uint32_t)((int32_t)increments[i]+delta);
      int s=osc(phase[i],p.v[i].wave);
      if(p.v[i].target==1) s=s*(255+(l*depth/127))/383;
      // Short attack/release prevents clicks from the touch gates.
      int target=p.v[i].enabled ? 32768 : 0;
      if(voiceGain[i]<target) voiceGain[i]=lim(voiceGain[i]+205,0,target);
      else if(voiceGain[i]>target) voiceGain[i]=lim(voiceGain[i]-205,target,32768);
      v[i]=(s*voiceGain[i])/32768;
    }
    for(int i=0;i<4;i++) voiceSample[i]=(int8_t)v[i];
    int a;
    if(p.topology==0) a=combine(combine(combine(v[0],v[1],p.mix[0]),v[2],p.mix[1]),v[3],p.mix[2]);
    else if(p.topology==1) a=combine(combine(v[0],v[1],p.mix[0]),combine(v[2],v[3],p.mix[1]),p.mix[2]);
    else a=combine(v[0],combine(v[1],combine(v[2],v[3],p.mix[0]),p.mix[1]),p.mix[2]);
    // Fixed-point state-variable lowpass, deliberately constrained for stability.
    int f=100+p.cutoff*16; // Q14, max 0.13
    int damping=16384-(p.resonance*70); // Q14
    int32_t input=a*128;
    low += (f*band)>>14;
    int32_t high=input-low-((damping*band)>>14);
    band += (f*high)>>14;
    low=lim(low,-60000,60000); band=lim(band,-60000,60000);
    int out=lim(low,-18000,18000);
    // DC blocker; controls transients and asymmetric bitwise operations.
    int d=out-last+((dc*32600)>>15); last=out; dc=lim(d,-30000,30000);
    return (int16_t)lim((dc*p.volume)/200,-16000,16000);
  }
};
