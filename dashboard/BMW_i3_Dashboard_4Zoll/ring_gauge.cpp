/*
 * ring_gauge.cpp - siehe ring_gauge.h
 */
#include "ring_gauge.h"
#include "ui4.h"
#include <math.h>
#include <string.h>

#define TICK_W     7
#define LEN_MINOR  22
#define LEN_MAJOR  30
#define LEVELS     8           // Zwischenstufen beim Aufleuchten eines Strichs

static lv_obj_t *s_obj;
static lv_obj_t *s_lbl[RING_LABELS];
static lv_point_t s_p1[RING_TICKS], s_p2[RING_TICKS];   // relativ zum Objekt
static uint8_t s_level[RING_TICKS];                     // 0..LEVELS
static int s_zero = RING_POWER_ZERO;
static float s_pos = RING_POWER_ZERO, s_target = RING_POWER_ZERO;
static ring_color_cb_t s_color;
static bool s_pulse;
static int s_pulse_tick = -1;

static float tick_angle(float i) { return (135.0f + 270.0f * i / (RING_TICKS - 1)) * (float)M_PI / 180.0f; }

static void tick_area(int i, lv_area_t *a) {
  lv_area_t o;
  lv_obj_get_coords(s_obj, &o);
  const lv_coord_t m = TICK_W / 2 + 2;
  a->x1 = o.x1 + LV_MIN(s_p1[i].x, s_p2[i].x) - m;
  a->x2 = o.x1 + LV_MAX(s_p1[i].x, s_p2[i].x) + m;
  a->y1 = o.y1 + LV_MIN(s_p1[i].y, s_p2[i].y) - m;
  a->y2 = o.y1 + LV_MAX(s_p1[i].y, s_p2[i].y) + m;
}

static void invalidate_tick(int i) {
  lv_area_t a;
  tick_area(i, &a);
  lv_obj_invalidate_area(s_obj, &a);
}

static void draw_cb(lv_event_t *e) {
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
  lv_area_t o;
  lv_obj_get_coords(s_obj, &o);
  lv_draw_line_dsc_t d;
  lv_draw_line_dsc_init(&d);
  d.width = TICK_W;
  d.round_start = d.round_end = 1;
  for (int i = 0; i < RING_TICKS; i++) {
    lv_area_t a, hit;
    tick_area(i, &a);
    if (!_lv_area_intersect(&hit, &a, ctx->clip_area)) continue;
    uint32_t base = i == s_zero ? C4_MUTED : C4_TRACK;
    lv_color_t c = lv_color_hex(base);
    if (s_level[i] && s_color) c = lv_color_mix(lv_color_hex(s_color(i)), c, s_level[i] * 255 / LEVELS);
    d.color = c;
    lv_point_t p1 = { (lv_coord_t)(o.x1 + s_p1[i].x), (lv_coord_t)(o.y1 + s_p1[i].y) };
    lv_point_t p2 = { (lv_coord_t)(o.x1 + s_p2[i].x), (lv_coord_t)(o.y1 + s_p2[i].y) };
    lv_draw_line(ctx, &d, &p1, &p2);
  }
}

static float lit(int i) {
  float v = 0;
  if (s_zero == 0) v = s_pos <= 0.01f ? 0 : s_pos - (i - 1);            // Ladezustand: ab dem ersten Strich
  else if (s_pos > s_zero && i > s_zero) v = s_pos - (i - 1);
  else if (s_pos < s_zero && i < s_zero) v = (i + 1) - s_pos;
  return v < 0 ? 0 : v > 1 ? 1 : v;
}

static void update() {
  s_pulse_tick = -1;
  if (s_pulse) {
    int n = (int)floorf(s_pos) + 1;
    if (n >= 0 && n < RING_TICKS) s_pulse_tick = n;
  }
  for (int i = 0; i < RING_TICKS; i++) {
    uint8_t l = (uint8_t)lroundf(lit(i) * LEVELS);
    if (i == s_pulse_tick) {
      uint32_t t = lv_tick_get() % 1600;                                 // ruhiges Auf und Ab
      l = (uint8_t)((t < 800 ? t : 1600 - t) * LEVELS / 800);
    }
    if (l != s_level[i]) {
      s_level[i] = l;
      invalidate_tick(i);
    }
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
  update();
}

void ring_create(lv_obj_t *parent, int cx, int cy, int r) {
  s_obj = lv_obj_create(parent);
  lv_obj_remove_style_all(s_obj);
  lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_clear_flag(s_obj, LV_OBJ_FLAG_CLICKABLE);                       // Wischen soll durchgehen
  const int size = 2 * (r + 6);
  lv_obj_set_size(s_obj, size, size);
  lv_obj_set_pos(s_obj, cx - size / 2, cy - size / 2);
  const float c = size / 2.0f;
  for (int i = 0; i < RING_TICKS; i++) {
    float w = tick_angle(i), len = i % 7 == 0 ? LEN_MAJOR : LEN_MINOR;
    float r1 = r - TICK_W / 2.0f, r2 = r - len + TICK_W / 2.0f;          // aussen buendig
    s_p1[i] = { (lv_coord_t)lroundf(c + r1 * cosf(w)), (lv_coord_t)lroundf(c + r1 * sinf(w)) };
    s_p2[i] = { (lv_coord_t)lroundf(c + r2 * cosf(w)), (lv_coord_t)lroundf(c + r2 * sinf(w)) };
  }
  for (int k = 0; k < RING_LABELS; k++) {
    s_lbl[k] = ui4_label(s_obj, "", &f4_text_18, C4_MUTED);
    float w = tick_angle(k * 7), rl = r - LEN_MAJOR - 17;
    lv_obj_align(s_lbl[k], LV_ALIGN_CENTER, (lv_coord_t)lroundf(rl * cosf(w)), (lv_coord_t)lroundf(rl * sinf(w)));
  }
  lv_obj_add_event_cb(s_obj, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
  lv_timer_create(timer_cb, 33, NULL);
}

void ring_set_scale(const char *const labels[RING_LABELS], int zero_tick, ring_color_cb_t color) {
  for (int k = 0; k < RING_LABELS; k++) ui4_set_text(s_lbl[k], labels[k]);
  s_zero = zero_tick;
  s_color = color;
  s_pos = s_target = zero_tick;
  memset(s_level, 0, sizeof(s_level));
  lv_obj_invalidate(s_obj);
}

void ring_set_target(float p) { s_target = p < 0 ? 0 : p > RING_TICKS - 1 ? RING_TICKS - 1 : p; }

void ring_snap() {
  s_pos = s_target;
  update();
}

void ring_set_pulse(bool on) {
  if (s_pulse == on) return;
  s_pulse = on;
  update();
}

// Skala mit mehr Aufloesung im Alltagsbereich: 50 25 10 | 0 | 10 25 50 75 125 kW
float ring_power_to_tick(float kw) {
  static const float UP[] = { 0, 10, 25, 50, 75, 125 }, DOWN[] = { 0, 10, 25, 50 };
  const float *s = kw >= 0 ? UP : DOWN;
  int n = kw >= 0 ? 6 : 4;
  float m = fabsf(kw), t = (n - 1) * 7.0f;
  for (int i = 1; i < n; i++)
    if (m <= s[i]) {
      t = 7.0f * (i - 1 + (m - s[i - 1]) / (s[i] - s[i - 1]));
      break;
    }
  return kw >= 0 ? RING_POWER_ZERO + t : RING_POWER_ZERO - t;
}
