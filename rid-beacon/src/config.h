// ===== Settings – edit these before flashing =====================================================
#pragma once

// Public part of your operator registration number (Germany: from the LBA, starts with "DEU").
// 16 characters. Leave out the hyphen and the secret 3 characters at the end (the build stops if the
// text is longer). Leave empty ("") if you have none.
#define OPERATOR_ID ""

// Drone ID. Empty = automatic from the chip ("ALK" + chip number, e.g. ALK3C61054A2F10).
// The app shows it when you pair the model.
#define UAS_ID ""

// Short text that is broadcast with it (max. 23 characters, no umlauts).
#define SELF_ID "Modellflug"

// Type: RID_UA_MULTIROTOR (copter), RID_UA_AEROPLANE (fixed wing), RID_UA_GLIDER (glider)
#define UA_TYPE RID_UA_MULTIROTOR

// EU category: 1 = open, 2 = specific. Class: 0 = none (self-built/legacy)
#define UA_CATEGORY 1
#define UA_CLASS 0

// GPS wiring: GPS TX -> GPS_RX_PIN of the board, GPS RX -> GPS_TX_PIN. Baud rate of the module.
#if defined(BOARD_XIAO_C3)
  #define GPS_RX_PIN 20   // D7
  #define GPS_TX_PIN 21   // D6
  #define LED_PIN -1      // no user LED
#elif defined(BOARD_C3_SUPERMINI)
  #define GPS_RX_PIN 4
  #define GPS_TX_PIN 5
  #define LED_PIN 8       // blue LED
  #define LED_ACTIVE_LOW 1
#else                     // classic ESP32 dev board
  #define GPS_RX_PIN 16
  #define GPS_TX_PIN 17
  #define LED_PIN 2
#endif
#ifndef LED_ACTIVE_LOW
  #define LED_ACTIVE_LOW 0
#endif
// Baud rate of the GPS module. 0 = find it automatically (tries 9600, 38400, 115200 and 57600).
#define GPS_BAUD 0

// Bluetooth transmit power. +6 dBm plus the small board antenna stays below the 10 dBm (EIRP per MHz)
// that apply to Bluetooth LE in Europe (EN 300 328). Do not raise it.
#define TX_POWER ESP_PWR_LVL_P6

// Take-off point: at least this many satellites and HDOP below this, for HOME_SECONDS without a break while the
// model stands still and the altitude stays within HOME_MAX_DRIFT_M of its average.
#define HOME_MIN_SATS 6
#define HOME_MAX_HDOP 2.5
#define HOME_SECONDS 20
#define HOME_MAX_SPEED_MS 1.5
#define HOME_MAX_DRIFT_M 4.0
// "In the air" after AIR_SECONDS above this height over the take-off point or above this speed. GPS altitude is
// easily 5 to 10 m off, lower values report flights that never happened.
#define AIR_HEIGHT_M 10.0
#define AIR_SPEED_MS 3.0
#define AIR_SECONDS 3
// "On the ground" again after LAND_SECONDS below this height and below this speed.
#define LAND_HEIGHT_M 6.0
#define LAND_SPEED_MS 1.5
#define LAND_SECONDS 10
