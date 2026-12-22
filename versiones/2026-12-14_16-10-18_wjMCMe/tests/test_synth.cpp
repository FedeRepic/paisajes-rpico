#include "../Pico_Paisajes/Synth.h"
#include "../Pico_Paisajes/Sequencer.h"
#include <cassert>
#include <cstdio>

int main() {
  Synth s; Params p{};
  for(int i=0;i<4;i++) p.v[i]={50+i*7,i,30,40,i%2,1,0};
  p.cutoff=80; p.resonance=80; p.volume=80;
  assert(s.osc(0,8)==0 && s.osc(0x40000000u,8)==127);
  assert(s.osc(0x80000000u,8)==0 && s.osc(0xc0000000u,8)==-127);
  for(int wave=9;wave<17;wave++) {
    int lo=128,hi=-129;
    for(int i=0;i<256;i++) { int v=s.osc((uint32_t)i<<24,wave); if(v<lo)lo=v; if(v>hi)hi=v; }
    assert(lo<0 && hi>0 && hi-lo>100);
    if(wave>9) { bool differs=false; for(int i=0;i<256;i++) if(akwftables[wave-9][i]!=akwftables[wave-10][i]) differs=true; assert(differs); }
  }
  p.v[0].wave=8;
  int nonzero=0;
  for(int topology=0;topology<3;topology++) for(int m=0;m<7;m++) {
    p.topology=topology; p.mix[0]=m; p.mix[1]=(m+1)%7; p.mix[2]=(m+2)%7;
    s.configure(p);
    for(int j=0;j<10000;j++) { int x=s.sample(); assert(x>=-16000&&x<=16000); nonzero+=x!=0; }
  }
  assert(nonzero>50000);
  for(int wave=9;wave<17;wave++) { p.v[0].wave=wave; p.v[0].lfoShape=(wave-9); p.mix[0]=6; s.configure(p); for(int i=0;i<2048;i++) { int v=s.sample(); assert(v>=-16000&&v<=16000); } }
  // A nonzero modulator changes a sine carrier in an FM node.
  Synth fm; fm.p.v[0].wave=8; fm.p.v[1].wave=1;
  fm.voiceAmp[0]=32768; fm.voiceAmp[1]=0;
  fm.phase[0]=0; fm.phase[1]=0; fm.nodeLeft[0]=0; fm.nodeRight[0]=1; fm.p.mix[0]=6;
  int noMod=fm.node(4,0); fm.voiceAmp[1]=32768; int withMod=fm.node(4,0);
  assert(noMod==0 && withMod!=noMod);
  p.transpose=0; s.configure(p); uint32_t base=s.increments[0];
  p.transpose=12; s.configure(p); assert(s.increments[0] >= base*2-2 && s.increments[0] <= base*2+2);
  for(int shape=0;shape<8;shape++) { s.p.v[0].lfoShape=shape; for(int i=0;i<100;i++) {int x=s.lfo(0); assert(x>=-128 && x<=127);} }
  Sequencer q;
  assert(q.tick(0,120,4)==4);
  assert(q.tick(2,120,1)==1);
  assert(q.steps[0]==1);
  for(int i=1;i<4000;i++) q.tick(2,120,0);
  assert(q.currentStep==1);
  q.tick(2,120,2); assert(q.steps[1]==2);
  q.clear(); for(int i=0;i<16;i++) assert(q.steps[i]==0);
  puts("OK: ocho ondas AKWF, FM, LFO, transposicion, 21 mezclas y secuenciador");
}
