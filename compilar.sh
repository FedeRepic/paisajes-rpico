#!/bin/sh
# Desde el directorio que sea, genera una copia compilada sin tocar el UF2 de distribución.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
CLI=${ARDUINO_CLI:-arduino-cli}
if [ "$#" -eq 0 ] || [ -z "$*" ]; then
    printf 'Uso: ./compilar.sh "Descripción de los cambios"\n' >&2
    exit 2
fi
if ! command -v "$CLI" >/dev/null 2>&1; then
    printf 'Instalá Arduino CLI o indicá su ubicación con ARDUINO_CLI. Consultá COMPILAR.md.\n' >&2
    exit 1
fi
mkdir -p "$ROOT/salidas"
OUT=$(mktemp -d "$ROOT/salidas/$(date '+%Y-%m-%d_%H-%M-%S')_XXXXXX")
cp -R "$ROOT/Pico_Paisajes" "$ROOT/tests" "$ROOT/recursos" "$ROOT/hardware" "$OUT/"
cp "$ROOT/MANUAL.md" "$ROOT/COMPILAR.md" "$OUT/"
printf '# Pico Paisajes · %s\n\n%s\n\nPlaca Raspberry Pi Pico (RP2040).\n' "$(basename "$OUT")" "$*" > "$OUT/README.md"
printf 'Compilando en %s\n' "$OUT"
# Normalizar las rutas del paquete de placa que podrían aparecer en cadenas del binario.
MAP='-ffile-prefix-map={runtime.platform.path}=arduino-pico'
if "$CLI" compile --fqbn rp2040:rp2040:rpipico \
    --build-property "compiler.cpp.extra_flags=$MAP" \
    --build-property "compiler.c.extra_flags=$MAP" \
    --build-path "$OUT/build" "$OUT/Pico_Paisajes"; then
    cp "$OUT/build/Pico_Paisajes.ino.uf2" "$OUT/"
    printf '\nCompilación correcta. [Firmware](Pico_Paisajes.ino.uf2) · [Manual](MANUAL.md) · [Montaje](hardware/MONTAJE.md)\n' >> "$OUT/README.md"
    printf 'UF2 generado en %s/Pico_Paisajes.ino.uf2\n' "$OUT"
else
    printf '\nLa compilación falló. No usar esta copia para cargar la placa.\n' >> "$OUT/README.md"
    exit 1
fi
