#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// Sprites en flash (la StopWatch no tiene ranura microSD).
//
// El TamaPoke original leia ~42 MB de sprites de una microSD. Aqui viven en una
// particion de datos de la propia flash ("assets"), comprimidos con DEFLATE
// crudo: los TPK2 son indices con mucho relleno transparente, asi que los 42 MB
// se quedan en ~1,2 MB. Se descomprimen a PSRAM al vuelo con tinfl, que va en
// la ROM del ESP32-S3 (coste en codigo: cero).
//
// Consecuencia practica: el instalador web pasa a ser de UN SOLO PASO. No hay
// tarjeta que llenar ni transferencia de 8-10 minutos por USB.
//
// Formato de la imagen (TWAS, little-endian) - lo genera tools/pack_assets.py:
//   char[4] "TWAS"
//   u16     version (1)
//   u16     count
//   count x { u32 offset, u32 csize, u32 usize }   csize = 0 -> hueco
//   ...streams DEFLATE crudos...
//
// Reparto de slots:
//   0            thumbs.bin (miniaturas de la galeria)
//   1..151       pNNN.bin   (dex 1..151, forma normal)
//   152..302     psNNN.bin  (dex 1..151, shiny)
// ---------------------------------------------------------------------------

#define ASSET_SLOT_THUMBS 0
#define ASSET_SLOT_NORMAL 1    // + dex - 1
#define ASSET_SLOT_SHINY 152   // + dex - 1

// Sprite animado TPK1 (formato heredado, camino de respaldo). El juego usa
// PMD/TPK2 (PmdMon) para todo; esta ruta queda inactiva salvo que se anadan
// slots TPK1 a la imagen. Los datos indexados viven en PSRAM; paleta RGB565.
struct SdMon {
  bool loaded = false;
  uint16_t w = 0, h = 0, frames = 0, frameMs = 100;
  uint8_t scale = 2;       // factor de zoom entero al dibujar
  uint16_t palCount = 0;
  uint16_t pal[256];
  uint8_t *data = nullptr;  // frames * w * h indices (0xFF = transparente)

  bool load(uint8_t dexNum, bool shiny = false);
  void unload();
};

// acciones de los sprites PMD (formato TPK2)
enum : uint8_t {
  PMD_IDLE = 0, PMD_WALKL, PMD_WALKR, PMD_SLEEP, PMD_EAT, PMD_HURT,
  PMD_ATTACK, PMD_POSE, PMD_HOP, PMD_NOD, PMD_BREATH, PMD_SIT,
  PMD_NACTS
};

struct PmdAct {
  uint8_t w = 0, h = 0, frames = 0;
  uint8_t base = 0;  // fila+1 del pixel mas bajo (anclar por los pies, no el lienzo)
  uint16_t ms[24];
  const uint8_t *data = nullptr;  // frames * w * h en el blob
};

// sprite PMD multi-accion descomprimido de flash a PSRAM
struct PmdMon {
  bool loaded = false;
  uint16_t palCount = 0;
  uint16_t pal[256];
  uint8_t *blob = nullptr;
  PmdAct acts[PMD_NACTS];

  bool load(uint8_t dexNum, bool shiny = false);
  void unload();
  bool has(uint8_t a) const { return loaded && a < PMD_NACTS && acts[a].frames > 0; }
};

// miniaturas de la galeria (thumbs.bin entero en PSRAM)
struct SdThumbs {
  bool loaded = false;
  uint8_t *data = nullptr;
  uint16_t count = 0;
  bool load();
  const uint8_t *get(int16_t dex) const;  // blob: w,h,palCount,pal[],idx[]
};
extern SdThumbs thumbs;

// Mapea la particion "assets" y valida la cabecera. true si hay sprites.
bool assetsBegin();
extern bool assetsReady;

// Descomprime un slot a un bloque nuevo de PSRAM (el llamante hace free()).
// Devuelve nullptr si el slot no existe o falla. *outSize = bytes utiles.
uint8_t *assetLoad(uint16_t slot, uint32_t *outSize);

// Espacio ocupado por la imagen de sprites, para el informe de arranque.
uint32_t assetsImageBytes();
