/*
 * kcan_proto.cpp - siehe kcan_proto.h (gleich in BMW_i3_WiCAN und BMW_i3_KCAN)
 */
#include "kcan_proto.h"
#include <string.h>
#include "mbedtls/md.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ecdh.h"
#include "mbedtls/bignum.h"

static const uint8_t MAGIC[3] = { 'i', '3', 'K' };

static void hmac(const uint8_t *key, size_t klen, const uint8_t *d, size_t n, uint8_t out[32]) {
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), key, klen, d, n, out);
}

void kp_head(KpHead &h, KpType t) {
  memcpy(h.magic, MAGIC, 3);
  h.ver = KP_VERSION;
  h.type = t;
}

uint8_t kp_type(const uint8_t *d, size_t len) {
  if (len < sizeof(KpHead) || memcmp(d, MAGIC, 3) != 0 || d[3] != KP_VERSION) return 0;
  switch (d[4]) {
    case KP_PAIR_REQ: return len == sizeof(KpPairReq) ? KP_PAIR_REQ : 0;
    case KP_PAIR_RSP: return len == sizeof(KpPairRsp) ? KP_PAIR_RSP : 0;
    case KP_POLL:     return len == sizeof(KpPoll) || len == sizeof(KpPollClk) ? KP_POLL : 0;
    case KP_RSP:      return len == sizeof(KpRsp) ? KP_RSP : 0;
    case KP_OTA_REQ:  return len == sizeof(KpOtaReq) ? KP_OTA_REQ : 0;
    case KP_OTA_DATA: return len == sizeof(KpOtaData) && ((const KpOtaData *)d)->len <= KP_OTA_CHUNK ? KP_OTA_DATA : 0;
    default:          return 0;
  }
}

void kp_id_scan(KpIdScan &s, const char *id, const uint8_t *d, size_t n) {
  size_t len = strlen(id) + 1;            // Nullbyte gehoert dazu: "kcan" passt nicht auf "kcan2"
  for (size_t i = 0; i < n && !s.found; i++) {
    if (d[i] == (uint8_t)id[s.pos]) {
      if (++s.pos == len) s.found = true;
    } else {
      s.pos = d[i] == (uint8_t)id[0] ? 1 : 0;
    }
  }
}

void kp_sign(const uint8_t key[KP_KEY_LEN], void *pkt, size_t len) {
  uint8_t t[32];
  hmac(key, KP_KEY_LEN, (const uint8_t *)pkt, len - KP_TAG_LEN, t);
  memcpy((uint8_t *)pkt + len - KP_TAG_LEN, t, KP_TAG_LEN);
}

bool kp_verify(const uint8_t key[KP_KEY_LEN], const void *pkt, size_t len) {
  if (len <= KP_TAG_LEN) return false;
  uint8_t t[32];
  hmac(key, KP_KEY_LEN, (const uint8_t *)pkt, len - KP_TAG_LEN, t);
  const uint8_t *p = (const uint8_t *)pkt + len - KP_TAG_LEN;
  uint8_t diff = 0;                       // immer gleich lange vergleichen
  for (int i = 0; i < KP_TAG_LEN; i++) diff |= t[i] ^ p[i];
  return diff == 0;
}

bool kp_order_ok(KpOrder &o, uint32_t boot, uint32_t seq) {
  if (o.any && (boot < o.boot || (boot == o.boot && seq <= o.seq))) return false;
  o.any = true;
  o.boot = boot;
  o.seq = seq;
  return true;
}

// ---------------------------------------------------------------------
// Curve25519 ueber mbedtls (im ESP32-Boardpaket enthalten)
// ---------------------------------------------------------------------
bool kp_keypair(uint8_t priv[32], uint8_t pub[32], kp_rng_t rng) {
  mbedtls_ecp_group g;
  mbedtls_mpi d;
  mbedtls_ecp_point Q;
  mbedtls_ecp_group_init(&g);
  mbedtls_mpi_init(&d);
  mbedtls_ecp_point_init(&Q);
  size_t n = 0;
  bool ok = mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_CURVE25519) == 0 &&
            mbedtls_ecdh_gen_public(&g, &d, &Q, rng, nullptr) == 0 &&
            mbedtls_mpi_write_binary(&d, priv, 32) == 0 &&
            mbedtls_ecp_point_write_binary(&g, &Q, MBEDTLS_ECP_PF_UNCOMPRESSED, &n, pub, 32) == 0 && n == 32;
  mbedtls_ecp_point_free(&Q);
  mbedtls_mpi_free(&d);
  mbedtls_ecp_group_free(&g);
  return ok;
}

bool kp_shared(const uint8_t priv[32], const uint8_t peer_pub[32], const uint8_t sat_pub[32], const uint8_t main_pub[32],
               uint8_t key[KP_KEY_LEN], kp_rng_t rng) {
  mbedtls_ecp_group g;
  mbedtls_mpi d, z;
  mbedtls_ecp_point P;
  mbedtls_ecp_group_init(&g);
  mbedtls_mpi_init(&d);
  mbedtls_mpi_init(&z);
  mbedtls_ecp_point_init(&P);
  uint8_t zb[32];
  bool ok = mbedtls_ecp_group_load(&g, MBEDTLS_ECP_DP_CURVE25519) == 0 &&
            mbedtls_mpi_read_binary(&d, priv, 32) == 0 &&
            mbedtls_ecp_point_read_binary(&g, &P, peer_pub, 32) == 0 &&
            mbedtls_ecp_check_pubkey(&g, &P) == 0 &&
            mbedtls_ecdh_compute_shared(&g, &z, &P, &d, rng, nullptr) == 0 &&
            mbedtls_mpi_cmp_int(&z, 0) != 0 &&
            mbedtls_mpi_write_binary(&z, zb, 32) == 0;
  mbedtls_ecp_point_free(&P);
  mbedtls_mpi_free(&z);
  mbedtls_mpi_free(&d);
  mbedtls_ecp_group_free(&g);
  if (!ok) return false;
  uint8_t info[8 + 64];
  memcpy(info, "i3kcan-1", 8);
  memcpy(info + 8, sat_pub, 32);
  memcpy(info + 40, main_pub, 32);
  hmac(zb, sizeof(zb), info, sizeof(info), key);
  memset(zb, 0, sizeof(zb));
  return true;
}

uint8_t kp_react_flags(uint8_t s) {
  uint8_t c = s == 10 ? 2 : s == 5 ? 1 : 0;
  return (uint8_t)(c << 1);
}

uint8_t kp_react_s(uint8_t flags) {
  uint8_t c = (flags & KM_REACT) >> 1;
  return c == 2 ? 10 : c == 1 ? 5 : 2;
}

void kp_maint_password(const uint8_t key[KP_KEY_LEN], char out[11]) {
  static const char AB[] = "abcdefghjkmnpqrstuvwxyz23456789";   // ohne i, l, o, 0, 1
  uint8_t t[32];
  hmac(key, KP_KEY_LEN, (const uint8_t *)"wartung", 7, t);
  for (int i = 0; i < 10; i++) out[i] = AB[t[i] % (sizeof(AB) - 1)];
  out[10] = 0;
}

bool kp_clock_decode(const uint8_t *raw, uint8_t dlc, KpTime &t) {
  if (dlc < 7) return false;
  t.hour = raw[0];
  t.min = raw[1];
  t.sec = raw[2];
  t.day = raw[3];
  t.mon = raw[4] >> 4;
  t.year = (uint16_t)(raw[5] | (raw[6] << 8));
  return t.hour < 24 && t.min < 60 && t.sec < 60 && t.day >= 1 && t.day <= 31 && t.mon >= 1 && t.mon <= 12 &&
         t.year >= 2000 && t.year <= 2099;
}
