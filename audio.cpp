#include "audio.h"
#include "rtcbat.h"  // buzz(): motor de vibracion
#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// Audio de la StopWatch. El codec sigue siendo un ES8311, pero aqui el
// amplificador (AW8737A) y su linea de habilitacion cuelgan del expansor
// M5IOE1, asi que en vez del driver a mano del TamaPoke original se usa
// M5.Speaker: M5Unified ya conoce los pines I2S, el codec y el enable.
//
// Los efectos son los mismos tonos cuadrados estilo Game Boy, reproducidos
// desde una tarea aparte para no bloquear el loop de juego.
// ---------------------------------------------------------------------------

struct Note { uint16_t f, ms; };

static const Note N_TAP[]    = {{880, 35}};
static const Note N_EAT[]    = {{660, 45}, {0, 12}, {660, 45}};
static const Note N_PLAY[]   = {{784, 45}, {988, 60}};
static const Note N_HEART[]  = {{1047, 55}, {1319, 90}};
static const Note N_HATCH[]  = {{523, 80}, {659, 80}, {784, 110}, {1047, 170}};
static const Note N_EVOLVE[] = {{523, 80}, {659, 80}, {784, 80}, {1047, 90}, {1319, 230}};
static const Note N_MEDAL[]  = {{784, 70}, {0, 25}, {784, 70}, {0, 25}, {1047, 200}};
static const Note N_DENY[]   = {{300, 110}, {200, 170}};
static const Note N_BYE[]    = {{784, 150}, {659, 150}, {523, 280}};
static const Note N_LEVEL[]  = {{784, 70}, {1047, 130}};

struct SfxDef { const Note *n; uint8_t len; };
static const SfxDef SFX[SFX_COUNT] = {
  {N_TAP, 1}, {N_EAT, 3}, {N_PLAY, 2}, {N_HEART, 2}, {N_HATCH, 4},
  {N_EVOLVE, 5}, {N_MEDAL, 5}, {N_DENY, 2}, {N_BYE, 3}, {N_LEVEL, 2},
};

// Vibracion asociada a cada efecto (nivel, ms). La StopWatch lleva motor y el
// juego ya llama a sfxPlay() justo en los momentos que merecen un toque en la
// muneca, asi que se aprovecha ese mismo punto. El interruptor de sonido de los
// ajustes silencia las dos cosas.
struct Haptic { uint8_t level; uint16_t ms; };
static const Haptic HAPTIC[SFX_COUNT] = {
  {40, 25},    // TAP
  {50, 30},    // EAT
  {60, 30},    // PLAY
  {70, 45},    // HEART
  {120, 160},  // HATCH
  {130, 220},  // EVOLVE
  {100, 120},  // MEDAL
  {90, 90},    // DENY
  {80, 200},   // BYE
  {70, 60},    // LEVEL
};

// Pasos de volumen -> valor real de M5.Speaker (0-255). No es lineal a proposito:
// los saltos de abajo se notan mas que los de arriba.
static const uint8_t VOL_STEPS[AUDIO_VOL_MAX + 1] = { 0, 40, 70, 105, 150, 200 };
static uint8_t gVol = 2;   // por defecto: audible sin molestar

static bool gReady = false;
static bool gOn = true;
static volatile bool gCodecBusy = false;  // el micro tiene tomado el ES8311
static QueueHandle_t gQ = nullptr;

static void audioTask(void *) {
  uint8_t id;
  for (;;) {
    if (xQueueReceive(gQ, &id, portMAX_DELAY) && gOn && gReady && !gCodecBusy &&
        id < SFX_COUNT) {
      const SfxDef &d = SFX[id];
      for (uint8_t i = 0; i < d.len && !gCodecBusy; i++) {
        if (d.n[i].f) M5.Speaker.tone(d.n[i].f, d.n[i].ms);
        vTaskDelay(pdMS_TO_TICKS(d.n[i].ms));
      }
      if (!gCodecBusy) M5.Speaker.stop();
    }
  }
}

void audioBegin() {
  if (!M5.Speaker.isEnabled()) {
    Serial.println("altavoz no disponible (audio off)");
    return;
  }
  M5.Speaker.begin();

  Preferences p;
  p.begin("tamapoke", true);
  gOn = p.getBool("snd", true);
  gVol = p.getUChar("vol", 2);
  p.end();
  if (gVol < AUDIO_VOL_MIN) gVol = AUDIO_VOL_MIN;
  if (gVol > AUDIO_VOL_MAX) gVol = AUDIO_VOL_MAX;
  M5.Speaker.setVolume(VOL_STEPS[gVol]);

  gReady = true;
  gQ = xQueueCreate(8, sizeof(uint8_t));
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 1, nullptr, 0);
  sfxPlay(SFX_HATCH);  // jingle de arranque (confirma que suena)
}

void sfxPlay(uint8_t id) {
  if (id >= SFX_COUNT || !gOn) return;
  buzz(HAPTIC[id].level, HAPTIC[id].ms);                 // el motor no depende del codec
  if (gReady && !gCodecBusy && gQ) xQueueSend(gQ, &id, 0);  // descarta si esta llena
}

// Llamado por micListen(): cede o recupera el codec.
void audioCodecBusy(bool busy) {
  gCodecBusy = busy;
  if (busy && gQ) {
    uint8_t drop;
    while (xQueueReceive(gQ, &drop, 0) == pdTRUE) {}  // vacia lo pendiente
  }
}

void audioSetVolume(uint8_t level) {
  if (level < AUDIO_VOL_MIN) level = AUDIO_VOL_MIN;
  if (level > AUDIO_VOL_MAX) level = AUDIO_VOL_MAX;
  if (level == gVol) return;
  gVol = level;
  M5.Speaker.setVolume(VOL_STEPS[gVol]);
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("vol", gVol);
  p.end();
}

uint8_t audioVolume() { return gVol; }

void audioSetEnabled(bool on) {
  gOn = on;
  if (!on) M5.Speaker.stop();
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("snd", on);
  p.end();
}
bool audioEnabled() { return gOn; }
