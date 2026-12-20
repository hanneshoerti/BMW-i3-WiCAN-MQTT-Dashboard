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
    case KP_CAP_DATA: return len == sizeof(KpCapData) && ((const KpCapData *)d)->len <= KP_CAP_CHUNK ? KP_CAP_DATA : 0;
    case KP_CAP_ACK:  return len == sizeof(KpCapAck) ? KP_CAP_ACK : 0;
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

// ---------------------------------------------------------------------
// Mitschnitt als Text
// ---------------------------------------------------------------------
#include <stdio.h>

uint32_t kcap_size(const KcapHead &h) {
  if (memcmp(h.magic, "I3CAP", 6) != 0 || h.ver != KCAP_VER) return 0;
  return sizeof(KcapHead) + (uint32_t)(h.n_ev + h.n_win) * sizeof(KcapFrame) + (uint32_t)h.n_ids * sizeof(KcapId);
}

static void ts(char *b, size_t n, uint32_t ms) { snprintf(b, n, "%4lu.%03lu", (unsigned long)(ms / 1000), (unsigned long)(ms % 1000)); }

static void frame_line(const KcapFrame &f, char *b, size_t n, bool de) {
  char t[16];
  ts(t, sizeof(t), f.t_ms);
  int k = snprintf(b, n, "%s  %03X  [%u] ", t, f.id & 0x7FF, f.dlc);
  for (int i = 0; i < 8 && k < (int)n - 4; i++) k += snprintf(b + k, n - k, i < f.dlc ? " %02X" : "   ", f.d[i]);
  if (f.kind == KK_NEW && k < (int)n) snprintf(b + k, n - k, "  %s", de ? "neu" : "new");
}

bool kcap_text(kcap_read_t read, kcap_line_t line, void *ctx, bool de) {
  KcapHead h;
  if (!read(0, &h, sizeof(h), ctx) || !kcap_size(h)) return false;
  char b[160], t1[16], t2[16];
  char fw[KP_FW_LEN + 1] = {};
  memcpy(fw, h.fw, KP_FW_LEN);
  snprintf(b, sizeof(b), de ? "BMW i3 K-CAN-Mitschnitt (K-CAN-Modul %s)" : "BMW i3 K-CAN capture (K-CAN module %s)", fw);
  line(b, ctx);
  static const char *const TK_DE[] = { "keiner", "Aussenlicht ging an (0x21A)", "0x5E1 60 F1 gesehen", "von Hand beendet", "Zeit abgelaufen" };
  static const char *const TK_EN[] = { "none", "exterior lights went on (0x21A)", "0x5E1 60 F1 seen", "stopped by hand", "time ran out" };
  uint8_t tk = h.trig_kind <= KT_TIME ? h.trig_kind : KT_NONE;
  ts(t1, sizeof(t1), h.dur_ms);
  snprintf(b, sizeof(b), de ? "Dauer %s s, %lu Frames, Ende: %s" : "Duration %s s, %lu frames, end: %s", t1,
           (unsigned long)h.frames, de ? TK_DE[tk] : TK_EN[tk]);
  line(b, ctx);
  if (h.trig_ms != 0xFFFFFFFF) {
    ts(t1, sizeof(t1), h.trig_ms);
    snprintf(b, sizeof(b), de ? "Ausloeser bei %s s" : "Trigger at %s s", t1);
    line(b, ctx);
  }
  line(de ? "Zeiten in Sekunden seit Start des Mitschnitts." : "Times in seconds since the capture started.", ctx);
  line("", ctx);
  uint32_t off = sizeof(KcapHead);
  KcapFrame f;
  snprintf(b, sizeof(b), de ? "== Ereignisse (%u): erste Nachricht je ID und Aenderungen%s ==" : "== Events (%u): first message per ID and changes%s ==",
           h.n_ev, h.ev_full ? (de ? ", Speicher war voll" : ", memory was full") : "");
  line(b, ctx);
  for (uint16_t i = 0; i < h.n_ev; i++, off += sizeof(f)) {
    if (!read(off, &f, sizeof(f), ctx)) return false;
    frame_line(f, b, sizeof(b), de);
    line(b, ctx);
  }
  line("", ctx);
  if (h.n_win) {
    KcapFrame a, z;
    if (!read(off, &a, sizeof(a), ctx) || !read(off + (h.n_win - 1) * sizeof(z), &z, sizeof(z), ctx)) return false;
    ts(t1, sizeof(t1), a.t_ms);
    ts(t2, sizeof(t2), z.t_ms);
    snprintf(b, sizeof(b), de ? "== Alle Frames von %s s bis %s s (%u) ==" : "== All frames from %s s to %s s (%u) ==", t1, t2, h.n_win);
  } else {
    snprintf(b, sizeof(b), de ? "== Alle Frames: keine ==" : "== All frames: none ==");
  }
  line(b, ctx);
  for (uint16_t i = 0; i < h.n_win; i++, off += sizeof(f)) {
    if (!read(off, &f, sizeof(f), ctx)) return false;
    frame_line(f, b, sizeof(b), de);
    line(b, ctx);
  }
  line("", ctx);
  snprintf(b, sizeof(b), de ? "== IDs (%u): Anzahl, erste und letzte Nachricht ==" : "== IDs (%u): count, first and last message ==", h.n_ids);
  line(b, ctx);
  KcapId d;
  for (uint16_t i = 0; i < h.n_ids; i++, off += sizeof(d)) {
    if (!read(off, &d, sizeof(d), ctx)) return false;
    ts(t1, sizeof(t1), d.first_ms);
    ts(t2, sizeof(t2), d.last_ms);
    snprintf(b, sizeof(b), "%03X  [%u]  %7lux  %s - %s", d.id & 0x7FF, d.dlc, (unsigned long)d.count, t1, t2);
    line(b, ctx);
  }
  return true;
}
