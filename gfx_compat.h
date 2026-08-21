#pragma once
#include <M5Unified.h>
#include "board_config.h"

// ---------------------------------------------------------------------------
// Capa de compatibilidad Arduino_GFX -> M5GFX.
//
// El TamaPoke original dibuja sobre un Arduino_Canvas (framebuffer completo en
// PSRAM + flush()). M5GFX ofrece exactamente lo mismo con M5Canvas, y la API de
// primitivas es compatible nombre a nombre (fillRect, fillRoundRect, fillCircle,
// fillTriangle, drawLine, setCursor, setTextColor, setTextSize, print...), asi
// que las ~350 llamadas gfx->... del juego se quedan tal cual.
//
// Las dos unicas diferencias reales:
//   - begin(): M5Canvas necesita reservar el sprite (createSprite) en PSRAM.
//   - flush(): en M5GFX es pushSprite(0, 0).
// ---------------------------------------------------------------------------

// Arduino_GFX traia estas constantes; M5GFX usa otros nombres (TFT_BLACK), asi
// que se conserva la que usaba el juego para no tocar las llamadas.
#ifndef RGB565_BLACK
#define RGB565_BLACK 0x0000
#endif

class GfxCanvas : public M5Canvas {
 public:
  GfxCanvas() : M5Canvas(&M5.Display) {}

  // Reserva el framebuffer 466x466x16bpp (~434 KB) en PSRAM.
  // El parametro de velocidad existe solo para no tocar la llamada del juego;
  // el reloj del QSPI ya lo fija M5GFX segun la placa.
  bool begin(uint32_t = 0) {
    setPsram(true);
    setColorDepth(16);
    if (!createSprite(LCD_WIDTH, LCD_HEIGHT)) return false;
    // Fuente 6x8 clasica: mismas metricas que la de Arduino_GFX, de modo que
    // todos los setCursor()/setTextSize() del juego caen donde caian.
    setFont(&fonts::Font0);
    setTextWrap(false);
    return true;
  }

  // Vuelca el framebuffer al panel.
  void flush() { pushSprite(0, 0); }
};

// Instancias globales equivalentes a las del original:
//   gfx   -> el lienzo sobre el que dibuja todo el juego
//   panel -> el display fisico (solo se usa para setBrightness)
extern GfxCanvas *gfx;
extern M5GFX *panel;
