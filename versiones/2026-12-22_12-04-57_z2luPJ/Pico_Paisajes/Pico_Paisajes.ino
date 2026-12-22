#include <Arduino.h>
#include <Wire.h>
#include <I2S.h>
#include <math.h>
#include "Patch.h"
#include "Space.h"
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
Space room;
Patch controls;
int shared[PAGE_COUNT]={};
uint32_t generation=0;
int32_t scopeValues[4][32] = {};
bool screenOK=false;
int selection=SCENE, encAcc=0, previousAB=0;
bool editing=false, lastButton=false, longDone=false;
uint32_t downAt=0, lastDraw=0;
int get(int n) { return controls.reg[n]; }

// Un único escritor en el núcleo de interfaz. El núcleo de audio conserva su
// ajuste previo si se está publicando un conjunto nuevo de parámetros.
void publishPatch() {
  static uint32_t revision=0;
  __atomic_store_n(&generation,++revision,__ATOMIC_SEQ_CST);
  for(int i=0;i<PAGE_COUNT;i++) __atomic_store_n(&shared[i],get(i),__ATOMIC_RELAXED);
  __atomic_store_n(&generation,++revision,__ATOMIC_RELEASE);
}
bool readPatch(Patch &current) {
  static uint32_t previous=0;
  uint32_t stamp=__atomic_load_n(&generation,__ATOMIC_ACQUIRE);
  if(stamp==previous || (stamp&1)) return false;
  Patch candidate;
  for(int i=0;i<PAGE_COUNT;i++) candidate.reg[i]=__atomic_load_n(&shared[i],__ATOMIC_RELAXED);
  __atomic_thread_fence(__ATOMIC_ACQUIRE);
  if(stamp!=__atomic_load_n(&generation,__ATOMIC_RELAXED)) return false;
  current=candidate;
  previous=stamp;
  return true;
}
const char* voiceNames[]={"PITCH","WAVE","LFO RATE","LFO DEPTH","LFO TARGET","VOICE ON"};
const char* globalNames[]={"MIX 1","MIX 2","MIX 3","ROUTING","CUTOFF","RESONANCE","DRIFT","VOLUME","CHAOS","RESET"};
const char* waves[]={"SAW","SQUARE","TRIANGLE","PULSE","BITS 1","BITS 2","FOLD","NOISE","SINE","AK 02","AK 03","AK 05","AK 06","AK 09","AK 10","AK 13","AK 15"};
const char* mixes[]={"ADD","WRAP","SUB","RING","XOR","FOLD","FM","ABS"};
const char* lfoNames[]={"TRIANGLE","SINE","SAW UP","SAW DOWN","SQUARE","STAIRS","LOOP 8","RANDOM","DECAY"};
const char* extraNames[]={"LFO SHAPE","LFO SHAPE","LFO SHAPE","LFO SHAPE","SEQ MODE","SEQ BPM","TRANSPOSE","EDIT STEP","STEP MASK","SEQ CLEAR",
  "FM DEPTH","BYPASS","RELEASE","ATTACK","SPACE","PAISAJE"};
const char* sceneNames[]={"ORBITA","RADAR","LIBRE"};
const char* seqModes[]={"OFF","PLAY","RECORD"};
int maxValue(int n) {
  if(n<24) { int k=n%6; return k==1?16:(k==4||k==5?1:127); }
  if(n<=26) return 7;
  if(n>=SHAPE_FIRST && n<SEQ_MODE) return 8;
  switch(n) {
    case ROUTE: case SEQ_MODE: case SCENE: return 2;
    case TEMPO: return 200;
    case TRANSPOSE: return 48;
    case EDIT_STEP: case STEP_BITS: return 15;
    case BYPASS_NODES: return 1;
    case GRAPH: case RESET_PAGE: case CLEAR_SEQ: return 0;
    default: return 127;
  }
}
int valueAt(int n) {
  return n==STEP_BITS ? __atomic_load_n(&sequencer.steps[get(EDIT_STEP)],__ATOMIC_RELAXED) : get(n);
}
void setValue(int n,int v) {
  if(n==STEP_BITS) {
    __atomic_store_n(&sequencer.steps[get(EDIT_STEP)],v,__ATOMIC_RELAXED);
    return;
  }
  if(v==get(n)) return;
  if(n==SCENE) controls.scene(v);
  else controls.reg[n]=v;
  publishPatch();
}
void resetPatch() {
  controls.reset();
  publishPatch();
  sequencer.clear();
}
void chaos() {
  controls.chaos(selection);
  publishPatch();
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
  if(selection==SCENE) snprintf(value,sizeof value,"%s",sceneNames[v]);
  else if(selection==BYPASS_NODES) snprintf(value,sizeof value,"%s",v?"ON":"OFF");
  else if(selection==ATTACK_TIME || selection==RELEASE_TIME) snprintf(value,sizeof value,"%d MS",Synth::timeMs(v));
  else if(selection==33) snprintf(value,sizeof value,"RESET");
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
  while(!__atomic_load_n(&generation,__ATOMIC_ACQUIRE)) delay(1);
  audio.setBitsPerSample(16); audio.setBuffers(8,128);
  if(!audio.begin(Synth::FS)) { while(true) delay(1000); }
}
void loop1() {
  static Patch active;
  static Params p{};
  static int prevDry=0;
  bool changed=readPatch(active);
  if(changed) {
    p=active.params();
    synth.configure(p);
  }
  int8_t captured[4][32];
  int seqMode=active.reg[SEQ_MODE], bpm=active.reg[TEMPO]+40;
  int space=active.reg[SPACE], start=prevDry;
  uint32_t touches=__atomic_load_n(&touchMask,__ATOMIC_RELAXED);
  for(int i=0;i<512;i++) {
    uint32_t gates=sequencer.tick(seqMode,bpm,touches);
    for(int voice=0;voice<4;voice++) synth.p.v[voice].enabled=p.v[voice].enabled ^ ((gates>>voice)&1u);
    int dry=synth.sample();
    // Transición breve al cambiar la forma, escena o algoritmo.
    if(changed && i<128) dry=start+((dry-start)*i)/128;
    prevDry=dry;
    auto frame=room.process(int16_t(dry),space);
    if((i & 15)==0) for(int voice=0;voice<4;voice++) captured[voice][i/16]=synth.voiceSample[voice];
    if(!p.volume) frame={0,0};
    audio.write16(frame.left,frame.right);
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
    else selection=(selection+dir+PAGE_COUNT)%PAGE_COUNT;
    lastDraw=0;
  }
  bool pressed=!digitalRead(PIN_ENC_SW); uint32_t now=millis();
  if(pressed&&!lastButton) {downAt=now;longDone=false;}
  if(pressed&&!longDone&&now-downAt>1000) { chaos();longDone=true;editing=false;lastDraw=0; }
  if(!pressed&&lastButton&&!longDone&&now-downAt>25) {
    if(selection==32) chaos(); else if(selection==33) resetPatch(); else if(selection==43) sequencer.clear(); else editing=!editing; lastDraw=0;
  }
  lastButton=pressed;
  if(lastDraw==0 || now-lastDraw>=(selection==32?120u:300u)) {lastDraw=now?now:1;draw();}
}
