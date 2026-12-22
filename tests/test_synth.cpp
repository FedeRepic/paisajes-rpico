#include "../Pico_Paisajes/Patch.h"
#include "../Pico_Paisajes/Space.h"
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
  for(int topology=0;topology<3;topology++) for(int m=0;m<8;m++) {
    p.topology=topology; p.mix[0]=m; p.mix[1]=(m+1)%8; p.mix[2]=(m+2)%8;
    s.configure(p);
    for(int j=0;j<10000;j++) { int x=s.sample(); assert(x>=-16000&&x<=16000); nonzero+=x!=0; }
  }
  assert(nonzero>50000);
  for(int wave=9;wave<17;wave++) { p.v[0].wave=wave; p.v[0].lfoShape=(wave-9); p.mix[0]=6; s.configure(p); for(int i=0;i<2048;i++) { int v=s.sample(); assert(v>=-16000&&v<=16000); } }
  // Probar FM con dos voces reales, desde la fase hasta la salida del nodo.
  Synth fm;
  Params tone{};
  tone.v[0]={40,8,0,0,0,1,0}; tone.v[1]={49,1,0,0,0,1,0};
  tone.mix[0]=6;
  fm.configure(tone);
  for(int i=0;i<300;i++) fm.sample();
  int withMod=fm.node(4,0);
  tone.fmDepth=0; fm.configure(tone);
  assert(fm.node(4,0)==fm.voiceSample[0] && fm.node(4,0)!=withMod);
  assert(fm.combine(0,0,4)==0 && fm.combine(-128,-128,3)==127);
  assert(fm.combine(-50,50,2)==0 && fm.combine(-50,50,7)==50);
  // Con una sola voz, el bypass evita que una rama muda anule todo el árbol.
  tone.v[1].enabled=0; tone.bypass=1;
  for(int &node:tone.mix) node=3;
  fm.configure(tone);
  for(int i=0;i<400;i++) fm.sample();
  assert(fm.node(6,0)==fm.voiceSample[0] && fm.node(6,0)!=0);
  tone.bypass=0; fm.configure(tone); assert(fm.node(6,0)==0);
  tone.v[0].target=1; fm.configure(tone); fm.sample();
  assert(fm.voiceAmp[0]==32768);
  tone.v[0].enabled=0; tone.release=40; fm.configure(tone);
  for(int i=0;i<4000;i++) fm.sample();
  assert(fm.voiceGain[0]>0 && fm.voiceGain[0]<32768);
  for(int i=0;i<7000;i++) fm.sample();
  assert(fm.voiceGain[0]==0);
  p.transpose=0; s.configure(p); uint32_t base=s.increments[0];
  p.transpose=12; s.configure(p); assert(s.increments[0] >= base*2-2 && s.increments[0] <= base*2+2);
  for(int shape=0;shape<9;shape++) { s.p.v[0].lfoShape=shape; for(int i=0;i<100;i++) {int x=s.lfo(0); assert(x>=-128 && x<=127);} }
  Sequencer q;
  assert(q.tick(0,120,4)==4);
  assert(q.tick(2,120,1)==1);
  assert(q.steps[0]==1);
  for(int i=1;i<4000;i++) q.tick(2,120,0);
  assert(q.currentStep==1);
  q.tick(2,120,2); assert(q.steps[1]==2);
  q.clear(); for(int i=0;i<16;i++) assert(q.steps[i]==0);
  Patch patch;
  patch.reset();
  assert(patch.reg[SCENE]==ORBITA);
  patch.reg[5]=0; patch.reg[LEVEL]=44; patch.reg[TEMPO]=92;
  for(int mode=0;mode<3;mode++) {
    patch.scene(mode);
    int wet=patch.reg[SPACE];
    for(int trial=0;trial<128;trial++) {
      Patch before=patch;
      int lock=trial%3==0 ? 12 : trial%3==1 ? 26 : GRAPH;
      patch.chaos(lock);
      if(lock==12) for(int i=0;i<4;i++) assert(patch.reg[i*6]==before.reg[i*6]);
      if(lock==26) for(int i=24;i<=27;i++) assert(patch.reg[i]==before.reg[i]);
      assert(patch.reg[5]==0 && patch.reg[LEVEL]==44 && patch.reg[TEMPO]==92 && patch.reg[SPACE]==wet);
      auto sound=patch.params();
      if(mode!=LIBRE) {
        for(auto &voice:sound.v) assert(voice.wave!=7);
        for(int mix:sound.mix) assert(mix!=1 && mix!=4);
      }
      s.configure(sound);
      for(int i=0;i<4096;i++) {
        int x=s.sample(); assert(x>=-16000 && x<=16000);
      }
    }
  }
  // Exigir silencio real con las cuatro voces cerradas, incluso con XOR.
  Synth muted;
  Params quiet{};
  for(int &m:quiet.mix) m=4;
  quiet.volume=127; quiet.cutoff=127; quiet.resonance=127;
  muted.configure(quiet);
  for(int i=0;i<3200;i++) assert(muted.sample()==0);
  Space room;
  bool stereo=false;
  for(int i=0;i<4*Synth::FS;i++) {
    auto f=room.process(i==0 ? 12000 : 0,90);
    if(i>0 && f.left!=f.right) stereo=true;
    if(i>3*Synth::FS) assert(abs(f.left)<3 && abs(f.right)<3);
  }
  assert(stereo);
  for(int i=0;i<1000;i++) {
    int x=(i%2 ? 1 : -1)*i;
    auto f=room.process(x,0); assert(f.left==x && f.right==x);
  }
  puts("OK: 17 ondas, 9 LFO, 24 combinaciones de mezcla, gates, secuencia, 384 variaciones y ambiente");
}
