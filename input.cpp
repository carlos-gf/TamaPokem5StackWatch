#include "input.h"
#include "audio.h"
#include <M5Unified.h>

TouchCompat touch;

// ---------------------------------------------------------------------------
// Tactil CST820B via M5.Touch
// ---------------------------------------------------------------------------

uint8_t TouchCompat::getPoint(int16_t *x, int16_t *y, uint8_t) {
  if (M5.Touch.getCount() == 0) return 0;
  auto t = M5.Touch.getDetail(0);
  if (!t.isPressed()) return 0;
  if (x) *x = t.x;
  if (y) *y = t.y;
  return 1;
}

// ---------------------------------------------------------------------------
// Botones fisicos. M5Unified ya hace el antirrebote y distingue click de hold.
// ---------------------------------------------------------------------------

bool btnActionClicked() { return M5.BtnA.wasClicked(); }
bool btnActionHeld() { return M5.BtnA.wasHold(); }
bool btnDexClicked() { return M5.BtnB.wasClicked(); }
bool btnDexHeld() { return M5.BtnB.wasHold(); }

// ---------------------------------------------------------------------------
// IMU BMI270: deteccion de sacudida.
//
// Se mira cuanto se aparta el modulo del vector aceleracion de 1 g. Un meneo de
// muneca pasa de 1,8 g de sobra; caminar con el reloj puesto no. Rearme de 1,2 s
// para que una sola sacudida no cuente cinco veces.
// ---------------------------------------------------------------------------

static bool imuOk = false;
static uint32_t shakeArmed = 0;

void imuBegin() {
  imuOk = M5.Imu.isEnabled();
  if (!imuOk) Serial.println("BMI270 no detectada (sin sacudidas)");
}

bool shakeDetected(uint32_t now) {
  if (!imuOk || now < shakeArmed) return false;
  if (!M5.Imu.update()) return false;
  float ax, ay, az;
  if (!M5.Imu.getAccel(&ax, &ay, &az)) return false;
  float mag = sqrtf(ax * ax + ay * ay + az * az);
  if (fabsf(mag - 1.0f) < 0.8f) return false;
  shakeArmed = now + 1200;
  return true;
}

// ---------------------------------------------------------------------------
// Microfono MEMS: palmada para despertar.
//
// Codec compartido: encender el micro apaga el altavoz, asi que solo se escucha
// cuando el juego esta en reposo (pantalla atenuada/apagada). micListen(false)
// devuelve el ES8311 al altavoz.
// ---------------------------------------------------------------------------

#define MIC_SAMPLES 256
#define MIC_RATE 16000
#define CLAP_LEVEL 9000    // pico de 16 bits que consideramos "palmada"

static bool micOn = false;
static bool micPending = false;
static int16_t micBuf[MIC_SAMPLES];
static uint32_t clapArmed = 0;

void micListen(bool enable) {
  if (enable == micOn) return;
  if (enable) {
    if (!M5.Mic.isEnabled()) return;
    audioCodecBusy(true);   // calla la tarea de audio antes de tocar el codec
    M5.Speaker.stop();
    delay(30);              // deja terminar el tono que pudiera estar sonando
    M5.Speaker.end();
    micOn = M5.Mic.begin();
    micPending = false;
    if (!micOn) audioCodecBusy(false);  // no se pudo: devuelve el altavoz
  } else {
    M5.Mic.end();
    M5.Speaker.begin();
    micOn = false;
    micPending = false;
    audioCodecBusy(false);
  }
}

bool clapDetected(uint32_t now) {
  if (!micOn) return false;
  if (!micPending) {
    micPending = M5.Mic.record(micBuf, MIC_SAMPLES, MIC_RATE);
    return false;
  }
  if (M5.Mic.isRecording()) return false;
  micPending = false;

  int16_t peak = 0;
  for (int i = 0; i < MIC_SAMPLES; i++) {
    int16_t v = micBuf[i] < 0 ? -micBuf[i] : micBuf[i];
    if (v > peak) peak = v;
  }
  if (peak < CLAP_LEVEL || now < clapArmed) return false;
  clapArmed = now + 1500;
  return true;
}
