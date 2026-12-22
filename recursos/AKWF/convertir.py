#!/usr/bin/env python3
"""Convertir ocho ciclos AKWF originales a tablas del sintetizador (sin dependencias)."""
import math
import pathlib
import struct
import wave

ROOT = pathlib.Path(__file__).resolve().parent
# Etiqueta, archivo original, rotacion aproximada en 64 partes, invertir polaridad.
SOURCES = [
    ('AK 02','AKWF_blended_0017.wav',43,False),
    ('AK 03','AKWF_0218.wav',44,False),
    ('AK 05','AKWF_1324.wav',15,True),
    ('AK 06','AKWF_blended_0031.wav',11,True),
    ('AK 09','AKWF_linear_0025.wav',18,True),
    ('AK 10','AKWF_0873.wav',15,False),
    ('AK 13','AKWF_1974.wav',44,False),
    ('AK 15','AKWF_1108.wav',20,False),
]

def convert(name, shift, invert):
    with wave.open(str(ROOT / name), 'rb') as w:
        assert w.getnchannels() == 1 and w.getsampwidth() == 2
        n = w.getnframes()
        data = struct.unpack('<%dh' % n, w.readframes(n))
    # Periodic linear resampling, phase rotation and optional sign inversion.
    out = []
    for i in range(256):
        pos = ((i / 256 + shift / 64) % 1) * n
        j = int(pos)
        v = data[j] + (data[(j+1) % n] - data[j]) * (pos-j)
        out.append(-v if invert else v)
    mean = sum(out) / len(out)
    out = [v-mean for v in out]
    peak = max(abs(v) for v in out)
    assert peak > 0
    return [max(-127,min(127,round(v*127/peak))) for v in out]

def main():
    path = ROOT.parent.parent / 'Pico_Paisajes' / 'AKWFTables.h'
    with path.open('w') as f:
        f.write('#pragma once\n#include <stdint.h>\n')
        f.write('// Adventure Kid Waveforms by Kristoffer Ekstrand, CC0-1.0.\n')
        f.write('// Originales, conversion y referencia: recursos/AKWF.\n')
        f.write('static const int8_t akwftables[8][256] = {\n')
        for label, name, shift, invert in SOURCES:
            f.write('  { // %s: %s\n' % (label,name))
            values=convert(name,shift,invert)
            for i in range(0,256,16):
                f.write('    '+', '.join(str(x) for x in values[i:i+16])+',\n')
            f.write('  },\n')
        f.write('};\n')
    print(path)
if __name__=='__main__': main()
