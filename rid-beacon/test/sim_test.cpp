// Runs the real firmware (src/main.cpp) on a PC: simulated GPS in, Bluetooth messages out. The messages are
// checked with the official Open Drone ID library (opendroneid-core-c). Run it with test/run.sh.
#include "../src/main.cpp"
extern "C" {
#include "opendroneid.h"
}

uint32_t simMs = 0;
int ledLevel = 0;
SerialStub Serial;
GpsPort Serial1;
EspStub ESP;
std::vector<std::string> onAir;

static int bad = 0;
static void check(const char *what, double got, double want, double tol) {
  const bool ok = std::fabs(got - want) <= tol;
  if (!ok) bad++;
  printf("%s %s: %.7g (erwartet %.7g)\n", ok ? "ok  " : "FAIL", what, got, want);
}
static void check(const char *what, const std::string &got, const std::string &want) {
  if (got != want) bad++;
  printf("%s %s: '%s'\n", got == want ? "ok  " : "FAIL", what, got.c_str());
}

static void nmea(const char *body) {
  unsigned char c = 0;
  for (const char *p = body; *p; p++) c ^= *p;
  char line[160];
  snprintf(line, sizeof line, "$%s*%02X\r\n", body, c);
  Serial1.feed(line);
}
static std::string coord(double v, bool lat) {
  char b[32];
  const double a = std::fabs(v);
  const int d = (int)a;
  snprintf(b, sizeof b, lat ? "%02d%08.5f,%c" : "%03d%08.5f,%c", d, (a - d) * 60, lat ? (v < 0 ? 'S' : 'N') : (v < 0 ? 'W' : 'E'));
  return b;
}

static ODID_UAS_Data uas;
static int count[6];
// Runs the firmware for some seconds; fix = false sends NMEA without a position.
// noise = altitude jumps by this much up and down every second.
static void run(int seconds, bool fix, double lat, double lon, double msl, double kt, double course, double climb = 0, double noise = 0) {
  for (int s = 0; s < seconds; s++, msl += climb) {
    const int t = simMs / 1000;
    char g[160], r[160];
    if (fix) {
      snprintf(g, sizeof g, "GNGGA,1015%02d.00,%s,%s,1,09,1.10,%.1f,M,45.2,M,,", t % 60, coord(lat, true).c_str(), coord(lon, false).c_str(), msl + (s % 2 ? noise : -noise));
      snprintf(r, sizeof r, "GNRMC,1015%02d.00,A,%s,%s,%.1f,%.1f,150527,,,A", t % 60, coord(lat, true).c_str(), coord(lon, false).c_str(), kt, course);
    } else {
      snprintf(g, sizeof g, "GNGGA,,,,,,0,00,99.99,,,,,,");
      snprintf(r, sizeof r, "GNRMC,,V,,,,,,,,,,N");
    }
    nmea(r); nmea(g);
    for (int i = 0; i < 100; i++) { loop(); simMs += 10; }
  }
  for (const std::string &a : onAir) {
    const uint8_t *b = (const uint8_t *)a.data();
    if (a.size() != 31 || b[0] != 30 || b[1] != 0x16 || b[2] != 0xFA || b[3] != 0xFF || b[4] != 0x0D) { bad++; printf("FAIL Bluetooth-Rahmen\n"); }
    const int type = b[6] >> 4;
    if (type < 6) count[type]++;
    if (decodeOpenDroneID(&uas, b + 6) == ODID_MESSAGETYPE_INVALID) { bad++; printf("FAIL Nachricht Typ %d nicht lesbar\n", type); }
  }
  onAir.clear();
}

int main() {
  setvbuf(stdout, nullptr, _IONBF, 0);
  simMs = 4294967295u - 40000u; // the millisecond counter overflows during the test
  Serial1.moduleBaud = 38400;   // not the first rate that is tried
  odid_initUasData(&uas);
  setup();

  printf("--- ohne GPS\n");
  run(10, false, 0, 0, 0, 0, 0);
  check("Baudrate gefunden", Serial1.baud, 38400, 0);
  check("Position unbekannt", uas.Location.Latitude, 0, 0);
  check("Status unbekannt", uas.Location.Status, ODID_STATUS_UNDECLARED, 0);
  check("GPS-Hoehe unbekannt", uas.Location.AltitudeGeo, INV_ALT, 0);
  check("Kennung", uas.BasicID[0].UASID, "ALK102F4A05613C");

  printf("--- am Boden\n");
  run(10, true, 52.3105, 9.9640, 80, 0, 0, -2); // the altitude drifts right after the first fix
  check("noch kein Startpunkt bei Drift", uas.Location.Status, ODID_STATUS_UNDECLARED, 0);
  run(15, true, 52.3105, 9.9640, 60, 0, 0);
  check("noch kein Startpunkt nach 15 s", uas.Location.Status, ODID_STATUS_UNDECLARED, 0);
  run(40, true, 52.3105, 9.9640, 60, 0, 0, 0, 2);
  run(2, true, 52.3105, 9.9640, 60, 0, 0);
  check("Status Boden", uas.Location.Status, ODID_STATUS_GROUND, 0);
  check("Breite", uas.Location.Latitude, 52.3105, 2e-7);
  check("Laenge", uas.Location.Longitude, 9.9640, 2e-7);
  check("Hoehe ueber Ellipsoid (60 + 45,2 m)", uas.Location.AltitudeGeo, 105.2, 0.5);
  check("Hoehe ueber Start", uas.Location.Height, 0, 0.5);
  check("Startpunkt Breite", uas.System.OperatorLatitude, 52.3105, 2e-7);
  check("Startpunkt Hoehe", uas.System.OperatorAltitudeGeo, 105.2, 0.5);
  check("EU-Kategorie offen", uas.System.CategoryEU, ODID_CATEGORY_EU_OPEN, 0);
  check("Text", uas.SelfID.Desc, "Modellflug");
  int on = 0;
  for (int i = 0; i < 400; i++) { loop(); simMs += 10; on += ledLevel == (LED_ACTIVE_LOW ? 0 : 1); }
  check("LED-Blitze: 0,2 s von 4 s an", on, 20, 2);
  onAir.clear();

  printf("--- GPS-Rauschen am Boden\n");
  for (int i = 0; i < 10; i++) {
    run(5, true, 52.3105, 9.9640, 67, 1.0, 0, 0, 2);   // 5 to 9 m too high
    run(2, true, 52.3105, 9.9640, 74, 1.0, 0);         // short peak of 14 m
    check("bleibt am Boden", uas.Location.Status, ODID_STATUS_GROUND, 0);
  }
  run(6, true, 52.3105, 9.9640, 60, 0, 0);

  printf("--- im Flug\n");
  memset(count, 0, sizeof count);
  run(20, true, 52.3120, 9.9600, 75, 24.3, 359.7, 2);
  check("Status Luft", uas.Location.Status, ODID_STATUS_AIRBORNE, 0);
  check("Geschwindigkeit m/s", uas.Location.SpeedHorizontal, 12.5, 0.25);
  check("Kurs 359,7 wird 0", uas.Location.Direction, 0, 0);
  check("Steigen m/s", uas.Location.SpeedVertical, 2, 0.5);
  check("Hoehe ueber Start", uas.Location.Height, 53, 1);
  check("Uhrzeit s in der Stunde", uas.Location.TimeStamp, 15 * 60 + ((simMs / 1000) - 1) % 60, 1.1);
  check("Position je 20 s", count[1], 50, 1); // 2 per second, and the free operator slot as well
  check("Kennung je 20 s", count[0], 10, 1);
  check("System je 20 s", count[4], 10, 1);

  printf("--- Schweben und Landung\n");
  run(30, true, 52.3120, 9.9600, 70, 0, 0);
  check("Schweben in 10 m bleibt Luft", uas.Location.Status, ODID_STATUS_AIRBORNE, 0);
  run(8, true, 52.3105, 9.9640, 62, 0, 0);
  check("8 s nach der Landung noch Luft", uas.Location.Status, ODID_STATUS_AIRBORNE, 0);
  run(6, true, 52.3105, 9.9640, 62, 0, 0);
  check("danach Boden", uas.Location.Status, ODID_STATUS_GROUND, 0);
  run(5, true, 52.3105, 9.9640, 64, 10, 90);
  check("flacher Start ueber die Geschwindigkeit", uas.Location.Status, ODID_STATUS_AIRBORNE, 0);

  printf("--- GPS-Ausfall\n");
  run(8, false, 0, 0, 0, 0, 0);
  check("keine alte Position", uas.Location.Latitude, 0, 0);

  printf(bad ? "\n%d Fehler\n" : "\nAlles in Ordnung\n", bad);
  return bad ? 1 : 0;
}
