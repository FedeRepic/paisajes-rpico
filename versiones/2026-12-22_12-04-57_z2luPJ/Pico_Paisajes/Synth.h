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
struct Params { VoiceParams v[4]; int mix[3], topology, cutoff, resonance, drift, volume, transpose;
  int attack=0, release=0, bypass=0, fmDepth=127; };
static inline int lim(int v,int lo,int hi) { return v<lo?lo:v>hi?hi:v; }
struct Synth {
  static constexpr int FS=32000;
  uint32_t phase[4]={}, lphase[4]={}, rng=0x1234abcd;
  int32_t low=0, band=0, dcQ14=0;
  int32_t envelope[4]={}, attackStep=0, releaseStep=0;
  int pitchDepth[4]={}, tremolo[4]={}, fmScale=0, filterF=0, damping=0;
  uint32_t motionSeed=0x68934a1du, motionClock=0;
  int driftQ[4]={}, driftTarget[4]={}, driftTime[4]={};
  uint32_t increments[4]={}, lfoInc[4]={};
  Params p{};
  int8_t voiceSample[4]={};
  int32_t voiceGain[4]={};
  int lfoHeld[4]={}, lfoHistory[4][8]={}, lfoIndex[4]={}, lastShape[4]={-1,-1,-1,-1};
  int voiceAmp[4]={}, nodeLeft[3]={}, nodeRight[3]={};
  uint32_t rnd() { rng ^= rng<<13; rng ^= rng>>17; rng ^= rng<<5; return rng; }
  // Envolventes lineales en Q23. El control favorece los tiempos cortos.
  static int timeMs(int v) { return 5+(v*v*3)/16; }
  void configure(const Params &q) {
    p=q;
    attackStep=(1<<23)/(timeMs(p.attack)*(FS/1000));
    releaseStep=(1<<23)/(timeMs(p.release)*(FS/1000));
    fmScale=(8388608*p.fmDepth)/127;
    filterF=64+((p.cutoff*p.cutoff*5)>>4);
    damping=16384-p.resonance*70;
    static const int left[][3]={{0,4,5},{0,2,4},{2,1,0}};
    static const int right[][3]={{1,2,3},{1,3,5},{3,4,5}};
    for(int n=0;n<3;n++) {
      nodeLeft[n]=left[p.topology][n]; nodeRight[n]=right[p.topology][n];
    }
    float transpose=powf(2.0f,p.transpose/12.0f);
    for(int i=0;i<4;i++) {
      const VoiceParams &v=p.v[i];
      float hz=19.0f*powf(1350.0f/19.0f,v.pitch/127.0f)*transpose;
      increments[i]=hz*(4294967296.0f/FS);
      lfoInc[i]=0.025f*powf(400.0f,v.rate/127.0f)*(4294967296.0f/FS);
      // Profundidad cuadrática para afinar vibratos de pocos cents.
      pitchDepth[i]=(v.target==0) ? v.depth*v.depth*16384/(127*127) : 0;
      tremolo[i]=(v.target==1) ? (v.depth*32768+63)/127 : 0;
    }
  }
  // Independiente del ruido y de Chaos. El centro sigue siendo el PITCH editado.
  void driftTick() {
    for(int i=0;i<4;i++) {
      if(--driftTime[i]<=0) {
        motionSeed^=motionSeed<<13; motionSeed^=motionSeed>>17; motionSeed^=motionSeed<<5;
        driftTime[i]=180+(motionSeed&511);
        driftTarget[i]=int(motionSeed>>22)-512;
      }
      int target=driftTarget[i]*p.drift*2;
      driftQ[i]+=(target-driftQ[i])/128;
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
      case 2: return a>b ? (a-b)/2 : 0; // resta rectificada
      case 3: return lim((a*b)/128,-128,127);
      case 4: return a^b; // operandos de 8 bits con signo, XOR(a,0) = a
      case 7: return (a>b ? a-b : b-a)/2;
      case 5: { int z=(a+b)/2; return lim((z*3)-(z*z*z)/(128*128),-128,127); }
      default: return (a+b)/2;
    }
  }
  int branchGain[7]={};
  int node(int id,uint32_t offset) {
    if(id<4) {
      // El ruido no tiene fase. No volver a sortearlo al mezclar la misma muestra.
      if(!offset || p.v[id].wave==7) return voiceSample[id];
      return (osc(phase[id]+offset,p.v[id].wave)*voiceAmp[id])/32768;
    }
    int n=id-4, left=nodeLeft[n], right=nodeRight[n];
    int b=node(right,offset);
    if(p.bypass && !branchGain[left]) return b;
    if(p.bypass && !branchGain[right]) return node(left,offset);
    bool pm=p.mix[n]==6;
    int a=node(left,offset+(pm ? uint32_t(b*fmScale) : 0u));
    int mixed=pm ? a : combine(a,b,p.mix[n]);
    if(p.bypass) {
      // Interpolar hacia la rama restante al terminar una envolvente.
      int weight=branchGain[left]-branchGain[right];
      if(weight>0) mixed+=((a-mixed)*weight)/32768;
      if(weight<0) mixed+=((mixed-b)*weight)/32768;
    }
    return mixed;
  }
  int lfo(int i) {
    uint32_t prev=lphase[i]; lphase[i]+=lfoInc[i];
    int shape=lim(p.v[i].lfoShape,0,8);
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
      case 8: { // Caída curva y entrada breve para pulsos suaves.
        if(x<4) return x*64-128;
        int y=(255-x)*(255-x)/248;
        return (y*y)/255-128;
      }
      default:return lfoHeld[i];
    }
  }
  int16_t sample() {
    if((motionClock++ & 127u)==0) driftTick();
    for(int i=0;i<4;i++) {
      int l=lfo(i);
      int deviation=(l*pitchDepth[i])/128+driftQ[i]/256;
      int32_t delta=(int32_t)(increments[i]>>15)*deviation;
      phase[i]+=increments[i]+uint32_t(delta);
      int env=envelope[i]+(p.v[i].enabled ? attackStep : -releaseStep);
      envelope[i]=lim(env,0,1<<23);
      voiceGain[i]=envelope[i]>>8;
      int amp=32768-((127-l)*tremolo[i])/255;
      voiceAmp[i]=(voiceGain[i]*amp)>>15;
      voiceSample[i]=(int8_t)((osc(phase[i],p.v[i].wave)*voiceAmp[i])/32768);
      branchGain[i]=voiceGain[i];
    }
    if(p.bypass) for(int n=0;n<3;n++) {
      int l=branchGain[nodeLeft[n]], r=branchGain[nodeRight[n]];
      branchGain[n+4]=l>r?l:r;
    }
    // Un solo pasabajos resonante tras el árbol de mezcla.
    int32_t input=node(6,0)*128;
    low=lim(low+((filterF*band)>>14),-60000,60000);
    int32_t high=input-low-((damping*band)>>14);
    band=lim(band+((filterF*high)>>14),-60000,60000);
    // Eliminar continua después de las operaciones asimétricas, antes de limitar.
    int d=low-(dcQ14>>14);
    dcQ14+=d*32;
    return (int16_t)lim((d*p.volume)/200,-16000,16000);
  }
};
