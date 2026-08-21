#include "assets.h"
#include "board_config.h"
#include <esp_partition.h>

extern "C" {
#include "miniz.h"  // tinfl_* vive en la ROM del ESP32-S3 (no ocupa flash)
}

bool assetsReady = false;
SdThumbs thumbs;

struct AssetEntry {
  uint32_t off, csize, usize;
};

static const uint8_t *gBase = nullptr;   // imagen mapeada en el espacio de datos
static esp_partition_mmap_handle_t gMap = 0;
static const AssetEntry *gIndex = nullptr;
static uint16_t gCount = 0;
static uint32_t gImageBytes = 0;

// Estado del descompresor, reservado UNA vez y reutilizado.
//
// OJO: tinfl_decompressor ocupa ~11 KB y el atajo tinfl_decompress_mem_to_mem()
// lo declara EN LA PILA. La tarea loop de Arduino tiene 8 KB, asi que usar ese
// atajo revienta la pila en la primera descompresion y la placa entra en bucle
// de reinicio. Por eso aqui se reserva en el heap y se llama a la funcion de
// bajo nivel tinfl_decompress().
//
// Solo lo usa la tarea del loop (setup + ensureMon), asi que no hace falta
// proteger el acceso.
static tinfl_decompressor *gDecomp = nullptr;

// ---------------------------------------------------------------------------
// Montaje: mapear la particion y validar la cabecera TWAS
// ---------------------------------------------------------------------------

bool assetsBegin() {
  assetsReady = false;
  const esp_partition_t *part = esp_partition_find_first(
      ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, ASSETS_PARTITION_LABEL);
  if (!part) {
    Serial.println("no existe la particion 'assets' (tabla de particiones antigua?)");
    return false;
  }

  // Primero se lee la cabecera con esp_partition_read para saber cuanto ocupa de
  // verdad la imagen: mapear los 14 MB enteros de la particion gastaria espacio
  // de direcciones de datos para nada (la imagen real ronda 1,2 MB).
  uint8_t head[8];
  if (esp_partition_read(part, 0, head, sizeof(head)) != ESP_OK ||
      memcmp(head, "TWAS", 4) != 0) {
    Serial.println("particion 'assets' vacia o sin firmar: instala la imagen de sprites");
    return false;
  }
  uint16_t ver;
  memcpy(&ver, head + 4, 2);
  memcpy(&gCount, head + 6, 2);
  if (ver != 1 || gCount == 0 || gCount > 1024) {
    Serial.printf("imagen de sprites incompatible (v%u, %u slots)\n", ver, gCount);
    gCount = 0;
    return false;
  }

  uint32_t indexBytes = (uint32_t)gCount * sizeof(AssetEntry);
  AssetEntry *idx = (AssetEntry *)malloc(indexBytes);
  if (!idx) { gCount = 0; return false; }
  if (esp_partition_read(part, 8, idx, indexBytes) != ESP_OK) {
    free(idx);
    gCount = 0;
    return false;
  }
  // tamano util = final del ultimo stream
  uint32_t end = 8 + indexBytes;
  for (uint16_t i = 0; i < gCount; i++) {
    uint32_t e = idx[i].off + idx[i].csize;
    if (idx[i].csize && e > end) end = e;
  }
  free(idx);
  if (end > part->size) {
    Serial.println("imagen de sprites truncada");
    gCount = 0;
    return false;
  }

  // el mmap pide multiplos de 64 KB
  uint32_t mapLen = (end + 0xFFFF) & ~0xFFFFu;
  if (mapLen > part->size) mapLen = part->size;

  const void *ptr = nullptr;
  esp_err_t err = esp_partition_mmap(part, 0, mapLen, ESP_PARTITION_MMAP_DATA, &ptr, &gMap);
  if (err != ESP_OK || !ptr) {
    Serial.printf("mmap de 'assets' fallo (%d)\n", (int)err);
    gCount = 0;
    return false;
  }
  gBase = (const uint8_t *)ptr;
  gIndex = (const AssetEntry *)(gBase + 8);
  gImageBytes = end;

  // ~11 KB para las tablas de Huffman. Se prefiere RAM interna (tinfl las
  // machaca con accesos aleatorios y la PSRAM es bastante mas lenta); si no
  // cupiera, la PSRAM sirve igual.
  if (!gDecomp) {
    gDecomp = (tinfl_decompressor *)malloc(sizeof(tinfl_decompressor));
    if (!gDecomp) gDecomp = (tinfl_decompressor *)ps_malloc(sizeof(tinfl_decompressor));
    if (!gDecomp) {
      Serial.printf("sin memoria para el descompresor (%u bytes)\n",
                    (unsigned)sizeof(tinfl_decompressor));
      gCount = 0;
      return false;
    }
  }

  assetsReady = true;
  Serial.printf("sprites en flash: %u slots, %u KB comprimidos\n", gCount, (unsigned)(end / 1024));
  return true;
}

uint32_t assetsImageBytes() { return gImageBytes; }

// ---------------------------------------------------------------------------
// Descompresion de un slot a PSRAM
// ---------------------------------------------------------------------------

uint8_t *assetLoad(uint16_t slot, uint32_t *outSize) {
  if (outSize) *outSize = 0;
  if (!assetsReady || slot >= gCount) return nullptr;
  const AssetEntry &e = gIndex[slot];
  if (e.csize == 0 || e.usize == 0) return nullptr;  // hueco

  uint8_t *dst = (uint8_t *)ps_malloc(e.usize);
  if (!dst) {
    Serial.printf("sin PSRAM para el slot %u (%u KB)\n", slot, (unsigned)(e.usize / 1024));
    return nullptr;
  }

  // DEFLATE crudo: sin TINFL_FLAG_PARSE_ZLIB_HEADER. Con el bufer de salida
  // entero disponible (NON_WRAPPING) y sin HAS_MORE_INPUT, tinfl resuelve el
  // stream de una sola pasada.
  tinfl_init(gDecomp);
  size_t inBytes = e.csize;
  size_t outBytes = e.usize;
  tinfl_status st = tinfl_decompress(gDecomp, gBase + e.off, &inBytes,
                                     dst, dst, &outBytes,
                                     TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  if (st != TINFL_STATUS_DONE || outBytes != e.usize) {
    Serial.printf("slot %u corrupto (estado %d, %u de %u bytes)\n", slot, (int)st,
                  (unsigned)outBytes, (unsigned)e.usize);
    free(dst);
    return nullptr;
  }
  if (outSize) *outSize = e.usize;
  return dst;
}

// ---------------------------------------------------------------------------
// PmdMon (TPK2): identico al original salvo el origen de los bytes
// ---------------------------------------------------------------------------

bool PmdMon::load(uint8_t dexNum, bool shiny) {
  unload();
  if (!assetsReady || dexNum < 1) return false;

  uint32_t size = 0;
  if (shiny) blob = assetLoad(ASSET_SLOT_SHINY + dexNum - 1, &size);
  if (!blob) blob = assetLoad(ASSET_SLOT_NORMAL + dexNum - 1, &size);  // sin shiny: el normal
  if (!blob) return false;

  if (size < 7 || memcmp(blob, "TPK2", 4) != 0) { unload(); return false; }

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    // valida que ms[] y los datos del frame caben en el blob (imagen corrupta)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // fila mas baja con contenido en cualquier frame: anclar por los pies
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  loaded = true;
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// Miniaturas de la galeria (TPTH)
// ---------------------------------------------------------------------------

bool SdThumbs::load() {
  uint32_t size = 0;
  data = assetLoad(ASSET_SLOT_THUMBS, &size);
  if (!data) {
    Serial.println("sin thumbs (galeria sin miniaturas)");
    return false;
  }
  if (size < 6 || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs invalido");
    free(data);
    data = nullptr;
    return false;
  }
  memcpy(&count, data + 4, 2);
  loaded = true;
  Serial.printf("miniaturas cargadas: %u (%u KB)\n", count, (unsigned)(size / 1024));
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  return data + off;
}

// ---------------------------------------------------------------------------
// SdMon (TPK1): respaldo heredado. La imagen que genera pack_assets.py no trae
// slots TPK1, asi que en la practica no se usa; se conserva para que el juego
// siga teniendo camino alternativo si alguien empaqueta sprites en ese formato.
// ---------------------------------------------------------------------------

bool SdMon::load(uint8_t, bool) {
  unload();
  return false;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}
