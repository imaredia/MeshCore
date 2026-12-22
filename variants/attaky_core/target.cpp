#include "target.h"

#include <Arduino.h>

AttakyCoreBoard board;

#if defined(P_LORA_SCLK)
static SPIClass spi(FSPI);  // Keep SX1262 separate from the HSPI display.
RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY, spi);
#else
RADIO_CLASS radio = new Module(P_LORA_NSS, P_LORA_DIO_1, P_LORA_RESET, P_LORA_BUSY);
#endif

WRAPPER_CLASS radio_driver(radio, board);

ESP32RTCClock fallback_clock;
AutoDiscoverRTCClock rtc_clock(fallback_clock);

#if ENV_INCLUDE_GPS
// Expand_LoRa-GPS ATGM336H on Serial1 (host RX=IO17 <- GPS TXD, TX=IO18).
NmeaGpsDriver gps_driver(Serial1);
MicroNMEALocationProvider nmea(gps_driver, &rtc_clock);
EnvironmentSensorManager sensors(nmea);
#else
EnvironmentSensorManager sensors;
#endif

#ifdef DISPLAY_CLASS
DISPLAY_CLASS display;

// AW9523-backed read provider for the face buttons (active-low -> LOW=pressed).
static int attaky_btn_level(uint8_t btn_id) {
  return board.buttonLevel(btn_id);
}

// UI_HAS_JOYSTICK nav mapping (consumed by UITask): user_btn -> KEY_ENTER,
// left -> KEY_LEFT, right -> KEY_RIGHT, back -> (triple) KEY_SELECT. Physical
// SELECT drives user_btn because HomeScreen actions are on KEY_ENTER.
MomentaryButton user_btn(ATTAKY_BTN_SELECT, 1000, true, false, false, attaky_btn_level);
MomentaryButton joystick_left(ATTAKY_BTN_LEFT, 1000, true, false, false, attaky_btn_level);
MomentaryButton joystick_right(ATTAKY_BTN_RIGHT, 1000, true, false, false, attaky_btn_level);
MomentaryButton back_btn(ATTAKY_BTN_L1, 1000, true, false, true, attaky_btn_level);
UITask ui_task(&board, &display);
#endif

#ifndef LORA_CR
#define LORA_CR 5
#endif

bool radio_init() {
  fallback_clock.begin();
  rtc_clock.begin(Wire);

  pinMode(39, OUTPUT);
  digitalWrite(39, HIGH); // deselect microSD on shared radio bus
#ifdef PAGER_ENHANCED
  // Attaky Mesh Series crystal-first probe. No transmission during detection.
  spi.begin(P_LORA_SCLK,P_LORA_MISO,P_LORA_MOSI);
  int st=radio.begin(LORA_FREQ,LORA_BW,LORA_SF,5,RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                     LORA_TX_POWER,16,0.0f,false);
  Serial.printf("Pager crystal probe=%d\n",st);
  if (st!=RADIOLIB_ERR_SPI_CMD_FAILED && st!=RADIOLIB_ERR_SPI_CMD_INVALID) return false;
  return radio.std_init(&spi) && radio.tcxoVoltage>0;
#else
  return radio.std_init(&spi);
#endif
}

mesh::LocalIdentity radio_new_identity() {
  RadioNoiseListener rng(radio);
  return mesh::LocalIdentity(&rng); // create new random identity
}
