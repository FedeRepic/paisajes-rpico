#pragma once
#include <stdint.h>

// Ambiente opcional para el PCM5102. Cuatro retardos cruzados a 32 kHz,
// con difusión de entrada, matriz de Hadamard normalizada y absorción de agudos.
class Space {
  template<int N> struct Delay {
    int16_t data[N]={};
    int pos=0;
    int read() const { return data[pos]; }
    void write(int x) {
      data[pos]=int16_t(x>32767 ? 32767 : (x< -32767 ? -32767 : x));
      if(++pos==N) pos=0;
    }
    int diffuse(int x) {
      int y=read()-x/2;
      write(x+y/2);
      return y;
    }
  };
  Delay<353> pre1;
  Delay<601> pre2;
  Delay<1559> d0;
  Delay<1999> d1;
  Delay<2357> d2;
  Delay<2887> d3;
  int damp[4]={};
  int absorb(int i,int x) {
    damp[i]=(damp[i]*5+x*3)/8;
    return damp[i];
  }
  static int16_t mix(int dry,int wet,int level) {
    int y=dry+((wet-dry)*level)/256;
    return int16_t(y>20000 ? 20000 : (y< -20000 ? -20000 : y));
  }
public:
  struct Frame { int16_t left,right; };
  Frame process(int16_t dry,int level) {
    // A cero, la salida es exactamente la señal seca en ambos canales.
    int x=pre2.diffuse(pre1.diffuse(level ? dry/2 : 0));
    int a=absorb(0,d0.read()), b=absorb(1,d1.read());
    int c=absorb(2,d2.read()), d=absorb(3,d3.read());
    int ab=a+b, cd=c+d, uv=a-b, wz=c-d;
    d0.write(x+(ab+cd)*109/256);
    d1.write(-x+(uv+wz)*109/256);
    d2.write(x+(ab-cd)*109/256);
    d3.write(x+(uv-wz)*109/256);
    return {mix(dry,(a+b-c)/2,level),mix(dry,(b+c-d)/2,level)};
  }
};
