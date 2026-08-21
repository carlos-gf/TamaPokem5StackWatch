#pragma once

// ---------------------------------------------------------------------------
// M5Stack StopWatch (C152) - ESP32-S3R8, 16MB flash, 8MB OPI PSRAM
//
// Casi todo el hardware lo gestiona M5Unified/M5GFX (board_M5StopWatch): panel,
// tactil, RTC, PMU, altavoz, microfono, botones y expansor de IO. Este fichero
// solo documenta el mapa de pines y guarda las constantes que usa el juego.
//
// Fuente: docs.m5stack.com/en/core/StopWatch
// ---------------------------------------------------------------------------

// Pantalla AMOLED redonda 466x466, driver CO5300 por QSPI.
// MISMO panel y MISMA resolucion que la Waveshare 1.75 del TamaPoke original,
// asi que toda la maquetacion del juego se conserva pixel a pixel.
#define LCD_WIDTH 466
#define LCD_HEIGHT 466

// Rotacion del panel. La Waveshare iba montada girada 180 (mirrorXY en el
// tactil); en la StopWatch M5GFX ya entrega la orientacion correcta.
// Si la imagen apareciera del reves, poner 2.
#define SCREEN_ROTATION 0

// --- Pines (informativo: los programa M5GFX, no el juego) ------------------
// CO5300 QSPI:   CS G39 | SCK G40 | TE G38 | D0 G41 | D1 G42 | D2 G46 | D3 G45
//                RESET y alimentacion via expansor M5IOE1 (PYG5 / PYG8)
// Tactil CST820B: I2C G47(SDA) / G48(SCL), addr 0x15, INT G13, RST via M5IOE1
// Audio ES8311:  MCLK G18 | BCLK G17 | ASDOUT G16 | LRCK G15 | DSDIN G21
//                amplificador AW8737A, EN via M5IOE1 (PYG10)
// IMU BMI270:    I2C 0x68     RTC RX8130CE: I2C 0x32     PMU: M5PM1
// Motor vibr.:   M5IOE1 PYG9 (PWM)  ->  M5.Power.setVibration()
// Botones:       KEYA G2 (amarillo) = M5.BtnA | KEYB G1 (azul) = M5.BtnB
// Grove HY2.0-4P: G10 / G11
//
// NO HAY RANURA microSD. Los sprites viven comprimidos en una particion de
// flash ("assets"); ver assets.h y tools/pack_assets.py.

// Particion de datos donde vive la imagen de sprites (ver partitions.csv).
#define ASSETS_PARTITION_LABEL "assets"

// Traza de arranque. Con esto a 1, cada paso de setup() se escribe en la
// pantalla segun ocurre. Si la placa se reinicia a medias, el ultimo renglon
// visible es el paso que la mato: es la unica forma de depurar aqui sin
// consola serie fiable (el panico del ESP32-S3 no siempre sale por USB).
// Poner a 0 cuando el arranque sea estable.
#define BOOT_TRACE 1

// Brillo maximo del AMOLED. La StopWatch lleva bateria de 450 mAh (la mitad
// que la Waveshare), asi que se es algo mas conservador con la pantalla.
#define BRIGHT_ACTIVE_USB 180
#define BRIGHT_ACTIVE_BAT 130
#define BRIGHT_SLEEP 25
