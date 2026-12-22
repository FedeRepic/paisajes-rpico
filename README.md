# Pico Paisajes

Sintetizador de cuatro voces para **Raspberry Pi Pico original (RP2040)**. Un encoder controla la edición, cuatro superficies táctiles permiten tocar las voces y una OLED de 128 × 32 muestra los parámetros y la actividad de los osciladores. El audio sale por un DAC PCM5102A en estéreo a 32 kHz y 16 bits.

**[Descargar el firmware UF2](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/firmware/Pico_Paisajes.ino.uf2)** · **[Montaje y cableado](hardware/MONTAJE.md)** · **[Manual de funcionamiento](MANUAL.md)** · **[Escuchar ejemplos](audio/README.md)**

## Tres puntos de partida

| Paisaje | Sonido | Primera prueba |
|---|---|---|
| **ORBITA** | Graves sostenidos, batidos lentos y capas que aparecen y se desvanecen. | Mové `SPACE` entre 0 y 60 para escuchar el fondo en seco y con ambiente. |
| **RADAR** | Pulsos y barridos por encima de una pareja grave. | Tocá los contactos 1 y 2 juntos para aislar las dos voces agudas. |
| **LIBRE** | Mezclas digitales, ruido y cambios de timbre abruptos. | Bajá el volumen y generá variaciones con Chaos. |

El motor reúne 17 ondas, un LFO por voz, tres nodos de mezcla con ocho operaciones cada uno, tres rutas, filtro pasabajos resonante, envolventes y ambiente estéreo. Un secuenciador de 16 pasos permite grabar los contactos o programar cada paso con el encoder.

```mermaid
flowchart LR
    P["4 contactos + secuenciador"] --> V["4 voces · 4 LFO"]
    V --> M["3 nodos de mezcla"]
    M --> F["Filtro y volumen"]
    F --> S["SPACE"]
    S --> D["PCM5102A · L y R"]
    V --> O["OLED · 4 trazas"]
```

## Montar y cargar

1. Revisá la [lista de materiales y los pines físicos](hardware/MONTAJE.md). El montaje usa una OLED SSD1306 I²C, un encoder con pulsador, un módulo PCM5102A y cuatro electrodos, cada uno con su propia resistencia de 1 MΩ a masa.
2. Descargá [Pico_Paisajes.ino.uf2](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/firmware/Pico_Paisajes.ino.uf2). **Cargar el UF2 reemplaza el firmware instalado.** Guardá una copia de tu programa anterior si querés recuperarlo.
3. Con la Pico desconectada, mantené pulsado **BOOTSEL** mientras conectás el cable USB de datos. Soltalo cuando aparezca la unidad `RPI-RP2`. Copiá el UF2 a esa unidad. La placa se reinicia al terminar, como describe la [guía de Raspberry Pi](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html).
4. Mantené el volumen externo bajo y dejá libres los contactos mientras se calibran. Cuando aparezca `PAISAJE` con `ORBITA`, subí el volumen despacio. La fuente de sonido es la salida de línea del DAC.

### Conexiones de señal

| Módulo | GPIO en el orden indicado |
|---|---|
| OLED · SDA, SCL | GP4, GP5 |
| Encoder · CLK, DT, SW | GP6, GP7, GP8 |
| PCM5102A · BCK, LRCK, DIN | GP10, GP11, GP12 |
| Electrodos · voces 1 a 4 | GP14, GP15, GP16, GP17 |

Para alimentación, masas y SCK del DAC usá la [tabla de montaje completa](hardware/MONTAJE.md). La alimentación desde VBUS requiere un módulo DAC compatible con 5 V. La lógica de la Pico es de 3,3 V.

## Tocar

- **Girá** para recorrer parámetros. **Pulsá** para entrar o salir de `EDIT`. Mientras editás, el giro modifica el valor.
- **Mantené pulsado más de un segundo** para generar una variación de Chaos. Hacelo sobre `PITCH` para conservar las cuatro alturas base.
- **Tocá un electrodo** para invertir el estado de la voz. De fábrica las cuatro suenan. Si desactivás una con `VOICE ON`, el toque la hace sonar.
- **Grabá una secuencia** con `SEQ MODE` en `RECORD` y pasá a `PLAY` para repetirla. El [manual](MANUAL.md#secuenciador-de-16-pasos) incluye un patrón para programar sin contactos.

Los sonidos editados y el patrón se guardan en RAM y se pierden al apagar. La pulsación corta en `RESET` también borra el patrón.

## Código y versiones

- [Sketch Arduino](Pico_Paisajes/Pico_Paisajes.ino) y [guía de compilación y pruebas](COMPILAR.md). Se usa Arduino-Pico 6.5.0 de Earle F. Philhower III.
- [Historial de las ocho versiones](versiones/README.md) con el código, la descripción y el firmware de cada revisión. La [revisión actual](versiones/2026-12-22_12-04-57_z2luPJ/README.md) incluye los tres paisajes.
- [Sumas SHA-256](firmware/SHA256SUMS) para comprobar las descargas.
- [Ocho ondas de Adventure Kid](recursos/AKWF/ORIGEN.md) con sus WAV originales y el conversor a tablas.

Se verificaron la compilación para RP2040 y las pruebas del motor, incluidas 384 variaciones. La validación en placa del ambiente estéreo y de la carga de CPU de la revisión actual queda pendiente.

## Créditos

Diseño independiente inspirado en la arquitectura del [SOMA Rumble of Ancient Times](https://somasynths.com/roat/). Las ocho ondas adicionales provienen de [Adventure Kid Waveforms](https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE) de Kristoffer Ekstrand, CC0 1.0. Los [avisos de terceros](terceros/README.md) enlazan las bibliotecas utilizadas.
