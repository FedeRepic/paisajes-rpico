#include <Arduino.h>
#include <Wire.h>
#include <I2S.h>
#include <math.h>
#include "Synth.h"
#include "Oled.h"
#include "Touch.h"
#include "Sequencer.h"

// EDITAR para que coincida con tu montaje. Números GPIO, no números de patilla.
constexpr int PIN_BCLK=10; // LRCLK es SIEMPRE BCLK+1 (GP11 aquí)
constexpr int PIN_DOUT=12;
constexpr int PIN_SDA=4, PIN_SCL=5;
constexpr int PIN_ENC_A=6, PIN_ENC_B=7, PIN_ENC_SW=8;
constexpr int OLED_ADDRESS=0x3c; // alternativa frecuente: 0x3d
constexpr int ENC_STEPS=4; // transiciones por detente: probar 2 si gira muy lento

I2S audio(OUTPUT, PIN_BCLK, PIN_DOUT);
Oled oled;
TouchPads touch;
uint32_t touchMask=0;
Synth synth;
Sequencer sequencer;
// Cada valor es atómico; audio toma una copia local por bloque.
int32_t shared[44];
// Instantaneas de audio por voz, publicadas desde el nucleo de audio.
int32_t scopeValues[4][32] = {};
bool screenOK=false;
int selection=0, encAcc=0, previousAB=0;
bool editing=false, lastButton=false, longDone=false;
uint32_t downAt=0, lastDraw=0, lastDrift=0;
int driftDirection[4]={1,-1,1,-1};
uint32_t uiRng=0x1978acdf;
uint32_t randomUI(){ uiRng^=uiRng<<13; uiRng^=uiRng>>17; uiRng^=uiRng<<5; return uiRng; }
int get(int n) { return __atomic_load_n(&shared[n],__ATOMIC_RELAXED); }
void put(int n,int v) { __atomic_store_n(&shared[n],v,__ATOMIC_RELAXED); }
// 0..23: 4 voices x 6 parameters; 24..33: global.
const char* voiceNames[]={"PITCH","WAVE","LFO RATE","LFO DEPTH","LFO TARGET","VOICE ON"};
const char* globalNames[]={"MIX 1","MIX 2","MIX 3","ROUTING","CUTOFF","RESONANCE","DRIFT","VOLUME","CHAOS","RESET"};
const char* waves[]={"SAW","SQUARE","TRIANGLE","PULSE","BITS 1","BITS 2","FOLD","NOISE","SINE","AK 02","AK 03","AK 05","AK 06","AK 09","AK 10","AK 13","AK 15"};
const char* mixes[]={"ADD","WRAP","SUB","RING","XOR","FOLD","FM"};
const char* lfoNames[]={"TRIANGLE","SINE","SAW UP","SAW DOWN","SQUARE","STAIRS","LOOP 8","RANDOM"};
const char* extraNames[]={"LFO SHAPE","LFO SHAPE","LFO SHAPE","LFO SHAPE","SEQ MODE","SEQ BPM","TRANSPOSE","EDIT STEP","STEP MASK","SEQ CLEAR"};
const char* seqModes[]={"OFF","PLAY","RECORD"};
int maxValue(int n) {
  if(n<24) { int k=n%6; return k==1?16:(k==4||k==5?1:127); }
  if(n<=26)return 6; if(n==27)return 2; if(n<=31)return 127;
  if(n<=33)return 0; if(n<=37)return 7; if(n==38)return 2;
  if(n==39)return 200; if(n==40)return 48; if(n==41||n==42)return 15; return 0;
}
int valueAt(int n) {
  return n==42 ? __atomic_load_n(&sequencer.steps[get(41)],__ATOMIC_RELAXED) : get(n);
}
void setValue(int n,int v) {
  if(n==42) __atomic_store_n(&sequencer.steps[get(41)],v,__ATOMIC_RELAXED);
  else put(n,v);
}

void resetPatch() {
  const int pitch[]={54,61,69,75};
  for(int i=0;i<4;i++){ int b=i*6; put(b,pitch[i]);put(b+1,i%3);put(b+2,30+i*7);put(b+3,18+i*4);put(b+4,i%2);put(b+5,1); }
  put(24,0);put(25,3);put(26,0);put(27,1);put(28,75);put(29,35);put(30,0);put(31,65);put(32,0);put(33,0);
  for(int i=34;i<38;i++) put(i,0);
  put(38,0);put(39,80);put(40,24);put(41,0);put(42,0);put(43,0); sequencer.clear();
}
void chaos() {
  for(int i=0;i<4;i++) { int b=i*6; put(b,35+randomUI()%54); put(b+1,randomUI()%17); put(b+2,randomUI()%90); put(b+3,randomUI()%80); put(b+4,randomUI()%2); put(b+5,1); }
  for(int i=24;i<27;i++) put(i,randomUI()%7); put(27,randomUI()%3); put(28,35+randomUI()%80); put(29,randomUI()%85);
}
void draw() {
  if(!screenOK) return;
  oled.clear();
  if(touch.calibrating()) {
    oled.text(0,2,"CALIBRANDO TACTIL");
    oled.text(0,16,"NO TOCAR",2);
    oled.show();
    return;
  }
  if(selection==32) {
    // Cuatro paneles: muestras reales de cada voz antes de mezcla y filtro.
    // La pantalla es mucho mas lenta que el audio, por lo que es una vista ilustrativa.
    for(int voice=0;voice<4;voice++) {
      int left=voice*32;
      for(int x=0;x<32;x++) { oled.pixel(left+x,0); oled.pixel(left+x,31); }
      for(int y=0;y<32;y++) { oled.pixel(left,y); oled.pixel(left+31,y); }
      int lastY=16;
      for(int x=1;x<31;x++) {
        int sample=__atomic_load_n(&scopeValues[voice][x],__ATOMIC_RELAXED);
        int y=lim(16-(sample*13)/128,2,29);
        int y0=y<lastY?y:lastY, y1=y>lastY?y:lastY;
        for(int py=y0;py<=y1;py++) oled.pixel(left+x,py);
        lastY=y;
      }
    }
    oled.show();
    return;
  }
  char title[23], label[23], value[23];
  if(selection<24) {
    snprintf(title,sizeof title,"VOZ %d",selection/6+1);
    snprintf(label,sizeof label,"%s",voiceNames[selection%6]);
  } else if(selection<34) { snprintf(title,sizeof title,"GLOBAL"); snprintf(label,sizeof label,"%s",globalNames[selection-24]); }
  else if(selection<38) { snprintf(title,sizeof title,"VOZ %d",selection-33); snprintf(label,sizeof label,"LFO SHAPE"); }
  else { snprintf(title,sizeof title,"GLOBAL"); snprintf(label,sizeof label,"%s",extraNames[selection-34]); }
  int v=valueAt(selection);
  if(selection==33) snprintf(value,sizeof value,"RESET");
  else if(selection==43) snprintf(value,sizeof value,"CLEAR");
  else if(selection>=34 && selection<=37) snprintf(value,sizeof value,"%s",lfoNames[v]);
  else if(selection==38) snprintf(value,sizeof value,"%s",seqModes[v]);
  else if(selection==39) snprintf(value,sizeof value,"%d",v+40);
  else if(selection==40) snprintf(value,sizeof value,"%d",v-24);
  else if(selection==41) snprintf(value,sizeof value,"%d",v+1);
  else if(selection<24 && selection%6==1) snprintf(value,sizeof value,"%s",waves[v]);
  else if(selection<24 && selection%6==4) snprintf(value,sizeof value,"%s",v?"VOLUME":"PITCH");
  else if(selection<24 && selection%6==5) snprintf(value,sizeof value,"%s",v?"ON":"OFF");
  else if(selection>=24 && selection<=26) snprintf(value,sizeof value,"%s",mixes[v]);
  else snprintf(value,sizeof value,"%d",v);
  oled.text(0,0,title); oled.text(104,0,editing?"EDIT":"");
  oled.text(0,8,label); oled.text(0,16,value,2);
  oled.show();
}

void setup() {
  resetPatch();
  pinMode(PIN_ENC_A,INPUT_PULLUP); pinMode(PIN_ENC_B,INPUT_PULLUP); pinMode(PIN_ENC_SW,INPUT_PULLUP);
  previousAB=(digitalRead(PIN_ENC_A)<<1)|digitalRead(PIN_ENC_B);
  Wire.setSDA(PIN_SDA); Wire.setSCL(PIN_SCL); Wire.begin(); Wire.setClock(400000);
  touch.begin();
  screenOK=oled.begin(OLED_ADDRESS);
  draw();
}
void setup1() {
  audio.setBitsPerSample(16); audio.setBuffers(8,128);
  if(!audio.begin(Synth::FS)) { while(true) delay(1000); }
}
void loop1() {
  Params p{};
  for(int i=0;i<4;i++) { int b=i*6; p.v[i]={get(b),get(b+1),get(b+2),get(b+3),get(b+4),get(b+5),get(34+i)}; }
  for(int i=0;i<3;i++) p.mix[i]=get(24+i);
  p.topology=get(27);p.cutoff=get(28);p.resonance=get(29);p.drift=get(30);p.volume=get(31);p.transpose=get(40)-24;
  synth.configure(p);
  int8_t captured[4][32];
  int seqMode=get(38), bpm=get(39)+40;
  uint32_t touches=__atomic_load_n(&touchMask,__ATOMIC_RELAXED);
  for(int i=0;i<512;i++) {
    uint32_t gates=sequencer.tick(seqMode,bpm,touches);
    for(int voice=0;voice<4;voice++) synth.p.v[voice].enabled=p.v[voice].enabled ^ ((gates>>voice)&1u);
    int16_t s=synth.sample();
    if((i & 15)==0) for(int voice=0;voice<4;voice++) captured[voice][i/16]=synth.voiceSample[voice];
    audio.write(s); audio.write(s);
  }
  for(int voice=0;voice<4;voice++) for(int x=0;x<32;x++)
    __atomic_store_n(&scopeValues[voice][x],(int32_t)captured[voice][x],__ATOMIC_RELAXED);
}
void loop() {
  bool wasCalibrating=touch.calibrating();
  __atomic_store_n(&touchMask,touch.scan(millis()),__ATOMIC_RELAXED);
  if(wasCalibrating && !touch.calibrating()) lastDraw=0;
  static const int8_t table[16]={0,-1,1,0,1,0,0,-1,-1,0,0,1,0,1,-1,0};
  int ab=(digitalRead(PIN_ENC_A)<<1)|digitalRead(PIN_ENC_B);
  encAcc+=table[(previousAB<<2)|ab]; previousAB=ab;
  if(encAcc>=ENC_STEPS||encAcc<=-ENC_STEPS) { int dir=encAcc>0?1:-1; encAcc=0;
    if(editing) setValue(selection,lim(valueAt(selection)+dir,0,maxValue(selection)));
    else selection=(selection+dir+44)%44;
    lastDraw=0;
  }
  bool pressed=!digitalRead(PIN_ENC_SW); uint32_t now=millis();
  if(pressed&&!lastButton) {downAt=now;longDone=false;}
  if(pressed&&!longDone&&now-downAt>1000) { chaos();longDone=true;editing=false;lastDraw=0; }
  if(!pressed&&lastButton&&!longDone&&now-downAt>25) {
    if(selection==32) chaos(); else if(selection==33) resetPatch(); else if(selection==43) sequencer.clear(); else editing=!editing; lastDraw=0;
  }
  lastButton=pressed;
  if(now-lastDrift>=100) { lastDrift=now; int amount=get(30);
    if(amount && randomUI()%128<(unsigned)amount) { int i=randomUI()%4, idx=i*6; int v=get(idx)+driftDirection[i];
      if(v<25||v>95 || randomUI()%30==0) {driftDirection[i]=-driftDirection[i];v=lim(v,25,95);} put(idx,v); }
  }
  if(lastDraw==0 || now-lastDraw>=(selection==32?120u:300u)) {lastDraw=now?now:1;draw();}
}
