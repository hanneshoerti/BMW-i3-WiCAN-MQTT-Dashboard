/*
 * ring_gauge.cpp - siehe ring_gauge.h
 */
#include "ring_gauge.h"
#include "ui4.h"
#include "src/draw/sw/lv_draw_sw.h"   // aus LVGL: Farbe mit eigener Kantenglaettung
#include <math.h>
#include <string.h>

// Laengen vom Aussenradius nach innen, Breiten in Pixeln
#define LEN_MINOR   14.0f
#define LEN_LIT     22.0f
#define LEN_ZERO    26.0f
#define NEEDLE_OUT  3.0f          // Zeiger ragt aussen und innen etwas heraus
#define NEEDLE_LEN  35.0f
#define W_MINOR     2.4f
#define W_MAJOR     3.0f
#define W_LIT       3.4f
#define W_NEEDLE    5.4f
#define PEAK_DIST   6.0f          // Punkte fuer die Hoechstwerte
#define PEAK_R      5.0f          // groesser stoesst an "Motor" und "Innen"
#define LABEL_DIST  46
#define SHADES      24            // Stufen im Farbverlauf: kleine Bewegungen faerben nur wenige Striche um
#define MARGIN      12
#define MASK_MAX    48            // groesste Flaeche eines Strichs (Kantenlaenge)

static lv_obj_t *s_obj;
static lv_obj_t *s_lbl[RING_LABELS];
static float s_r, s_c;                                  // Aussenradius, Mitte im Objekt
static float s_sin[RING_TICKS], s_cos[RING_TICKS];
static lv_color_t s_col[RING_TICKS];                    // gerade gezeigte Farbe
static bool s_long[RING_TICKS];
static int s_zero = RING_POWER_ZERO;
static float s_pos = RING_POWER_ZERO, s_target = RING_POWER_ZERO, s_drawn = RING_POWER_ZERO;
static float s_peak[2] = { -1, -1 };                    // [0] Verbrauch, [1] Rekuperation
static ring_color_cb_t s_color;
static bool s_pulse;

static float tick_angle(float i) { return (-135.0f + 270.0f * i / (RING_TICKS - 1)) * (float)M_PI / 180.0f; }

// ---------------------------------------------------------------------
// Zeichnen
// ---------------------------------------------------------------------
struct Bar {
  float s, c;                                           // Richtung (0 = oben, im Uhrzeigersinn)
  float r0, r1, w;
};

static void bar_area(const Bar &b, lv_area_t *a) {      // relativ zum Objekt
  float x0 = s_c + b.r0 * b.s, x1 = s_c + b.r1 * b.s, y0 = s_c - b.r0 * b.c, y1 = s_c - b.r1 * b.c;
  float m = b.w / 2 + 1;
  a->x1 = (lv_coord_t)floorf(LV_MIN(x0, x1) - m);
  a->x2 = (lv_coord_t)ceilf(LV_MAX(x0, x1) + m);
  a->y1 = (lv_coord_t)floorf(LV_MIN(y0, y1) - m);
  a->y2 = (lv_coord_t)ceilf(LV_MAX(y0, y1) + m);
}

static void to_screen(lv_area_t *a) {
  lv_area_t o;
  lv_obj_get_coords(s_obj, &o);
  lv_area_move(a, o.x1, o.y1);
}

static lv_opa_t cover(float v) { return v <= 0 ? 0 : v >= 1 ? 255 : (lv_opa_t)(v * 255.0f); }

static void blend(lv_draw_ctx_t *ctx, const lv_area_t *a, lv_opa_t *mask, lv_color_t color) {
  lv_draw_sw_blend_dsc_t d;
  memset(&d, 0, sizeof(d));
  d.blend_area = a;
  d.mask_area = a;
  d.mask_buf = mask;
  d.mask_res = LV_DRAW_MASK_RES_CHANGED;
  d.color = color;
  d.opa = LV_OPA_COVER;
  d.blend_mode = LV_BLEND_MODE_NORMAL;
  lv_draw_sw_blend(ctx, &d);
}

static lv_opa_t s_mask[MASK_MAX * MASK_MAX];

static void draw_bar(lv_draw_ctx_t *ctx, const Bar &b, lv_color_t color) {
  lv_area_t a, hit, o;
  bar_area(b, &a);
  to_screen(&a);
  if (!_lv_area_intersect(&hit, &a, ctx->clip_area)) return;
  if (lv_area_get_width(&hit) > MASK_MAX || lv_area_get_height(&hit) > MASK_MAX) return;
  lv_obj_get_coords(s_obj, &o);
  lv_opa_t *m = s_mask;
  const float hw = b.w / 2 + 0.5f;
  for (int y = hit.y1; y <= hit.y2; y++) {
    float dy = y + 0.5f - o.y1 - s_c, dx = hit.x1 + 0.5f - o.x1 - s_c;
    float along = dx * b.s - dy * b.c, side = dx * b.c + dy * b.s;   // laengs und quer zum Strich
    for (int x = hit.x1; x <= hit.x2; x++, along += b.s, side += b.c) {
      float q = LV_MIN(hw - fabsf(side), 1.0f), l = LV_MIN(LV_MIN(along - b.r0, b.r1 - along) + 0.5f, 1.0f);
      *m++ = q <= 0 || l <= 0 ? 0 : cover(q * l);
    }
  }
  blend(ctx, &hit, s_mask, color);
}

static void peak_area(float tick, lv_area_t *a) {
  float w = tick_angle(tick), r = s_r + PEAK_DIST;
  float x = s_c + r * sinf(w), y = s_c - r * cosf(w);
  a->x1 = (lv_coord_t)floorf(x - PEAK_R - 1);
  a->x2 = (lv_coord_t)ceilf(x + PEAK_R + 1);
  a->y1 = (lv_coord_t)floorf(y - PEAK_R - 1);
  a->y2 = (lv_coord_t)ceilf(y + PEAK_R + 1);
}

static void draw_peak(lv_draw_ctx_t *ctx, float tick, uint32_t color) {
  lv_area_t a, hit, o;
  peak_area(tick, &a);
  to_screen(&a);
  if (!_lv_area_intersect(&hit, &a, ctx->clip_area)) return;
  lv_obj_get_coords(s_obj, &o);
  float w = tick_angle(tick), r = s_r + PEAK_DIST;
  float cx = o.x1 + s_c + r * sinf(w), cy = o.y1 + s_c - r * cosf(w);
  lv_opa_t *m = s_mask;
  for (int y = hit.y1; y <= hit.y2; y++)
    for (int x = hit.x1; x <= hit.x2; x++)
      *m++ = cover(PEAK_R + 0.5f - hypotf(x + 0.5f - cx, y + 0.5f - cy));
  blend(ctx, &hit, s_mask, lv_color_hex(color));
}

static Bar tick_bar(int i, bool full) {                 // full: groesste moegliche Flaeche (Neuzeichnen)
  bool major = i % RING_SECTION == 0, zero = s_zero > 0 && i == s_zero;
  float len = full || zero ? LEN_ZERO : s_long[i] || major ? LEN_LIT : LEN_MINOR;
  float w = full || zero || s_long[i] ? W_LIT : major ? W_MAJOR : W_MINOR;
  return { s_sin[i], s_cos[i], s_r - len, s_r, w };
}

static Bar needle_bar(float pos) {
  float w = tick_angle(pos), r1 = s_r + NEEDLE_OUT;
  return { sinf(w), cosf(w), r1 - NEEDLE_LEN, r1, W_NEEDLE };
}

static void draw_cb(lv_event_t *e) {
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
  for (int i = 0; i < RING_TICKS; i++) draw_bar(ctx, tick_bar(i, false), s_col[i]);
  if (s_peak[0] >= 0) draw_peak(ctx, s_peak[0], C4_NEEDLE_USE);
  if (s_peak[1] >= 0) draw_peak(ctx, s_peak[1], C4_NEEDLE_CHG);
  // Rot = Verbrauch, gruen = Energie geht in den Akku (Rekuperation; Nullpunkt 0 = Ladeskala)
  draw_bar(ctx, needle_bar(s_drawn), lv_color_hex(s_zero == 0 || s_drawn < s_zero ? C4_NEEDLE_CHG : C4_NEEDLE_USE));
}

// ---------------------------------------------------------------------
// Zustand
// ---------------------------------------------------------------------
static void invalidate(lv_area_t a) {
  to_screen(&a);
  lv_obj_invalidate_area(s_obj, &a);
}

static void update(bool all) {
  uint32_t from = C4_VALUE, to = C4_VALUE;
  bool up = s_pos >= s_zero;
  if (s_color) s_color(up, &from, &to);
  const lv_color_t cf = lv_color_hex(from), ct = lv_color_hex(to);
  const float span = LV_MAX(fabsf(s_pos - s_zero), 1.0f);
  int pulse = -1;
  lv_opa_t pulse_mix = 0;
  if (s_pulse) {
    pulse = (int)floorf(s_pos) + 2;                     // der direkt naechste liegt halb unter dem Zeiger
    uint32_t t = lv_tick_get() % 1600;                  // ruhiges Auf und Ab
    pulse_mix = (lv_opa_t)((t < 800 ? t : 1600 - t) * 8 / 800 * 31);
  }
  // Geaenderte Nachbarn gemeinsam neu zeichnen: LVGL merkt sich nur 32 Bereiche, danach waere es das ganze Bild
  lv_area_t dirty;
  int n = 0;
  for (int i = 0; i < RING_TICKS; i++) {
    bool lit = up ? i >= s_zero && i <= s_pos : i <= s_zero && i >= s_pos;
    if (s_zero == 0 && s_pos < 0.05f) lit = false;
    lv_color_t c = lv_color_hex(i % RING_SECTION == 0 ? C4_MARK : C4_TRACK);
    if (s_zero > 0 && i == s_zero) c = lv_color_hex(C4_VALUE);
    else if (lit) c = lv_color_mix(ct, cf, (uint8_t)((int)(fabsf(i - (float)s_zero) / span * SHADES) * 255 / SHADES));
    else if (i == pulse) c = lv_color_mix(ct, c, pulse_mix);
    bool lng = lit || i == pulse;
    bool changed = c.full != s_col[i].full || lng != s_long[i];
    s_col[i] = c;
    s_long[i] = lng;
    if (changed && !all) {
      lv_area_t a;
      bar_area(tick_bar(i, true), &a);
      if (n) _lv_area_join(&dirty, &dirty, &a);
      else dirty = a;
      n++;
    }
    if (n && (!changed || n == 5 || i == RING_TICKS - 1)) {
      invalidate(dirty);
      n = 0;
    }
  }
  if (all) {
    s_drawn = s_pos;
    lv_obj_invalidate(s_obj);
  } else if (fabsf(s_pos - s_drawn) > 0.001f) {
    lv_area_t a;
    bar_area(needle_bar(s_drawn), &a);
    invalidate(a);
    s_drawn = s_pos;
    bar_area(needle_bar(s_drawn), &a);
    invalidate(a);
  }
}

static void timer_cb(lv_timer_t *t) {
  (void)t;
  float diff = s_target - s_pos;
  if (fabsf(diff) < 0.04f) {
    if (diff == 0 && !s_pulse) return;
    s_pos = s_target;
  } else {
    s_pos += diff * 0.28f;
  }
  update(false);
}

void ring_create(lv_obj_t *parent, int cx, int cy, int r) {
  s_obj = lv_obj_create(parent);
  lv_obj_remove_style_all(s_obj);
  lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_CLICKABLE);                       // Wischen soll durchgehen
  const int size = 2 * (r + MARGIN);
  lv_obj_set_size(s_obj, size, size);
  lv_obj_set_pos(s_obj, cx - size / 2, cy - size / 2);
  s_r = r;
  s_c = size / 2.0f;
  for (int i = 0; i < RING_TICKS; i++) {
    s_sin[i] = sinf(tick_angle(i));
    s_cos[i] = cosf(tick_angle(i));
  }
  for (int k = 0; k < RING_LABELS; k++) {
    s_lbl[k] = ui4_label(s_obj, "", &f4_text_18, C4_MUTED);
    int i = k * RING_SECTION, rl = r - LABEL_DIST;
    lv_obj_align(s_lbl[k], LV_ALIGN_CENTER, (lv_coord_t)lroundf(rl * s_sin[i]), (lv_coord_t)lroundf(-rl * s_cos[i]));
  }
  lv_obj_add_event_cb(s_obj, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
  lv_timer_create(timer_cb, 33, NULL);
}

void ring_set_scale(const char *const labels[RING_LABELS], int zero_tick, ring_color_cb_t color) {
  for (int k = 0; k < RING_LABELS; k++) ui4_set_text(s_lbl[k], labels[k]);
  s_zero = zero_tick;
  s_color = color;
  s_pos = s_target = zero_tick;
  update(true);
}

void ring_set_target(float p) { s_target = p < 0 ? 0 : p > RING_TICKS - 1 ? RING_TICKS - 1 : p; }

void ring_set_peak(bool recup, float p) {
  float &cur = s_peak[recup ? 1 : 0];
  if (p > RING_TICKS - 1) p = RING_TICKS - 1;
  if (p == cur || (p < 0 && cur < 0)) return;
  lv_area_t a;
  if (cur >= 0) {
    peak_area(cur, &a);
    invalidate(a);
  }
  cur = p;
  if (cur >= 0) {
    peak_area(cur, &a);
    invalidate(a);
  }
}

void ring_set_pulse(bool on) {
  if (s_pulse == on) return;
  s_pulse = on;
  update(false);
}

// Skala mit mehr Aufloesung im Alltagsbereich: 50 25 10 | 0 | 10 25 50 75 125 kW
float ring_power_to_tick(float kw) {
  static const float UP[] = { 0, 10, 25, 50, 75, 125 }, DOWN[] = { 0, 10, 25, 50 };
  const float *s = kw >= 0 ? UP : DOWN;
  int n = kw >= 0 ? 6 : 4;
  float m = fabsf(kw), t = (n - 1) * (float)RING_SECTION;
  for (int i = 1; i < n; i++)
    if (m <= s[i]) {
      t = RING_SECTION * (i - 1 + (m - s[i - 1]) / (s[i] - s[i - 1]));
      break;
    }
  return kw >= 0 ? RING_POWER_ZERO + t : RING_POWER_ZERO - t;
}
