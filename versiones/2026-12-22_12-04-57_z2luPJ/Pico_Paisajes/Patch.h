#pragma once
#include "Synth.h"

// 0..23 son seis controles por voz. Se mantienen los índices de las páginas previas.
enum Page {
  MIX_FIRST=24, ROUTE=27, CUT=28, RES=29, DRIFT=30, LEVEL=31, GRAPH=32, RESET_PAGE=33,
  SHAPE_FIRST=34, SEQ_MODE=38, TEMPO=39, TRANSPOSE=40, EDIT_STEP=41, STEP_BITS=42,
  CLEAR_SEQ=43, FM_DEPTH=44, BYPASS_NODES=45, RELEASE_TIME=46, ATTACK_TIME=47,
  SPACE=48, SCENE=49, PAGE_COUNT=50
};
enum Scene { ORBITA, RADAR, LIBRE };

struct Patch {
  int reg[PAGE_COUNT]={};
  uint32_t seed=0x1978acdfu;
  unsigned pick(unsigned count) {
    seed ^= seed<<13; seed ^= seed>>17; seed ^= seed<<5;
    return seed%count;
  }
  void voice(int i,int pitch,int wave,int rate,int depth,int target,int shape) {
    int *r=reg+6*i;
    r[0]=pitch; r[1]=wave; r[2]=rate; r[3]=depth; r[4]=target;
    reg[SHAPE_FIRST+i]=shape;
  }
  void mix(int a,int b,int c,int route,int cutoff,int resonance,int fm) {
    reg[24]=a; reg[25]=b; reg[26]=c; reg[ROUTE]=route;
    reg[CUT]=cutoff; reg[RES]=resonance; reg[FM_DEPTH]=fm;
  }
  void scene(int style) {
    reg[SCENE]=style;
    // Conserva los gates, el volumen, el transporte y el patrón.
    if(style==ORBITA) {
      voice(0,42,8,13,5,0,1);
      voice(1,42,10,23,10,0,0);
      voice(2,54,15,30,97,1,1);
      voice(3,63,14,42,112,1,0);
      mix(0,0,0,1,79,43,24);
      reg[DRIFT]=26; reg[ATTACK_TIME]=43; reg[RELEASE_TIME]=44; reg[SPACE]=52;
    } else if(style==RADAR) {
      voice(0,39,8,36,94,1,0);
      voice(1,51,10,55,111,1,1);
      voice(2,82,8,95,110,1,8);
      voice(3,94,8,73,93,0,3);
      mix(0,6,0,1,107,56,88);
      reg[DRIFT]=9; reg[ATTACK_TIME]=8; reg[RELEASE_TIME]=15; reg[SPACE]=61;
    } else {
      const int pitch[]={54,61,69,75};
      for(int i=0;i<4;i++) voice(i,pitch[i],i%3,30+i*7,18+i*4,i%2,0);
      mix(0,3,0,1,75,35,127);
      reg[DRIFT]=reg[ATTACK_TIME]=reg[RELEASE_TIME]=reg[SPACE]=0;
    }
    reg[BYPASS_NODES]=0;
  }
  void reset() {
    for(int &v:reg) v=0;
    for(int i=0;i<4;i++) reg[6*i+5]=1;
    reg[LEVEL]=65; reg[TEMPO]=80; reg[TRANSPOSE]=24;
    scene(ORBITA);
  }
  // El encoder muestra una voz cada vez. Un bloqueo abarca las cuatro,
  // como en las páginas con cuatro potenciómetros del instrumento de referencia.
  static int group(int n) {
    if(n<24) return n%6;
    if(n<=ROUTE || n==FM_DEPTH) return 6;
    if(n==CUT || n==RES) return 7;
    if(n>=SHAPE_FIRST && n<SEQ_MODE) return 4;
    return -1;
  }
  void chaos(int selected) {
    int locked=group(selected);
    int before[PAGE_COUNT];
    for(int n=0;n<PAGE_COUNT;n++) before[n]=reg[n];
    if(reg[SCENE]==LIBRE) {
      for(int i=0;i<4;i++) {
        int *r=reg+6*i;
        r[0]=35+pick(54); r[1]=pick(17); r[2]=pick(90); r[3]=pick(80); r[4]=pick(2);
        reg[SHAPE_FIRST+i]=pick(9);
      }
      for(int n=24;n<27;n++) reg[n]=pick(8);
      reg[ROUTE]=pick(3); reg[CUT]=35+pick(80); reg[RES]=pick(85);
    } else {
      // Intervalos aproximados sobre la escala logarítmica de PITCH.
      static constexpr int sets[][4]={{0,0,12,21},{0,12,21,33},{0,5,12,21},
                                         {0,12,21,26},{0,9,12,21},{0,7,12,28}};
      static constexpr int smooth[]={8,2,10,15,14,16};
      const int *notes=sets[pick(6)];
      const int base=33+pick(21);
      const bool radar=reg[SCENE]==RADAR;
      voice(0,base,pick(3)==0?2:8,9+pick(24),3+pick(6),0,1);
      voice(1,base+notes[1],smooth[pick(6)],16+pick(32),7+pick(10),0,pick(2));
      if(radar) {
        int rate=78+pick(31);
        voice(0,base,8,29+pick(34),80+pick(45),1,pick(2));
        voice(1,base+12,smooth[pick(4)],43+pick(29),91+pick(37),1,pick(2));
        int carrier=base+notes[2]+20;
        int op=pick(5);
        voice(2,carrier,pick(2)?8:2,rate,100+pick(28),1,8);
        voice(3,carrier+5+pick(13),smooth[pick(4)],rate-22+pick(20),55+pick(60),0,1+pick(3));
        reg[25]=op<3?6:(op==3?3:0);
        reg[CUT]=99+pick(23); reg[RES]=38+pick(39);
        reg[FM_DEPTH]=47+pick(58);
      } else {
        voice(2,base+notes[2],smooth[pick(6)],19+pick(34),58+pick(66),1,pick(2));
        voice(3,base+notes[3],smooth[pick(6)],21+pick(39),70+pick(58),1,pick(2));
        static constexpr int op[]={0,0,0,6,3};
        reg[25]=op[pick(5)]; reg[CUT]=63+pick(38); reg[RES]=23+pick(39);
        reg[FM_DEPTH]=16+pick(22);
      }
      // Una pareja sostiene el fondo y la otra aporta movimiento.
      reg[24]=0; reg[26]=0; reg[ROUTE]=1;
    }
    if(locked>=0) for(int n=0;n<PAGE_COUNT;n++) if(group(n)==locked) reg[n]=before[n];
  }
  Params params() const {
    Params p{};
    for(int i=0;i<4;i++) {
      const int *r=reg+6*i;
      p.v[i]={r[0],r[1],r[2],r[3],r[4],r[5],reg[SHAPE_FIRST+i]};
    }
    for(int i=0;i<3;i++) p.mix[i]=reg[24+i];
    p.topology=reg[ROUTE]; p.cutoff=reg[CUT]; p.resonance=reg[RES];
    p.drift=reg[DRIFT]; p.volume=reg[LEVEL]; p.transpose=reg[TRANSPOSE]-24;
    p.attack=reg[ATTACK_TIME]; p.release=reg[RELEASE_TIME];
    p.bypass=reg[BYPASS_NODES]; p.fmDepth=reg[FM_DEPTH];
    return p;
  }
};
