#pragma once
#include <Arduino.h>

// ---------------------------------------------------------------------------
// Entradas de la StopWatch.
//
// El tactil se expone con la misma firma que usaba el TamaPoke (TouchDrvCSTXXX)
// para no tocar handleTouch(); por debajo es M5.Touch (CST820B).
//
// Lo demas es hardware que la Waveshare no tenia: dos botones fisicos, la IMU
// BMI270 y el microfono MEMS. Todo se consulta despues de M5.update().
// ---------------------------------------------------------------------------

struct TouchCompat {
  // Devuelve 1 si hay un dedo en pantalla y escribe sus coordenadas.
  uint8_t getPoint(int16_t *x, int16_t *y, uint8_t = 1);
};
extern TouchCompat touch;

// --- botones fisicos -------------------------------------------------------
// KEYA (amarillo, G2) = accion   |   KEYB (azul, G1) = pokedex
bool btnActionClicked();
bool btnActionHeld();
bool btnDexClicked();
bool btnDexHeld();

// --- IMU BMI270 ------------------------------------------------------------
void imuBegin();
// true una sola vez por sacudida (con rearme). Sacudir = jugar con el bicho.
bool shakeDetected(uint32_t now);

// --- microfono MEMS --------------------------------------------------------
// El ES8311 no puede grabar y reproducir a la vez, asi que la escucha solo se
// enciende cuando la pantalla esta atenuada o apagada: dar una palmada despierta.
void micListen(bool enable);
bool clapDetected(uint32_t now);
