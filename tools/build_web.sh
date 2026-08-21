#!/bin/bash
# Regenera lo que sirve el instalador web:
#   web/firmware/tamawatch.bin  -> bootloader + tabla de particiones + app (offset 0)
#   web/firmware/assets.img     -> sprites comprimidos (offset de la particion assets)
#
# Uso: bash tools/build_web.sh
set -e
cd "$(dirname "$0")/.."

# Placa: si tienes instalado el paquete de placas de M5Stack usa
#   m5stack:esp32:m5stack_stopwatch
# Con el core de Espressif a secas vale el ESP32S3 generico; lo que importa es
# 16MB de flash, PSRAM OPI y USB CDC al arrancar. El esquema de particiones lo
# fija partitions.csv, que esta junto al sketch.
FQBN="${FQBN:-esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=custom}"

# Offset de la particion "assets" en partitions.csv. Si cambia alli, cambia aqui
# y en web/manifest.json.
ASSETS_OFFSET=0x210000

echo "Compilando..."
arduino-cli compile --fqbn "$FQBN" --export-binaries .

B=build/$(echo "$FQBN" | cut -d: -f1-3 | tr ':' '.')

echo "Fusionando binarios..."
# esptool 5 exige --format raw en merge-bin; el 4 no lo conoce.
ESPTOOL="${ESPTOOL:-esptool.py}"
FORMAT=""
if "$ESPTOOL" merge-bin --help 2>&1 | grep -q -- "--format"; then FORMAT="--format raw"; fi
$ESPTOOL --chip esp32s3 merge-bin $FORMAT -o web/firmware/tamawatch.bin \
  0x0     "$B/TamaWatch.ino.bootloader.bin" \
  0x8000  "$B/TamaWatch.ino.partitions.bin" \
  0xe000  "$B/boot_app0.bin" \
  0x10000 "$B/TamaWatch.ino.bin"

echo "Empaquetando sprites..."
python3 tools/pack_assets.py

echo
echo "OK:"
echo "  web/firmware/tamawatch.bin  $(du -h web/firmware/tamawatch.bin | cut -f1)  -> 0x0"
echo "  web/firmware/assets.img     $(du -h web/firmware/assets.img | cut -f1)  -> $ASSETS_OFFSET"
echo
echo "Para grabar por cable:"
echo "  esptool.py --chip esp32s3 write_flash 0x0 web/firmware/tamawatch.bin $ASSETS_OFFSET web/firmware/assets.img"
