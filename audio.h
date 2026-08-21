#pragma once
#include <stdint.h>

// Efectos de sonido del juego (cola, no bloqueante). El orden coincide con la
// tabla SFX de audio.cpp.
enum Sfx : uint8_t {
  SFX_TAP = 0,  // tocar / boton
  SFX_EAT,      // comer
  SFX_PLAY,     // punto del minijuego / golpe
  SFX_HEART,    // le gusta / mimo
  SFX_HATCH,    // eclosion
  SFX_EVOLVE,   // evolucion
  SFX_MEDAL,    // medalla / hito
  SFX_DENY,     // accion no permitida
  SFX_BYE,      // despedida
  SFX_LEVEL,    // sube de nivel
  SFX_COUNT
};

void audioBegin();          // init del altavoz (M5.Speaker) + tarea de audio
void sfxPlay(uint8_t id);   // encola un efecto (no bloquea el loop)
void audioSetEnabled(bool on);
bool audioEnabled();

// Volumen en 5 pasos, ajustable desde la pantalla de ajustes y persistente.
// El altavoz de 1 W de la StopWatch va pegado a la muneca, asi que el tope
// del original resultaba escandaloso: por defecto se arranca bajo.
#define AUDIO_VOL_MIN 1
#define AUDIO_VOL_MAX 5
void audioSetVolume(uint8_t level);  // 1..5 (se recorta al rango)
uint8_t audioVolume();

// El ES8311 no puede grabar y reproducir a la vez. Mientras el microfono
// escucha (ver input.h), el altavoz esta cerrado: la tarea de audio se calla y
// sfxPlay() se queda solo con la vibracion.
void audioCodecBusy(bool busy);
