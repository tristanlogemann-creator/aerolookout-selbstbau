// Remote ID messages (ASTM F3411 / ASD-STAN EN 4709-002, "OpenDroneID" format), 25 bytes each.
// Plain C without Arduino so the encoder can be tested on a PC against the AeroLookout decoder
// (hardware/rid-beacon/test). Same layout as encode* in app/src/core/remoteid.js.
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

#define RID_MSG_SIZE 25
#define RID_PROTO 2            /* protocol version in the low nibble of byte 0 */
#define RID_EPOCH_2019 1546300800UL

enum { RID_UA_AEROPLANE = 1, RID_UA_MULTIROTOR = 2, RID_UA_GLIDER = 6, RID_UA_OTHER = 15 };
enum { RID_ST_UNDECLARED = 0, RID_ST_GROUND = 1, RID_ST_AIRBORNE = 2 };

static inline void rid_w16(uint8_t *b, int o, uint32_t v) { b[o] = v & 255; b[o + 1] = (v >> 8) & 255; }
static inline void rid_w32(uint8_t *b, int o, uint32_t v) { b[o] = v & 255; b[o + 1] = (v >> 8) & 255; b[o + 2] = (v >> 16) & 255; b[o + 3] = (v >> 24) & 255; }
static inline void rid_str(uint8_t *b, int o, int n, const char *s) {
  int len = s ? (int)strlen(s) : 0;
  for (int i = 0; i < n; i++) b[o + i] = i < len ? (uint8_t)s[i] : 0;
}
/* Altitudes: (m + 1000) * 2, 0 = unknown. */
static inline uint16_t rid_alt(float m, int known) { return known ? (uint16_t)lroundf((m + 1000.0f) * 2.0f) : 0; }

/* Basic ID: idType 1 = serial number, uaType see RID_UA_*. */
static inline void rid_basic(uint8_t *b, const char *uasId, int uaType) {
  memset(b, 0, RID_MSG_SIZE);
  b[0] = (0 << 4) | RID_PROTO;
  b[1] = (1 << 4) | (uaType & 15);
  rid_str(b, 2, 20, uasId);
}

/* Location: track in degrees, speed in m/s, vspeed in m/s, heights in m. altGeo is the height above the
   WGS84 ellipsoid (NOT above sea level). tenths = 1/10 s in the hour. */
static inline void rid_location(uint8_t *b, int status, double lat, double lon, float altGeo, int altKnown,
                                float height, int heightKnown, float track, float speed, float vspeed, int tenths) {
  memset(b, 0, RID_MSG_SIZE);
  b[0] = (1 << 4) | RID_PROTO;
  int tr = (int)lroundf(track) % 360;                  /* 359.6 -> 0 */
  if (tr < 0) tr += 360;
  int ew = tr >= 180;
  int mult = speed > 63.75f;
  b[1] = (uint8_t)((status << 4) | (ew ? 2 : 0) | (mult ? 1 : 0)); /* height type 0 = over take-off */
  b[2] = (uint8_t)(ew ? tr - 180 : tr);
  long sp = mult ? lroundf((speed - 63.75f) / 0.75f) : lroundf(speed / 0.25f);
  b[3] = (uint8_t)(sp > 254 ? 254 : sp < 0 ? 0 : sp);
  long vs = lroundf(vspeed / 0.5f);
  if (vs > 124) vs = 124;
  if (vs < -124) vs = -124;                            /* +-62 m/s, 63 = unknown */
  b[4] = (uint8_t)(int8_t)vs;
  rid_w32(b, 5, (uint32_t)(int32_t)llround(lat * 1e7));
  rid_w32(b, 9, (uint32_t)(int32_t)llround(lon * 1e7));
  rid_w16(b, 13, 0);                                   /* no barometer */
  rid_w16(b, 15, rid_alt(altGeo, altKnown));
  rid_w16(b, 17, rid_alt(height, heightKnown));
  if (status != RID_ST_UNDECLARED || altKnown) {
    b[19] = 0x3a;  /* vertical accuracy < 25 m, horizontal < 10 m (cautious values for a small GPS) */
    b[20] = 0x03;  /* speed accuracy < 1 m/s */
  }                /* otherwise 0 = unknown */
  rid_w16(b, 21, tenths < 0 ? 0xffff : (uint32_t)tenths);
}

/* Self ID: free text (e.g. "Modellflug"). */
static inline void rid_selfid(uint8_t *b, const char *text) {
  memset(b, 0, RID_MSG_SIZE);
  b[0] = (3 << 4) | RID_PROTO;
  rid_str(b, 2, 23, text);
}

/* System: operator position (here the take-off point, opLocType 0), EU category/class, time. */
static inline void rid_system(uint8_t *b, double opLat, double opLon, float opAlt, int altKnown,
                              int category, int uaClass, uint32_t unixTime) {
  memset(b, 0, RID_MSG_SIZE);
  b[0] = (4 << 4) | RID_PROTO;
  b[1] = (1 << 2) | 0;                                 /* classification EU, operator location = take-off */
  rid_w32(b, 2, (uint32_t)(int32_t)llround(opLat * 1e7));
  rid_w32(b, 6, (uint32_t)(int32_t)llround(opLon * 1e7));
  rid_w16(b, 10, 1);                                   /* area count */
  b[12] = 0;                                           /* area radius */
  rid_w16(b, 13, 0); rid_w16(b, 15, 0);                /* area ceiling/floor unknown */
  b[17] = (uint8_t)(((category & 15) << 4) | (uaClass & 15));
  rid_w16(b, 18, rid_alt(opAlt, altKnown));
  rid_w32(b, 20, unixTime > RID_EPOCH_2019 ? unixTime - RID_EPOCH_2019 : 0);
}

/* Operator ID: the public part of the operator registration number. */
static inline void rid_operator(uint8_t *b, const char *operatorId) {
  memset(b, 0, RID_MSG_SIZE);
  b[0] = (5 << 4) | RID_PROTO;
  b[1] = 0;
  rid_str(b, 2, 20, operatorId);
}

/* Legacy Bluetooth advertisement (31 bytes): AD length, 0x16 service data, UUID 0xFFFA,
   app code 0x0D, message counter, message. */
static inline int rid_ble_adv(uint8_t *out, const uint8_t *msg, uint8_t counter) {
  out[0] = 30; out[1] = 0x16; out[2] = 0xFA; out[3] = 0xFF; out[4] = 0x0D; out[5] = counter;
  memcpy(out + 6, msg, RID_MSG_SIZE);
  return 31;
}
