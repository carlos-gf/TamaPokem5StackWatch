#pragma once
#include <Arduino.h>

// Reloj y bateria de la M5Stack StopWatch. Misma API que el TamaPoke original;
// por debajo ya no hay PCF85063 + AXP2101 sino el RX8130CE y el M5PM1 de la
// placa, ambos gestionados por M5Unified.

// RTC RX8130CE: hora persistente mientras la placa tenga alimentacion
bool rtcBegin();
uint32_t rtcEpoch();             // segundos unix; 0 si el RTC no es valido
void rtcSetEpoch(uint32_t e);

// PMU M5PM1: estado de la bateria (450 mAh)
bool batBegin();
void pmuEnablePanel();           // no-op: M5.begin() ya enciende el panel via M5IOE1
int batPercent();                // 0-100, -1 si no hay bateria conectada
bool batCharging();
bool usbPresent();

// Boton PWR: pulsacion larga = apagado fisico (el RTC sigue vivo);
// la pulsacion corta la captura el firmware (pantalla on/off)
void pwrSetup();
bool pwrShortPressed();  // sondear en el loop, despues de M5.update()

// Motor de vibracion (M5IOE1 PYG9). No existia en la Waveshare.
void buzz(uint8_t level, uint16_t ms);   // encola un pulso, no bloquea
void buzzUpdate(uint32_t now);           // llamar desde el loop
