// Prueba auditiva de los mismos generadores y el mismo ambiente que usa la Pico.
// Escribe PCM estéreo int16, 32 kHz, salida estándar. Uso: render [0|1|2] [dry].
#include "../Pico_Paisajes/Patch.h"
#include "../Pico_Paisajes/Space.h"
#include <cstdio>
#include <cstdlib>

int main(int argc,char **argv) {
  const int style=argc>1 ? std::atoi(argv[1]) : ORBITA;
  if(style<ORBITA || style>LIBRE) return 2;
  Patch control;
  control.reset(); control.scene(style);
  Synth synth;
  Space space;
  int prev=0;
  for(int part=0;part<5;part++) {
    if(part) control.chaos(SCENE);
    synth.configure(control.params());
    int start=prev;
    for(int i=0;i<5*Synth::FS;i++) {
      int dry=synth.sample();
      if(i<128) dry=start+((dry-start)*i)/128;
      prev=dry;
      auto f=space.process(int16_t(dry),argc>2 ? 0 : control.reg[SPACE]);
      const int16_t data[]={f.left,f.right};
      if(std::fwrite(data,sizeof(int16_t),2,stdout)!=2) return 1;
    }
  }
  return 0;
}
