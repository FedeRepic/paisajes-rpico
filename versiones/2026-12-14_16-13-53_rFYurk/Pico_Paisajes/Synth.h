#pragma once
#include <stdint.h>
#include <math.h>
#include "AKWFTables.h"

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

struct VoiceParams { int pitch, wave, rate, depth, target, enabled, lfoShape; };
struct Params { VoiceParams v[4]; int mix[3], topology, cutoff, resonance, drift, volume, transpose; };
static inline int lim(int v,int lo,int hi) { return v<lo?lo:v>hi?hi:v; }
struct Synth {
  static constexpr int FS=32000;
  uint32_t phase[4]={}, lphase[4]={}, rng=0x1234abcd;
  int32_t low=0, band=0, dc=0, last=0;
  uint32_t increments[4]={}, lfoInc[4]={};
  Params p{};
  int8_t voiceSample[4]={};
  int32_t voiceGain[4]={};
  int lfoHeld[4]={}, lfoHistory[4][8]={}, lfoIndex[4]={}, lastShape[4]={-1,-1,-1,-1};
  int voiceAmp[4]={}, nodeLeft[3]={}, nodeRight[3]={};
  uint32_t rnd() { rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5; return rng; }
  void configure(const Params &q) {
    p=q;
    for(int i=0;i<4;i++) {
      // 0..127 corresponds approximately to 25..1600 Hz.
      float hz=25.0f*powf(64.0f,p.v[i].pitch/127.0f)*powf(2.0f,p.transpose/12.0f);
      increments[i]=hz*(4294967296.0f/FS);
      float lhz=0.025f*powf(400.0f,p.v[i].rate/127.0f);
      lfoInc[i]=lhz*(4294967296.0f/FS);
    }
  }
  int osc(uint32_t ph,int wave) {
    int x=ph>>24;
    if(wave>=9 && wave<17) return akwftables[wave-9][x];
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
  int node(int id, uint32_t offset) {
    if(id<4) return (osc(phase[id]+offset,p.v[id].wave)*voiceAmp[id])/32768;
    int n=id-4;
    int b=node(nodeRight[n],offset);
    if(p.mix[n]==6) {
      // Phase modulation is the practical discrete-time equivalent of FM.
      uint32_t pm=(uint32_t)((int32_t)b * 8388608);
      return node(nodeLeft[n],offset+pm);
    }
    return combine(node(nodeLeft[n],offset),b,p.mix[n]);
  }
  int lfo(int i) {
    uint32_t prev=lphase[i]; lphase[i]+=lfoInc[i];
    int shape=lim(p.v[i].lfoShape,0,7);
    if(lastShape[i]!=shape) {
      if(shape==6) { for(int k=0;k<8;k++) lfoHistory[i][k]=int(rnd()>>24)-128; lfoIndex[i]=0; }
      if(shape==7) lfoHeld[i]=int(rnd()>>24)-128;
      lastShape[i]=shape;
    }
    if(lphase[i]<prev) {
      if(shape==6) lfoIndex[i]=(lfoIndex[i]+1)&7;
      if(shape==7) lfoHeld[i]=int(rnd()>>24)-128;
    }
    int x=lphase[i]>>24;
    switch(shape) {
      case 0:return x<128?x*2-128:383-x*2;
      case 1:return sineTable[x];
      case 2:return x-128;
      case 3:return 127-x;
      case 4:return x<128?127:-128;
      case 5:return ((x>>5)*36)-126;
      case 6:return lfoHistory[i][lfoIndex[i]];
      default:return lfoHeld[i];
    }
  }
  int16_t sample() {
    for(int i=0;i<4;i++) {
      int l=lfo(i);
      int depth=p.v[i].depth;
      int mod=p.v[i].target==0 ? l*depth/127 : 0;
      int32_t delta=(int32_t)(increments[i]>>8)*mod;
      phase[i]+=(uint32_t)((int32_t)increments[i]+delta);
      int target=p.v[i].enabled ? 32768 : 0;
      if(voiceGain[i]<target) voiceGain[i]=lim(voiceGain[i]+205,0,target);
      else if(voiceGain[i]>target) voiceGain[i]=lim(voiceGain[i]-205,target,32768);
      int amp=p.v[i].target==1 ? (255+(l*depth/127))*32768/383 : 32768;
      voiceAmp[i]=(voiceGain[i]*amp)/32768;
      voiceSample[i]=(int8_t)((osc(phase[i],p.v[i].wave)*voiceAmp[i])/32768);
    }
    if(p.topology==0) { nodeLeft[0]=0;nodeRight[0]=1;nodeLeft[1]=4;nodeRight[1]=2;nodeLeft[2]=5;nodeRight[2]=3; }
    else if(p.topology==1) { nodeLeft[0]=0;nodeRight[0]=1;nodeLeft[1]=2;nodeRight[1]=3;nodeLeft[2]=4;nodeRight[2]=5; }
    else { nodeLeft[0]=2;nodeRight[0]=3;nodeLeft[1]=1;nodeRight[1]=4;nodeLeft[2]=0;nodeRight[2]=5; }
    int a=node(6,0);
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
