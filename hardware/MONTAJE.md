# Pico Paisajes · Montaje y primera prueba

[Inicio](../README.md) · [Manual de funcionamiento](../MANUAL.md) · [Asignación de pines en el firmware](../Pico_Paisajes/Pico_Paisajes.ino)

Este montaje usa una Raspberry Pi Pico original con RP2040, alimentada por USB. La Pico envía el audio digital al DAC. El sonido se escucha por las salidas analógicas izquierda y derecha del DAC.

## Materiales

| Cantidad | Componente | Qué comprobar |
|---:|---|---|
| 1 | Raspberry Pi Pico o Pico H | Primera generación, RP2040. Para protoboard necesitás las dos tiras de pines soldadas. |
| 1 | Módulo DAC PCM5102A | Entrada I²S, salida estéreo de línea y, para el cableado de esta guía, entrada `VIN` que admita 5 V. |
| 1 | Pantalla OLED SSD1306 de 128 × 32 | I²C de cuatro pines, compatible con 3,3 V. Dirección predeterminada `0x3C`. |
| 1 | Encoder incremental mecánico con pulsador | Salidas A, B y SW. Sirve un módulo con lógica de 3,3 V o un encoder sin placa. |
| 4 | Resistencias de **1 MΩ** | Una por voz. Cada resistencia vale un millón de ohmios. |
| 4 | Electrodos conductores | Pueden ser pequeñas láminas de cobre, separadas entre sí sobre una base aislante. |
| 1 juego | Protoboard o placa de montaje y cables cortos | Usá una masa común para todos los módulos. |
| 1 | Cable micro-USB de datos | Sirve para cargar el firmware y alimentar la Pico. |
| 1 | Cable de audio y equipo con entrada de línea | Por ejemplo, un mezclador o un par de monitores activos. |

## Antes de cablear

Desconectá el USB y el equipo de audio. Mirá la Pico desde el lado de los componentes con el USB hacia arriba. Las patillas de la izquierda van de 1 a 20 de arriba abajo. Las de la derecha van de 40 a 21 en el mismo sentido. **GP4 corresponde a la patilla 6.** Usá el [plano oficial de pines de Raspberry Pi](https://datasheets.raspberrypi.com/pico/Pico-R3-A4-Pinout.pdf) para comprobar la orientación.

> **Los GPIO trabajan a 3,3 V.** No les apliques 5 V. La patilla 36 entrega 3,3 V regulados. La 40 lleva los 5 V del USB y en este montaje solo se usa para la entrada de alimentación del módulo DAC compatible. Verificá la [alimentación de la Pico](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html#pin-functions) y los [niveles de los GPIO](https://pip-assets.raspberrypi.com/categories/610-raspberry-pi-pico/documents/RP-008307-DS-2-pico-datasheet.pdf#page=20).

## Pantalla y encoder

| Módulo | Terminal | Conexión en la Pico | Patilla física |
|---|---|---|---:|
| OLED | VCC / VDD | 3V3 OUT | 36 |
| OLED | GND | GND | 38 |
| OLED | SDA | GP4 | 6 |
| OLED | SCL / SCK | GP5 | 7 |
| Encoder en módulo | + / VCC | 3V3 OUT | 36 |
| Encoder | GND / común | GND | 8 |
| Encoder | CLK / A | GP6 | 9 |
| Encoder | DT / B | GP7 | 10 |
| Encoder | SW | GP8 | 11 |

Guiate por las etiquetas de cada módulo. El orden de VCC y GND puede cambiar. Las resistencias de subida de SDA y SCL deben ir a 3,3 V. Si la pantalla tiene dirección `0x3D`, cambiá `OLED_ADDRESS` y volvé a compilar. Una pantalla SPI o con otro controlador puede requerir cambios adicionales.

En un **encoder sin placa**, conectá el común de A y B a GND y los dos terminales del pulsador a GP8 y GND. Omití la fila de alimentación del módulo. El firmware activa las resistencias de subida internas de la Pico.

## DAC y salida de audio

| Terminal del DAC | Conexión en la Pico | Patilla física | Función |
|---|---|---:|---|
| VIN | VBUS, solo si el módulo admite 5 V | 40 | Alimentación desde USB |
| GND | GND | 13 | Masa común |
| SCK / MCLK | GND | 18 | Reloj interno mediante PLL |
| BCK / BCLK | GP10 | 14 | Reloj de bits |
| RCK / LCK / LRCK / WS | GP11 | 15 | Selección del canal izquierdo o derecho |
| DIN | GP12 | 16 | Datos de audio desde la Pico |

**El SCK del DAC y el SCK de la pantalla son señales distintas.** En este montaje, el DAC obtiene el reloj interno a partir de BCK. Algunos módulos ya llevan SCK a masa mediante un puente. Revisá el esquema de tu módulo antes de agregar otro cable.

La señal es I²S estéreo a 32 kHz y 16 bits por canal. En la configuración de [I²S de Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/i2s.html), LRCK ocupa el GPIO siguiente a BCK. Por eso el programa solo declara GP10 y GP12.

Los puentes dependen de la placa del DAC. Si el módulo expone los controles del PCM5102A, comprobá que `FMT` esté en nivel bajo para I²S y que `XSMT` esté en nivel alto para habilitar el sonido. Los 5 V de VIN requieren un módulo con regulación adecuada. **Nunca lleves VBUS directamente a las alimentaciones del chip ni a sus entradas lógicas.** Consultá las secciones 7, 8.3 y 9.3 de la [hoja de datos de Texas Instruments](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf).

Conectá L y R a entradas de línea con el volumen externo bajo. El [PCM5102A tiene salida de línea](https://www.ti.com/product/PCM5102A). Para usar auriculares o un parlante pasivo, intercalá el amplificador correspondiente. Si tenés una sola entrada mono, usá un canal y dejá el otro libre. No unas las salidas L y R entre sí.

## Cuatro contactos táctiles

Cada electrodo se conecta directamente a su GPIO. Desde ese **mismo punto** sale una resistencia de **1 MΩ a GND**. Las cuatro resistencias pueden compartir el extremo de masa, por ejemplo en la patilla 23. Mantené separados los cuatro extremos que van a los GPIO.

```text
Pico                       Cable corto
GP14 (19) -----+---------------------------- electrodo 1
               |
            [ 1 MΩ ]
               |
 GND (23) -----+
```

| Voz | GPIO | Patilla física | Resistencia independiente |
|---:|---|---:|---|
| 1 | GP14 | 19 | 1 MΩ de GP14 a GND |
| 2 | GP15 | 20 | 1 MΩ de GP15 a GND |
| 3 | GP16 | 21 | 1 MΩ de GP16 a GND |
| 4 | GP17 | 22 | 1 MΩ de GP17 a GND |

El firmware carga brevemente el electrodo y mide cuánto tarda en descargarse. El contacto cambia ese tiempo. La resistencia proporciona la descarga. Evitá conectar los electrodos a fuentes de tensión, chasis u otros equipos. Como el GPIO queda expuesto a descargas electrostáticas, podés probar una lámina aislante fina sobre cada contacto y recalibrar al encender. La sensibilidad depende de los materiales y del cableado.

## Primera puesta en marcha

1. **Sin alimentación**, revisá la polaridad de cada módulo, la masa común, las cuatro resistencias y la separación entre VBUS, 3V3 y GND. Si usás protoboard, verificá la continuidad de los rieles de alimentación.
2. Cargá el firmware siguiendo las [instrucciones del proyecto](../README.md). Mantené bajo el volumen del equipo de audio. Las cuatro voces arrancan encendidas.
3. Mientras veas `CALIBRANDO TACTIL` y `NO TOCAR`, dejá libres los cuatro electrodos. Cuando aparezca `PAISAJE` con `ORBITA`, subí el volumen lentamente.
4. Pulsá el encoder, girá hasta `RADAR` y volvé a pulsar. Deberías oír pulsos sobre un fondo grave. Si girás ahora, debería cambiar la página del menú.
5. Tocá cada electrodo por separado y mantenelo un instante. Con `VOICE ON` activado, la voz se desvanece al tocar y vuelve al soltar. Con la voz desactivada, el toque la hace sonar. Probá las cuatro voces antes de cerrar la caja.

## Diagnóstico

| Síntoma | Comprobación |
|---|---|
| No aparece `RPI-RP2` | Mantené BOOTSEL pulsado al conectar el USB. Probá un cable que permita transmitir datos. |
| Hay sonido y la OLED está en blanco | Verificá SSD1306, tamaño, dirección, SDA y SCL. El audio puede arrancar aunque falle la pantalla. |
| El encoder gira al revés o cambia muy lento | Con la alimentación desconectada, intercambiá A y B si el sentido es incorrecto. Si hacen falta dos pasos para avanzar una posición, probá `ENC_STEPS = 2` en lugar de 4 y recompilá. |
| La pantalla funciona pero hay silencio | Revisá `VOLUME`, voces activas, entrada de línea y masa. Comprobá después VIN, BCK, LRCK, DIN, SCK, FMT y XSMT en el DAC. |
| Los canales suenan iguales | En `SPACE = 0` ambos llevan la misma mezcla seca. Subí `SPACE` y escuchá en estéreo. |
| Se activan voces solas o no detectan el toque | Verificá que cada resistencia vaya a masa, acortá los cables y separalos de los relojes de audio. Reiniciá sin tocar. El algoritmo y sus umbrales están en [Touch.h](../Pico_Paisajes/Touch.h). |
| Parece que el toque funciona al revés | Comprobá `VOICE ON` y detené el secuenciador con `SEQ MODE = OFF` para aislar la prueba. |

La respuesta de los contactos, el ruido de salida y la continuidad del audio en tiempo real se comprueban en el montaje físico. Para tocar, editar y grabar patrones, seguí el [manual de funcionamiento](../MANUAL.md).
