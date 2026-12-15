// AeroLookout Beacon – a small Remote ID transmitter for models and self-built drones.
// ESP32 (C3/S3/classic) + any NMEA GPS module. Broadcasts the position over Bluetooth in the
// ASTM F3411 / EN 4709-002 format, so AeroLookout (and other Remote ID apps) can show the model.
// NOT a certified Remote ID module. See README.md.
#include <Arduino.h>
#include <NimBLEDevice.h>
#include <TinyGPSPlus.h>
#include "rid_encode.h"
#include "config.h"

// The build stops here if a text in config.h is too long. This also keeps the secret characters of the
// operator number from being broadcast ("DEU" + 13 characters = 16; with "-xyz" it would be 20).
static_assert(sizeof(OPERATOR_ID) - 1 <= 16, "OPERATOR_ID: nur die 16 oeffentlichen Zeichen, ohne Bindestrich und ohne die 3 geheimen Zeichen");
static_assert(sizeof(UAS_ID) - 1 <= 20, "UAS_ID: hoechstens 20 Zeichen");
static_assert(sizeof(SELF_ID) - 1 <= 23, "SELF_ID: hoechstens 23 Zeichen");

static TinyGPSPlus gps;
// GGA field 11: height of the geoid above the WGS84 ellipsoid. GPS modules report the altitude above
// sea level, Remote ID wants it above the ellipsoid (in Germany about 34 to 50 m more).
static TinyGPSCustom geoidGP(gps, "GPGGA", 11), geoidGN(gps, "GNGGA", 11);
static NimBLEAdvertising *adv;
static char uasId[21];

static struct {
  bool set = false;
  double lat = 0, lon = 0;
  float alt = 0;
} home;

static bool inAir = false;
static uint8_t counters[6];
static float vspeed = 0, lastAlt = NAN;
static uint32_t lastAltMs = 0;

// Days since 1970-01-01 for a calendar date (Howard Hinnant's algorithm).
static long daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}

static uint32_t gpsUnixTime() {
  if (!gps.date.isValid() || !gps.time.isValid() || gps.date.year() < 2024) return 0;
  return (uint32_t)(daysFromCivil(gps.date.year(), gps.date.month(), gps.date.day()) * 86400L +
                    gps.time.hour() * 3600L + gps.time.minute() * 60L + gps.time.second());
}

static float geoidSep() {
  if (geoidGN.isValid() && *geoidGN.value()) return atof(geoidGN.value());
  if (geoidGP.isValid() && *geoidGP.value()) return atof(geoidGP.value());
  return 0;
}

// Opens the GPS port. With GPS_BAUD 0 it changes the speed until valid NMEA sentences arrive.
static void gpsPort() {
  static const uint32_t rates[] = {9600, 38400, 115200, 57600};
  static uint8_t i = 0;
  static uint32_t since = 0;
  static bool open = false;
  if (open && (GPS_BAUD != 0 || gps.passedChecksum() > 0 || millis() - since < 3000)) return;
  if (open) { Serial1.end(); i = (i + 1) % 4; }
  const uint32_t baud = GPS_BAUD ? GPS_BAUD : rates[i];
  Serial1.begin(baud, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);
  open = true; since = millis();
  Serial.printf("GPS-Schnittstelle: %lu Baud\n", (unsigned long)baud);
}

static void send(const uint8_t *msg, int type) {
  uint8_t raw[31];
  rid_ble_adv(raw, msg, counters[type]++);
  NimBLEAdvertisementData d;
  d.addData(std::string((const char *)raw, sizeof raw));
  adv->stop();
  adv->setAdvertisementData(d);
  adv->start();
}

static bool fixOk() {
  return gps.location.isValid() && gps.location.age() < 3000 && gps.altitude.isValid();
}

// Take-off point: good reception for HOME_SECONDS without a break while the model stands still. The altitude of
// small modules drifts a lot right after the first fix, so it is averaged and a drift starts the wait again.
// Called once per GPS altitude.
static void findHome(float alt) {
  static uint32_t since = 0;
  static double sum = 0;
  static unsigned n = 0;
  const bool good = gps.satellites.value() >= HOME_MIN_SATS && gps.hdop.isValid() && gps.hdop.hdop() < HOME_MAX_HDOP &&
                    !(gps.speed.isValid() && gps.speed.mps() > HOME_MAX_SPEED_MS);
  if (!good) { n = 0; return; }
  if (n && fabs(alt - sum / n) > HOME_MAX_DRIFT_M) n = 0;
  if (!n) { sum = 0; since = millis(); }
  sum += alt; n++;
  if (millis() - since < HOME_SECONDS * 1000UL) return;
  home.set = true;
  home.lat = gps.location.lat(); home.lon = gps.location.lng(); home.alt = sum / n;
  Serial.printf("Startpunkt gesetzt: %.6f %.6f %.1f m\n", home.lat, home.lon, home.alt);
}

// "In the air" and "on the ground" only change after a few seconds, so GPS noise on the ground does not look
// like a flight. Called once per GPS altitude.
static void updateAir(float alt) {
  static uint32_t since = 0;
  static bool pending = false;
  const float height = alt - home.alt;
  const float speed = gps.speed.isValid() ? gps.speed.mps() : 0;
  const bool change = inAir ? (height < LAND_HEIGHT_M && speed < LAND_SPEED_MS) : (height > AIR_HEIGHT_M || speed > AIR_SPEED_MS);
  if (!change) { pending = false; return; }
  if (!pending) { pending = true; since = millis(); }
  if (millis() - since < (inAir ? LAND_SECONDS : AIR_SECONDS) * 1000UL) return;
  inAir = !inAir;
  pending = false;
}

static void buildLocation(uint8_t *m) {
  if (!fixOk()) {
    // No position yet: lat/lon 0 = "unknown"; the app lists the ID as "waiting for GPS".
    rid_location(m, RID_ST_UNDECLARED, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1);
    return;
  }
  const float alt = gps.altitude.meters();
  const float height = home.set ? alt - home.alt : 0;
  const float speed = gps.speed.isValid() ? gps.speed.mps() : 0;
  const float course = gps.course.isValid() ? gps.course.deg() : 0;
  const int tenths = gps.time.isValid() ? (gps.time.minute() * 60 + gps.time.second()) * 10 + gps.time.centisecond() / 10 : -1;
  rid_location(m, home.set ? (inAir ? RID_ST_AIRBORNE : RID_ST_GROUND) : RID_ST_UNDECLARED,
               gps.location.lat(), gps.location.lng(), alt + geoidSep(), 1, height, home.set ? 1 : 0, course, speed, vspeed, tenths);
}

void setup() {
  Serial.begin(115200);
  if (LED_PIN >= 0) pinMode(LED_PIN, OUTPUT);

  if (strlen(UAS_ID)) strncpy(uasId, UAS_ID, 20);
  else snprintf(uasId, sizeof uasId, "ALK%012llX", ESP.getEfuseMac() & 0xFFFFFFFFFFFFULL);

  NimBLEDevice::init("");
  NimBLEDevice::setPower(TX_POWER);
  adv = NimBLEDevice::getAdvertising();
  adv->setAdvertisementType(BLE_GAP_CONN_MODE_NON);
  adv->setScanResponse(false);
  adv->setMinInterval(160); // 100 ms (units of 0.625 ms)
  adv->setMaxInterval(176);
  Serial.printf("AeroLookout Beacon – Drohnen-ID: %s\n", uasId);
}

void loop() {
  gpsPort();
  while (Serial1.available()) gps.encode(Serial1.read());

  // Once per GPS altitude: vertical speed (smoothed), take-off point, ground/air.
  if (fixOk() && gps.altitude.isUpdated()) {
    const float a = gps.altitude.meters();
    const uint32_t now = millis();
    if (!isnan(lastAlt) && now > lastAltMs) vspeed = 0.7f * vspeed + 0.3f * (a - lastAlt) * 1000.0f / (now - lastAltMs);
    lastAlt = a; lastAltMs = now;
    if (home.set) updateAir(a);
    else findHome(a);
  }

  // LED: blinks fast while searching for GPS, slowly once the take-off point is set.
  if (LED_PIN >= 0) {
    const bool on = home.set ? (millis() % 2000) < 100 : (millis() % 400) < 200;
    digitalWrite(LED_PIN, LED_ACTIVE_LOW ? !on : on);
  }

  // Every 250 ms the next message: location every 0.5 s, the others every 2 s.
  static uint32_t last = 0;
  static uint8_t slot = 0;
  if (millis() - last < 250) return;
  last = millis();
  uint8_t m[RID_MSG_SIZE];
  switch (slot++ & 7) {
    case 1: rid_basic(m, uasId, UA_TYPE); send(m, 0); break;
    case 3:
      rid_system(m, home.set ? home.lat : 0, home.set ? home.lon : 0, home.alt + geoidSep(), home.set ? 1 : 0, UA_CATEGORY, UA_CLASS, gpsUnixTime());
      send(m, 4); break;
    case 5:
      if (strlen(OPERATOR_ID)) { rid_operator(m, OPERATOR_ID); send(m, 5); }
      else { buildLocation(m); send(m, 1); }
      break;
    case 7: rid_selfid(m, SELF_ID); send(m, 3); break;
    default: buildLocation(m); send(m, 1); break;
  }

  static uint32_t lastLog = 0;
  if (millis() - lastLog > 5000) {
    lastLog = millis();
    Serial.printf("%s, GPS: %s, %lu Zeichen, %u Satelliten, HDOP %.1f, Hoehe ueber Start %.1f m%s\n", uasId, fixOk() ? "Fix" : "kein Fix", (unsigned long)gps.charsProcessed(),
                  (unsigned)gps.satellites.value(), gps.hdop.hdop(), home.set && fixOk() ? gps.altitude.meters() - home.alt : 0.0f,
                  inAir ? ", in der Luft" : "");
  }
}
