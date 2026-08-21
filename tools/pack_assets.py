#!/usr/bin/env python3
"""Empaqueta los sprites en la imagen de flash que lee el firmware.

La M5Stack StopWatch no tiene ranura microSD, asi que los sprites viajan dentro
del propio firmware. Los TPK2 son indices de paleta con muchisimo relleno
transparente (0xFF), de modo que DEFLATE los deja en un ~3 % de su tamano: los
~42 MB de la tarjeta caben en ~1,2 MB de flash.

Entrada:  tools/sdcard/mons/{thumbs.bin, pNNN.bin, psNNN.bin}
Salida:   web/firmware/assets.img   (se graba en el offset de la particion
                                     "assets" de partitions.csv)

Formato TWAS (little-endian), el que parsea assets.cpp:

  char[4] "TWAS"
  u16     version (1)
  u16     count
  count x { u32 offset, u32 csize, u32 usize }    csize = 0 -> slot vacio
  ...streams DEFLATE crudos (wbits=-15, sin cabecera zlib)...

Slots:
  0            thumbs.bin
  1..151       pNNN.bin   (dex 1..151, forma normal)
  152..302     psNNN.bin  (dex 1..151, shiny)

  python3 tools/pack_assets.py
"""
import os
import struct
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
MONS = os.path.join(HERE, 'sdcard', 'mons')
OUT = os.path.join(HERE, '..', 'web', 'firmware', 'assets.img')

DEX_COUNT = 151
SLOT_THUMBS = 0
SLOT_NORMAL = 1
SLOT_SHINY = 152
SLOT_TOTAL = SLOT_SHINY + DEX_COUNT   # 303

# Tamano de la particion "assets" en partitions.csv. Solo para avisar a tiempo.
PARTITION_SIZE = 0xDF0000


def deflate(raw):
    """DEFLATE crudo: es lo que espera tinfl sin TINFL_FLAG_PARSE_ZLIB_HEADER."""
    c = zlib.compressobj(9, zlib.DEFLATED, -15)
    return c.compress(raw) + c.flush()


def slot_paths():
    """(slot, ruta) de todo lo que puede entrar en la imagen."""
    yield SLOT_THUMBS, os.path.join(MONS, 'thumbs.bin')
    for dex in range(1, DEX_COUNT + 1):
        yield SLOT_NORMAL + dex - 1, os.path.join(MONS, f'p{dex:03d}.bin')
        yield SLOT_SHINY + dex - 1, os.path.join(MONS, f'ps{dex:03d}.bin')


def main():
    if not os.path.isdir(MONS):
        sys.exit(f'no existe {MONS}: ejecuta antes tools/pack_pmd.py')

    index = [(0, 0, 0)] * SLOT_TOTAL     # (offset, csize, usize)
    blobs = []
    offset = 8 + SLOT_TOTAL * 12         # cabecera + indice
    raw_total = 0
    missing = []

    for slot, path in slot_paths():
        if not os.path.exists(path):
            missing.append(os.path.basename(path))
            continue
        with open(path, 'rb') as f:
            raw = f.read()
        comp = deflate(raw)
        index[slot] = (offset, len(comp), len(raw))
        blobs.append(comp)
        offset += len(comp)
        raw_total += len(raw)

    if not blobs:
        sys.exit('no hay sprites que empaquetar')

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'wb') as o:
        o.write(b'TWAS')
        o.write(struct.pack('<HH', 1, SLOT_TOTAL))
        for off, csize, usize in index:
            o.write(struct.pack('<III', off, csize, usize))
        for b in blobs:
            o.write(b)

    size = os.path.getsize(OUT)
    print(f'{os.path.normpath(OUT)}: {len(blobs)} slots, '
          f'{raw_total / 1048576:.1f} MB -> {size / 1048576:.2f} MB '
          f'({100.0 * size / raw_total:.1f} %)')
    if missing:
        head = ', '.join(missing[:6])
        more = f' (+{len(missing) - 6})' if len(missing) > 6 else ''
        print(f'  huecos: {len(missing)} sprites sin archivo: {head}{more}')
    if size > PARTITION_SIZE:
        sys.exit(f'ERROR: la imagen ({size}) no cabe en la particion assets '
                 f'({PARTITION_SIZE}); amplia partitions.csv')


if __name__ == '__main__':
    main()
