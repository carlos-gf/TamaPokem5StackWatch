#include "rtcbat.h"
#include "board_config.h"
#include <M5Unified.h>
#include <time.h>

// ---------------------------------------------------------------------------
// RTC RX8130CE
// ---------------------------------------------------------------------------

static bool rtcOk = false;

bool rtcBegin() {
  rtcOk = M5.Rtc.isEnabled();
  if (!rtcOk) Serial.println("RX8130CE no detectado");
  return rtcOk;
}

uint32_t rtcEpoch() {
  if (!rtcOk) return 0;
  auto dt = M5.Rtc.getDateTime();
  if (dt.date.year < 2025 || dt.date.year > 2120) return 0;  // sin hora valida
  struct tm tmv = {};
  tmv.tm_year = dt.date.year - 1900;
  tmv.tm_mon = dt.date.month - 1;
  tmv.tm_mday = dt.date.date;
  tmv.tm_hour = dt.time.hours;
  tmv.tm_min = dt.time.minutes;
  tmv.tm_sec = dt.time.seconds;
  time_t e = mktime(&tmv);  // TZ por defecto = UTC, consistente con gmtime_r
  return e > 0 ? (uint32_t)e : 0;
}

void rtcSetEpoch(uint32_t e) {
  if (!rtcOk) return;
  time_t tt = e;
  struct tm tmv;
  gmtime_r(&tt, &tmv);
  M5.Rtc.setDateTime(&tmv);
}

// ---------------------------------------------------------------------------
// PMU M5PM1
// ---------------------------------------------------------------------------

bool batBegin() {
  // M5.begin() ya inicializa el PMU; aqui solo se informa.
  bool ok = M5.Power.getType() != m5::Power_Class::pmic_t::pmic_unknown;
  if (!ok) Serial.println("PMU no detectado");
  return ok;
}

// En la Waveshare habia que encender a mano el rail BLDO1 del AXP2101 antes de
// arrancar el display. Aqui lo hace M5.begin() por el expansor M5IOE1, asi que
// esta funcion se conserva solo para no tocar la secuencia de setup().
void pmuEnablePanel() {}

int batPercent() {
  int32_t p = M5.Power.getBatteryLevel();
  if (p < 0) return -1;
  return p > 100 ? 100 : (int)p;
}

bool batCharging() {
  return M5.Power.isCharging() == m5::Power_Class::is_charging;
}

// El M5PM1 no expone un detector de VBUS aparte: si esta cargando, hay USB.
// Solo se usa para subir el brillo cuando esta enchufado.
bool usbPresent() { return batCharging(); }

// ---------------------------------------------------------------------------
// Boton PWR
// ---------------------------------------------------------------------------

void pwrSetup() {}  // M5Unified enruta la tecla del PM1 a M5.BtnPWR

bool pwrShortPressed() { return M5.BtnPWR.wasClicked(); }

// ---------------------------------------------------------------------------
// Motor de vibracion (M5IOE1 PYG9). Pulso no bloqueante: buzz() apunta cuando
// hay que apagarlo y buzzUpdate() lo apaga desde el loop.
// ---------------------------------------------------------------------------

static uint32_t buzzUntil = 0;
static bool buzzOn = false;

void buzz(uint8_t level, uint16_t ms) {
  if (level == 0 || ms == 0) return;
  M5.Power.setVibration(level);
  buzzOn = true;
  buzzUntil = millis() + ms;
}

void buzzUpdate(uint32_t now) {
  if (buzzOn && (int32_t)(now - buzzUntil) >= 0) {
    M5.Power.setVibration(0);
    buzzOn = false;
  }
}
