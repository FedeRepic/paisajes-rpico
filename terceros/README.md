# Componentes de terceros

[Inicio](../README.md) · [Compilación desde las fuentes](../COMPILAR.md)

Los avisos de esta carpeta corresponden a las dependencias indicadas.

| Componente | Fuente y atribución |
|---|---|
| Arduino-Pico 6.5.0 | [Código de Earle F. Philhower III y colaboradores](https://github.com/earlephilhower/arduino-pico/tree/6.5.0) y [texto de la licencia LGPL 2.1 incluido con el paquete](Arduino-Pico-LGPL-2.1.txt). El paquete aporta las bibliotecas Wire e I2S. |
| Raspberry Pi Pico SDK | [SDK de Raspberry Pi](https://github.com/raspberrypi/pico-sdk), distribuido con el paquete Arduino-Pico. [Aviso BSD de tres cláusulas](Pico-SDK-BSD.txt). |
| Adventure Kid Waveforms | [Colección de Kristoffer Ekstrand](https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE), [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Se incluyen los [ocho ciclos y detalles de su conversión](../recursos/AKWF/ORIGEN.md). |

Para reconstruir el firmware con cambios en los componentes, compilá el sketch con el paquete de placa correspondiente siguiendo la [guía de Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/install.html).
