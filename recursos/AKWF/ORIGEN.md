# Adventure Kid Waveforms

Las ocho muestras incluidas son de Adventure Kid Waveforms (AKWF), de Kristoffer Ekstrand. La colección se ofrece con dedicación [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Fuentes: [página del autor](https://www.adventurekid.se/akrt/waveforms/adventure-kid-waveforms/) y [repositorio AKWF-FREE](https://github.com/KristofferKarlAxelEkstrand/AKWF-FREE).

| Pantalla | Referencia visual ROAT | Archivo WAV de AKWF | Familia en la colección |
|---|---:|---|---|
| AK 02 | 2 | AKWF_blended_0017.wav | AKWF_bw_blended |
| AK 03 | 3 | AKWF_0218.wav | AKWF_0003 |
| AK 05 | 5 | AKWF_1324.wav | AKWF_0014 |
| AK 06 | 6 | AKWF_blended_0031.wav | AKWF_bw_blended |
| AK 09 | 9 | AKWF_linear_0025.wav | AKWF_linear |
| AK 10 | 10 | AKWF_0873.wav | AKWF_0009 |
| AK 13 | 13 | AKWF_1974.wav | AKWF_0020 |
| AK 15 | 15 | AKWF_1108.wav | AKWF_0012 |

Se eligieron por semejanza visual aproximada con las imágenes del manual; el aspecto no garantiza el mismo sonido. Las imágenes no permiten comprobar los datos originales de ROAT. El script `convertir.py` transforma los WAV mono de 16 bits y 600 muestras a un ciclo de 256 valores de 8 bits con interpolación lineal, rotación de fase, posible inversión de polaridad, eliminación de continua y normalización. Genera `Pico_Paisajes/AKWFTables.h`. La conversión altera los datos originales, que se conservan en esta carpeta.
