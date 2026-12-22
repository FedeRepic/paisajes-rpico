# Pico Paisajes · Manual de funcionamiento

[Inicio y carga del firmware](README.md) · [Montaje y diagnóstico](hardware/MONTAJE.md) · [Ejemplos de sonido](audio/README.md) · [Historial](versiones/README.md)

Esta guía corresponde a la versión con **ORBITA**, **RADAR** y **LIBRE**. Vas a necesitar el encoder con pulsador y la pantalla OLED para editar. Podés programar el secuenciador con el encoder incluso sin conectar los cuatro contactos.

## El primer minuto

1. Conectá la salida del DAC a una entrada de línea con el volumen bajo. Al encender, dejá libres las cuatro superficies mientras veas `CALIBRANDO TACTIL / NO TOCAR`. La calibración dura alrededor de un segundo. El audio puede empezar durante este proceso.
2. En `PAISAJE` aparece **ORBITA**. Las cuatro voces ya están activas. Subí poco a poco el volumen externo. Dejá pasar varios segundos para escuchar cómo se acercan y se separan las dos voces graves.
3. Pulsá brevemente el encoder. Aparecerá `EDIT`. Girá un paso hacia adelante para cambiar a **RADAR** y volvé a pulsar para salir de edición.
4. Mantené tocados los contactos 1 y 2 para escuchar los pulsos de la otra pareja. Al soltarlos vuelve el fondo grave.
5. Desde `PAISAJE`, girá un paso hacia atrás fuera de edición para llegar a `SPACE`. Pulsá, bajá el valor a 0 y volvé a subirlo hasta 60. Escuchá cómo cambia la profundidad con ambas salidas del DAC conectadas.

> **Los cambios viven en RAM.** Al cortar la alimentación se pierden la edición y el patrón. Anotá los valores que quieras recuperar. Una pulsación breve en `RESET` también borra la secuencia y recupera el sonido inicial.

## Cómo moverse por la pantalla

| Gesto | Resultado |
|---|---|
| Girar | Recorre las páginas en ambos sentidos. El menú es circular. |
| Pulsar brevemente | Alterna entre navegación y edición, salvo en las tres páginas de acción. |
| Girar con `EDIT` visible | Cambia el valor de inmediato. Otra pulsación breve sale de edición. |
| Mantener pulsado más de un segundo | Genera una variación de Chaos. Al soltar, queda en navegación. |
| Tocar una superficie | Invierte temporalmente el estado de la voz correspondiente. Se pueden combinar varias. |

**Tres páginas actúan en el momento de pulsar.** En la pantalla gráfica de cuatro cuadros, una pulsación breve genera una variación. En `RESET` restaura el sonido inicial y vacía el patrón. En `SEQ CLEAR` borra solo los 16 pasos. Girá para salir de estas páginas sin ejecutarlas.

### Mapa del menú

Desde `PAISAJE` una posición hacia adelante lleva a `PITCH` de la voz 1. La tabla sigue el orden de giro. Las posiciones sirven para contar pasos, aunque la pantalla muestra nombres.

| Posición desde el inicio | Controles |
|---|---|
| 0 | `PAISAJE` |
| 1–24 | Seis páginas por voz en el orden 1, 2, 3 y 4. Cada grupo incluye `PITCH`, `WAVE`, `LFO RATE`, `LFO DEPTH`, `LFO TARGET`, `VOICE ON`. |
| 25–28 | `MIX 1`, `MIX 2`, `MIX 3`, `ROUTING` |
| 29–32 | `CUTOFF`, `RESONANCE`, `DRIFT`, `VOLUME` |
| 33–34 | Cuatro cuadros de Chaos y `RESET` |
| 35–38 | Una página `LFO SHAPE` para cada voz |
| 39–44 | `SEQ MODE`, `SEQ BPM`, `TRANSPOSE`, `EDIT STEP`, `STEP MASK`, `SEQ CLEAR` |
| 45–49 | `FM DEPTH`, `BYPASS`, `RELEASE`, `ATTACK`, `SPACE` |

**Atajo.** Desde `PAISAJE`, girá en sentido inverso para llegar rápidamente al ambiente, a la envolvente o al secuenciador. Si el encoder gira al revés, consultá el [diagnóstico de montaje](hardware/MONTAJE.md#diagnóstico).

## Paisajes y Chaos

| Paisaje | Punto de partida | Qué puede cambiar Chaos |
|---|---|---|
| **ORBITA** | Dos voces graves casi al unísono, batidos lentos y dos capas que cambian de volumen. | Intervalos relacionados, vibratos pequeños y movimientos lentos. |
| **RADAR** | Dos voces de fondo y dos más agudas con pulsos y barridos. | Velocidad de los pulsos, alturas, filtro y mezcla por suma, anillo o modulación de fase. |
| **LIBRE** | Ondas digitales y mezclas de carácter más áspero. | Se abren las 17 ondas, las tres rutas y los ocho modos de los nodos. Conviene empezar con el volumen bajo. |

En ORBITA y RADAR, los sorteos evitan elegir `NOISE`, `WRAP` y `XOR`. Siempre se pueden elegir a mano. Cambiar a otro paisaje y volver recupera sus parámetros iniciales, incluidos ambiente, deriva, tiempos de envolvente y bypass. Conserva volumen, voces activas, transposición, tempo y secuencia.

### Conservar una parte de un sonido

Para variar todo el sonido dentro del paisaje, mantené pulsado desde `PAISAJE` o pulsá una vez en la pantalla gráfica. Para proteger un grupo, navegá hasta una de sus páginas y mantené pulsado más de un segundo.

| Página elegida | Qué conserva Chaos |
|---|---|
| `PITCH` de cualquier voz | Las cuatro afinaciones base. Los LFO aún pueden modificar el tono percibido. |
| `WAVE` | Las cuatro ondas |
| `LFO RATE` o `LFO DEPTH` | El parámetro elegido en las cuatro voces |
| `LFO TARGET` o `LFO SHAPE` | Formas y destinos de los cuatro LFO |
| Cualquier `MIX`, `ROUTING` o `FM DEPTH` | Los tres operadores, la ruta y la profundidad de FM |
| `CUTOFF` o `RESONANCE` | Ambos parámetros del filtro |

Chaos siempre conserva el paisaje, las voces activas, volumen, deriva, envolventes, bypass, ambiente, transposición y secuenciador. Los cuatro cuadros representan muestras de las voces antes de la mezcla y del filtro. Son una referencia visual, con menor resolución temporal que el audio.

## Osciladores y modulación

Cada voz tiene un oscilador de sonido y otro lento, llamado LFO. El LFO puede cambiar el tono, como un vibrato, o el volumen, como un trémolo.

| Pantalla | Cómo se usa |
|---|---|
| `PITCH` | 0–127. La altura base recorre aproximadamente de 19 a 1350 Hz en escala logarítmica, antes de modular o transponer. |
| `WAVE` | Elegí una de las 17 formas de onda. |
| `LFO RATE` | 0–127. Desde un ciclo cada 40 segundos hasta unos 10 ciclos por segundo. |
| `LFO DEPTH` | 0–127. En 0 se anula el efecto del LFO. En tono, los primeros valores permiten ajustes muy finos. |
| `LFO TARGET` | Elegí `PITCH` para modificar altura o `VOLUME` para modificar amplitud. |
| `VOICE ON` | En ON la voz suena de base y el contacto la silencia. En OFF la voz queda disponible para tocarla o secuenciarla. |
| `LFO SHAPE` | Elegí la forma de modulación de la voz. Estas cuatro páginas están después de `RESET`. |

Las ondas son `SAW`, `SQUARE`, `TRIANGLE`, `PULSE`, `BITS 1`, `BITS 2`, `FOLD`, `NOISE`, `SINE` y ocho ciclos [Adventure Kid](recursos/AKWF/ORIGEN.md). Sus nombres en pantalla son `AK 02`, `AK 03`, `AK 05`, `AK 06`, `AK 09`, `AK 10`, `AK 13` y `AK 15`.

Los nueve LFO son `TRIANGLE`, `SINE`, `SAW UP`, `SAW DOWN`, `SQUARE`, `STAIRS`, `LOOP 8`, `RANDOM` y `DECAY`. Al seleccionar `LOOP 8` se crea y repite una serie de ocho valores. `RANDOM` elige otro valor por ciclo. `DECAY` con destino `VOLUME` sirve para crear pulsos con caída rápida.

## Mezclar las cuatro voces

Los nodos `MIX 1`, `MIX 2` y `MIX 3` toman dos señales cada uno. El resultado del tercer nodo pasa al filtro. En esta tabla, V representa una voz y M la salida de un nodo. El orden izquierda/derecha importa en SUB y FM.

| ROUTING | MIX 1 | MIX 2 | MIX 3 |
|---:|---|---|---|
| 0 | V1 y V2 | M1 y V3 | M2 y V4 |
| 1 | V1 y V2 | V3 y V4 | M1 y M2 |
| 2 | V3 y V4 | V2 y M1 | V1 y M2 |

| Modo | Resultado |
|---|---|
| `ADD` | Promedia las dos señales. Buen punto de partida para un fondo sostenido. |
| `WRAP` | Suma con desbordamiento digital de 8 bits. Puede producir saltos bruscos. |
| `SUB` | Conserva la parte positiva de la resta de la derecha a la izquierda. |
| `RING` | Multiplica las señales. Una rama muda puede silenciar el resultado. |
| `XOR` | Combina los bits de ambas señales y produce texturas digitales. |
| `FOLD` | Aplica una curva no lineal a la mezcla y modifica sus armónicos. |
| `FM` | En esta implementación la derecha desplaza la fase de la izquierda. |
| `ABS` | Usa la magnitud de la diferencia entre las señales. |

**Prueba para entender la ruta.** Elegí RADAR y escuchá las voces 3 y 4 manteniendo tocados los contactos 1 y 2. En la ruta 1, `MIX 2` mezcla el par agudo. Cambiá `MIX 2` de `FM` a `ADD`, soltá los contactos y escuchá cómo cambia el conjunto.

## Controles globales

| Control | Función |
|---|---|
| `CUTOFF` y `RESONANCE` | Frecuencia de corte y énfasis del único filtro pasabajos resonante. Bajá el corte para suavizar los agudos. |
| `DRIFT` | Cantidad de deriva lenta e independiente alrededor de la afinación de cada voz. Para afinar con precisión, ponelo a cero y bajá los LFO de tono. |
| `VOLUME` | Nivel digital. En 0 se silencian los dos canales de salida. |
| `TRANSPOSE` | Desplaza las cuatro voces de −24 a +24 semitonos. |
| `FM DEPTH` | Intensidad de la modulación de fase en los nodos que usan FM. |
| `BYPASS` | En OFF una rama apagada envía cero. En ON se deja pasar la rama que sigue activa cuando la otra se apaga. Probalo con RING. |
| `ATTACK` y `RELEASE` | Tiempos comunes de entrada y salida de cada voz, de 5 ms a unos 3 segundos. La pantalla muestra milisegundos. |
| `SPACE` | Cantidad de ambiente estéreo. En 0, L y R reciben la misma señal seca. |

Salvo donde se indica otra unidad, los controles continuos tienen valores de 0 a 127.

## Secuenciador de 16 pasos

Cada paso dura una semicorchea. Dieciséis pasos completan cuatro tiempos. El reloj es interno y `SEQ BPM` se ajusta entre 40 y 240 BPM. Se graban activaciones de las cuatro voces. Los cambios de afinación y del resto de parámetros afectan a todo el patrón.

- **OFF** detiene el patrón. Siguen funcionando las voces y los contactos.
- **PLAY** repite el patrón. Desde OFF arranca en el paso 1.
- **RECORD** reproduce y suma los toques. Mantener un contacto marca todos los pasos que atraviesa. Podés pasar de RECORD a PLAY sin perder la posición.

Un paso marcado tiene el mismo efecto que el contacto. Invierte `VOICE ON` durante ese paso. Cuando coinciden el contacto y el paso de una misma voz, cuentan como una sola activación.

### Grabar con los dedos

1. Seleccioná ORBITA. Dejá las voces 1 y 2 encendidas y poné `VOICE ON` de las voces 3 y 4 en OFF.
2. Bajá `ATTACK` y `RELEASE` a unos 10–40 ms para que se distingan los pasos cortos. A 120 BPM cada paso dura 125 ms.
3. Si querés empezar de cero, pulsá brevemente en `SEQ CLEAR`. Elegí `SEQ MODE` → `RECORD`.
4. Tocá los contactos 3 y 4 en distintos momentos del ciclo. Pasá a `PLAY` para escuchar sin añadir más notas.
5. Probá alargar `RELEASE` o subir `SPACE`. Pasá a OFF para detener la secuencia sin borrarla.

### Programar sin contactos

`EDIT STEP` elige el paso de 1 a 16. Salí de edición, avanzá a `STEP MASK` y editá su valor entre 0 y 15. Sumá los valores de las voces que querés invertir.

| Voz 1 | Voz 2 | Voz 3 | Voz 4 |
|---:|---:|---:|---:|
| 1 | 2 | 4 | 8 |

Con las voces 3 y 4 en OFF y la ruta 1 de ORBITA, probá este patrón sobre el fondo de las dos primeras voces.

| Paso | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| STEP MASK | 4 | 0 | 0 | 0 | 8 | 0 | 0 | 0 | 4 | 0 | 0 | 0 | 12 | 0 | 0 | 0 |

El 4 hace sonar la voz 3, el 8 la voz 4 y el 12 ambas juntas. Para corregir un paso, poné su máscara en 0 o ingresá la combinación deseada. Para borrar todo el patrón sin cambiar el sonido, pulsá brevemente en `SEQ CLEAR`.

## Si el resultado sorprende

- **Una voz no se oye.** Revisá `VOICE ON`, el patrón y el LFO de volumen. Probá `ADD` en los tres nodos y activá `BYPASS` si trabajás con ramas apagadas.
- **Los golpes se confunden.** Acortá `ATTACK` y `RELEASE`, bajá `SPACE` y comprobá que la velocidad del LFO deje oír el paso.
- **El sonido es muy áspero.** Volvé a ORBITA, reducí el corte del filtro o seleccioná `SINE` y `TRIANGLE`. Evitá WRAP y XOR si buscás un tono sostenido.
- **El contacto no responde o se activa solo.** Revisá el [cableado y la calibración](hardware/MONTAJE.md#cuatro-contactos-táctiles).
