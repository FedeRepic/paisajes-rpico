# Escuchar Pico Paisajes

[Inicio](../README.md) · [Manual](../MANUAL.md) · [Código de la prueba de audio](../tests/render.cpp)

Los WAV se generaron por software con el motor del firmware a 32 kHz, 16 bits y dos canales. Sirven para comparar el algoritmo antes de montar la placa. El ruido eléctrico del circuito y el DAC quedan fuera de la prueba.

## Comparación de 25 segundos

[Descargar Comparacion.wav](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/audio/Comparacion.wav)

| Tiempo | Qué se oye |
|---|---|
| 0–5 s | Tercera variación de Chaos de la revisión anterior con ocho ondas AKWF |
| 5–10 s | ORBITA en seco |
| 10–15 s | El mismo pasaje de ORBITA con `SPACE` en 52 |
| 15–20 s | RADAR en seco |
| 20–25 s | El mismo pasaje de RADAR con `SPACE` en 61 |

La comparación usa fundidos cortos e iguala el nivel medio de cada tramo a unos −21 dBFS RMS. El ambiente proviene del procesador del propio sintetizador.

## Cinco sonidos por archivo

Cada serie empieza con el sonido inicial y sigue con cuatro variaciones sucesivas de Chaos. Cambia cada cinco segundos, con ganancia fija dentro de cada archivo. Escuchá a un volumen moderado porque el nivel varía entre combinaciones.

- [ORBITA](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/audio/Orbita.wav) combina batidos lentos y notas sostenidas.
- [RADAR](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/audio/Radar.wav) mezcla pulsos y barridos con un fondo grave.
- [Anterior](https://github.com/FedeRepic/paisajes-rpico/raw/refs/heads/main/audio/Anterior.wav) usa la [revisión previa](../versiones/2026-12-14_16-13-53_rFYurk/README.md). El tercer ejemplo de Chaos de esta serie abre la comparación.
