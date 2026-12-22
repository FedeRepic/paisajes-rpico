# Compilación y pruebas

[Inicio](README.md) · [Manual](MANUAL.md) · [Montaje](hardware/MONTAJE.md) · [Versiones](versiones/README.md)

Para tocar con la configuración publicada alcanza con el [UF2 ya compilado](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/firmware/Pico_Paisajes.ino.uf2). Para cambiar los pines o el motor de sonido, descargá el repositorio entero y conservá juntos el archivo `.ino` y sus cabeceras.

## Entorno de referencia

| Elemento | Versión o valor |
|---|---|
| Placa | Raspberry Pi Pico original, RP2040 |
| Identificador de placa | `rp2040:rp2040:rpipico` |
| Paquete | Arduino-Pico 6.5.0 de Earle F. Philhower III |
| Compilación verificada con | Arduino CLI 1.6.0 |
| Bibliotecas | Wire e I2S incluidas en el paquete, más los controladores del proyecto |

El proyecto usa la API I²S y el segundo núcleo de Arduino-Pico. El paquete Arduino Mbed OS RP2040 tiene una API distinta. El controlador SSD1306, la lectura del encoder y las entradas táctiles se incluyen en el sketch. Las ocho tablas AKWF ya están convertidas.

## Desde Arduino IDE

1. En Preferencias, en las URL adicionales del gestor de placas, agregá la dirección de la [guía oficial de Arduino-Pico](https://arduino-pico.readthedocs.io/en/latest/install.html).

   ```text
   https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
   ```

2. Abrí el Gestor de placas, buscá **Raspberry Pi Pico/RP2040** de Earle F. Philhower III e instalá la versión 6.5.0.
3. Abrí [Pico_Paisajes.ino](Pico_Paisajes/Pico_Paisajes.ino) y seleccioná **Raspberry Pi Pico**. Usá la configuración predeterminada.
4. Comprobá los pines contra el [montaje](hardware/MONTAJE.md) y pulsá Verificar. Para cargarlo por primera vez, conectá la placa por USB con BOOTSEL pulsado, soltá el botón y usá Subir.

## Desde Arduino CLI

Ejecutá los comandos en la raíz del repositorio. Para instalar el paquete una vez con acceso a internet, usá estas órdenes.

```sh
arduino-cli core update-index --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core install rp2040:rp2040@6.5.0 --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
```

En una terminal compatible con POSIX, el script [compilar.sh](compilar.sh) crea una copia con el código, pruebas, guía, recursos y README propio en una carpeta nueva de `salidas/`. La descripción es obligatoria. Conservá las carpetas anteriores para poder volver a ellas. El script compila sin cargar nada en la Pico.

```sh
sh ./compilar.sh "Prueba de los parámetros de ORBITA"
```

Si el ejecutable de Arduino CLI está fuera del PATH, definí `ARDUINO_CLI` con su ruta absoluta. El script sustituye el prefijo de la plataforma por `arduino-pico` en las rutas que incorpora el compilador. Las versiones publicadas se compilaron con esas opciones.

Para una compilación directa, podés usar el comando siguiente. Los resultados quedan en `build/`. El comando directo puede incluir las rutas locales de las bibliotecas en el binario.

```sh
arduino-cli compile --fqbn rp2040:rp2040:rpipico --build-path build Pico_Paisajes
```

Para reconstruir una revisión anterior desde la raíz, reemplazá el último argumento por la ruta de su carpeta `Pico_Paisajes` dentro de `versiones/`. Cada revisión tiene su propio sketch.

## Verificar los archivos publicados

[SHA256SUMS](firmware/SHA256SUMS) enumera los UF2 de distribución. Desde la raíz de una copia completa, ejecutá `shasum -a 256 -c firmware/SHA256SUMS` o `sha256sum -c firmware/SHA256SUMS`. Estas sumas corresponden a las descargas del repositorio. Otras versiones del compilador, opciones y rutas pueden producir binarios diferentes.

## Pruebas sin placa

Con un compilador C++17 podés probar el motor en la computadora. La primera prueba comprueba los osciladores, los LFO, la mezcla, los contactos simulados, el secuenciador, 384 variaciones y el ambiente.

```sh
mkdir -p build
c++ -std=c++17 -O2 tests/test_synth.cpp -o build/test_synth
./build/test_synth
c++ -std=c++17 -O2 tests/render.cpp -o build/render
./build/render 0 > build/orbita.pcm
./build/render 1 dry > build/radar_seco.pcm
```

El generador acepta 0 para ORBITA, 1 para RADAR y 2 para LIBRE. Agregá `dry` para anular el ambiente. Escribe 25 segundos de PCM sin cabecera a 32 kHz, estéreo intercalado y enteros de 16 bits con signo en el orden de bytes de la máquina. En equipos little endian podés importar el archivo con esos parámetros. Cada cinco segundos pasa al siguiente sonido. También podés [descargar WAV listos para escuchar](audio/README.md).

### Regenerar las ocho ondas

El comando `python3 recursos/AKWF/convertir.py` lee los WAV de un ciclo y **reescribe** `Pico_Paisajes/AKWFTables.h`. Usalo solo si querés regenerar las tablas. Las muestras originales y la correspondencia con los nombres de la pantalla figuran en [ORIGEN.md](recursos/AKWF/ORIGEN.md).

## Cómo está organizado el código

| Archivo | Responsabilidad |
|---|---|
| [Pico_Paisajes.ino](Pico_Paisajes/Pico_Paisajes.ino) | Pines, menús, lectura del encoder, intercambio entre núcleos y escritura I²S. |
| [Patch.h](Pico_Paisajes/Patch.h) | Parámetros iniciales, paisajes y reglas de Chaos. |
| [Synth.h](Pico_Paisajes/Synth.h) | Osciladores, modulación, envolventes, tres nodos de mezcla y filtro. |
| [Space.h](Pico_Paisajes/Space.h) | Ambiente estéreo con retardos y difusión. |
| [Sequencer.h](Pico_Paisajes/Sequencer.h) | Reloj y máscaras de activación de los 16 pasos. |
| [Touch.h](Pico_Paisajes/Touch.h) | Carga y descarga de los electrodos, calibración e histéresis. |
| [Oled.h](Pico_Paisajes/Oled.h) | SSD1306 de 128 × 32, texto y trazado de píxeles. |
| [AKWFTables.h](Pico_Paisajes/AKWFTables.h) | Ocho ciclos de 256 muestras con signo. |

El primer núcleo atiende los controles y publica parámetros completos. El segundo procesa audio en bloques de 512 muestras a 32 kHz. En la placa hay que comprobar la continuidad del audio, el comportamiento de los contactos y el nivel de las salidas analógicas.
