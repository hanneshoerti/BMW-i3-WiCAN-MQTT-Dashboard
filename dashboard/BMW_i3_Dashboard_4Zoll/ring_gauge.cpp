/*
 * ring_gauge.cpp - siehe ring_gauge.h
 */
#include "ring_gauge.h"
#include "ui4.h"
#include "src/draw/sw/lv_draw_sw.h"   // aus LVGL: Farbe mit eigener Kantenglaettung
#include <math.h>
#include <string.h>

// Laengen vom Aussenradius nach innen, Breiten in Pixeln
#define LEN_MINOR   17.0f
#define LEN_LIT     25.0f
#define W_MINOR     2.7f
#define W_MAJOR     3.2f
#define W_LIT       3.8f
// Boegen fuer die Hoechstwerte: vom Nullpunkt nach aussen heller, am Ende ein feiner Querstrich
#define ARC_DIST    11.0f         // Mitte der Linie ausserhalb der Striche
#define ARC_W       4.0f
#define ARC_END     6.0f          // Querstrich: so weit nach innen und aussen
#define W_ARC_END   3.2f
#define ARC_SHADES  20
// Nullpunkt: gerader Strich durch Skala und Boegen
#define ZERO_IN     28.0f
#define ZERO_OUT    (ARC_DIST + 5.0f)
#define W_ZERO      4.0f
// Schwebende Nadel: innen durchsichtig, zur Spitze hin leuchtend
#define NEEDLE_IN   69.0f         // beginnt so weit innerhalb des Aussenradius
#define NEEDLE_OUT  6.0f
#define NEEDLE_R    13.5f         // halbe Breite des Scheins
#define LABEL_DIST  47
#define SHADES      24            // Stufen im Farbverlauf: kleine Bewegungen faerben nur wenige Striche um
#define MARGIN      20
#define MASK_MAX    48            // groesste Flaeche eines Strichs (Kantenlaenge)
#define NEEDLE_MAX  112           // breiteste Zeile der Nadel
#define NEEDLE_ROWS 16            // so viele Zeilen auf einmal

static lv_obj_t *s_obj;
static lv_obj_t *s_lbl[RING_LABELS];
static float s_r, s_c;                                  // Aussenradius, Mitte im Objekt
static float s_sin[RING_TICKS], s_cos[RING_TICKS];
static lv_color_t s_col[RING_TICKS];                    // gerade gezeigte Farbe
static bool s_long[RING_TICKS];
static int s_zero = RING_POWER_ZERO;
static float s_pos = RING_POWER_ZERO, s_target = RING_POWER_ZERO, s_drawn = RING_POWER_ZERO;
static float s_peak[2] = { -1, -1 };                    // [0] Verbrauch, [1] Rekuperation
static int8_t s_arc[2][RING_TICKS];                     // gerade gezeigte Helligkeitsstufe je Bogenstueck, -1 = keins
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

// Bogenstueck zwischen zwei Strichen (i und i + 1). Radial geglaettet, seitlich hart geschnitten: so gibt es keine Naht.
static void arc_area(int i, lv_area_t *a) {
  float x0 = s_c + (s_r + ARC_DIST) * s_sin[i], x1 = s_c + (s_r + ARC_DIST) * s_sin[i + 1];
  float y0 = s_c - (s_r + ARC_DIST) * s_cos[i], y1 = s_c - (s_r + ARC_DIST) * s_cos[i + 1];
  const float m = ARC_W / 2 + 2;
  a->x1 = (lv_coord_t)floorf(LV_MIN(x0, x1) - m);
  a->x2 = (lv_coord_t)ceilf(LV_MAX(x0, x1) + m);
  a->y1 = (lv_coord_t)floorf(LV_MIN(y0, y1) - m);
  a->y2 = (lv_coord_t)ceilf(LV_MAX(y0, y1) + m);
}

// from..to: Stueck in Strichen, das wirklich gezeichnet wird (das letzte endet am Hoechstwert)
static void draw_arc(lv_draw_ctx_t *ctx, int i, float from, float to, lv_color_t color) {
  lv_area_t a, hit, o;
  arc_area(i, &a);
  to_screen(&a);
  if (!_lv_area_intersect(&hit, &a, ctx->clip_area)) return;
  lv_obj_get_coords(s_obj, &o);
  const float w0 = tick_angle(from), w1 = tick_angle(to), rm = s_r + ARC_DIST;
  const float s0 = sinf(w0), c0 = cosf(w0), s1 = sinf(w1), c1 = cosf(w1);
  lv_opa_t *m = s_mask;
  for (int y = hit.y1; y <= hit.y2; y++) {
    float dy = y + 0.5f - o.y1 - s_c;
    for (int x = hit.x1; x <= hit.x2; x++) {
      float dx = x + 0.5f - o.x1 - s_c;
      bool in = dx * c0 + dy * s0 >= 0 && dx * c1 + dy * s1 < 0;
      *m++ = in ? cover(ARC_W / 2 + 0.5f - fabsf(sqrtf(dx * dx + dy * dy) - rm)) : 0;
    }
  }
  blend(ctx, &hit, s_mask, color);
}

static Bar arc_end_bar(float tick) {
  float w = tick_angle(tick), r = s_r + ARC_DIST;
  return { sinf(w), cosf(w), r - ARC_END, r + ARC_END, W_ARC_END };
}

static uint32_t arc_color(int k) { return k ? C4_NEEDLE_CHG : C4_NEEDLE_USE; }

// Helligkeitsstufe des Bogenstuecks i (Striche i..i+1) bei Hoechstwert p, -1 = dort ist kein Bogen
static int arc_shade(int k, int i, float p) {
  if (p < 0 || s_zero <= 0) return -1;
  float mid = i + 0.5f, span = fabsf(p - s_zero);
  if (k ? (i >= s_zero || i + 1 <= p) : (i < s_zero || i >= p)) return -1;
  float q = span > 0.5f ? fabsf(mid - s_zero) / span : 1;
  return (int)lroundf((0.3f + 0.7f * powf(LV_MIN(q, 1.0f), 1.3f)) * ARC_SHADES);
}

// ---------------------------------------------------------------------
// Nadel
// ---------------------------------------------------------------------
static void needle_area(float pos, lv_area_t *a) {
  float w = tick_angle(pos);
  Bar b = { sinf(w), cosf(w), s_r - NEEDLE_IN, s_r + NEEDLE_OUT, 2 * NEEDLE_R };
  bar_area(b, a);
}

static float smooth(float t, float a, float b, float va, float vb) {   // gerade zwischen zwei Stuetzstellen
  return t <= a ? va : t >= b ? vb : va + (vb - va) * (t - a) / (b - a);
}

// Drei Lagen in einem Durchgang: Schatten (hebt die Nadel von den Strichen ab), Farbe mit Schein, heller Kern
static void draw_needle(lv_draw_ctx_t *ctx, float pos, uint32_t col) {
  static lv_opa_t shadow[NEEDLE_MAX * NEEDLE_ROWS], body[NEEDLE_MAX * NEEDLE_ROWS], core[NEEDLE_MAX * NEEDLE_ROWS];
  lv_area_t a, hit, o;
  needle_area(pos, &a);
  to_screen(&a);
  if (!_lv_area_intersect(&hit, &a, ctx->clip_area)) return;
  if (lv_area_get_width(&hit) > NEEDLE_MAX) return;
  lv_obj_get_coords(s_obj, &o);
  const float w = tick_angle(pos), sn = sinf(w), cs = cosf(w);
  const float r0 = s_r - NEEDLE_IN, r1 = s_r + NEEDLE_OUT, inv = 1.0f / (r1 - r0);
  const lv_color_t c = lv_color_hex(col), hot = lv_color_mix(lv_color_white(), c, 191);
  for (int y0 = hit.y1; y0 <= hit.y2; y0 += NEEDLE_ROWS) {
    lv_area_t part = hit;
    part.y1 = y0;
    part.y2 = LV_MIN(y0 + NEEDLE_ROWS - 1, hit.y2);
    int n = 0;
    bool any = false;
    for (int y = part.y1; y <= part.y2; y++) {
      float dy = y + 0.5f - o.y1 - s_c, dx = part.x1 + 0.5f - o.x1 - s_c;
      float along = dx * sn - dy * cs, side = dx * cs + dy * sn;
      for (int x = part.x1; x <= part.x2; x++, n++, along += sn, side += cs) {
        shadow[n] = body[n] = core[n] = 0;
        float q = fabsf(side), t = (along - r0) * inv;
        if (q > NEEDLE_R || t <= 0 || t > 1.02f) continue;
        any = true;
        // halbe Breite hw, zur Spitze hin mit Rundung geschlossen
        auto cov = [&](float hw) {
          float e = along - (r1 - hw), d = e > 0 ? sqrtf(e * e + side * side) : q;
          return LV_CLAMP(0.0f, hw + 0.5f - d, 1.0f);
        };
        float glow = (1 - smooth(q, 0, NEEDLE_R, 0, 1)), f = smooth(t, 0, 1, 0, 1);
        float tip = cov(NEEDLE_R);                                       // Schein endet rund
        float g = 0.36f * f * glow * glow * tip;
        float al = t < 0.25f ? smooth(t, 0, 0.25f, 0, 0.3f) : t < 0.6f ? smooth(t, 0.25f, 0.6f, 0.3f, 0.85f) : smooth(t, 0.6f, 1, 0.85f, 1);
        float b = al * cov(4.5f - 0.5f * t);
        shadow[n] = cover((t < 0.45f ? smooth(t, 0, 0.45f, 0, 0.55f) : smooth(t, 0.45f, 1, 0.55f, 0.9f)) * cov(5 + 3.5f * t));
        body[n] = cover(1 - (1 - g) * (1 - b));
        core[n] = cover((t < 0.75f ? smooth(t, 0.4f, 0.75f, 0, 0.9f) : smooth(t, 0.75f, 1, 0.9f, 1)) * cov(1 + 0.5f * t));
      }
    }
    if (!any) continue;
    blend(ctx, &part, shadow, lv_color_black());
    blend(ctx, &part, body, c);
    blend(ctx, &part, core, hot);
  }
}

static bool is_zero(int i) { return s_zero > 0 && i == s_zero; }

static Bar tick_bar(int i, bool full) {                 // full: groesste moegliche Flaeche (Neuzeichnen)
  bool major = i % RING_SECTION == 0;
  float len = full || s_long[i] || major ? LEN_LIT : LEN_MINOR;
  float w = full || s_long[i] ? W_LIT : major ? W_MAJOR : W_MINOR;
  return { s_sin[i], s_cos[i], s_r - len, s_r, w };
}

static void draw_cb(lv_event_t *e) {
  lv_draw_ctx_t *ctx = lv_event_get_draw_ctx(e);
  for (int i = 0; i < RING_TICKS; i++)
    if (!is_zero(i)) draw_bar(ctx, tick_bar(i, false), s_col[i]);
  for (int k = 0; k < 2; k++) {
    if (s_peak[k] < 0 || s_zero <= 0) continue;
    const lv_color_t c = lv_color_hex(arc_color(k));
    for (int i = 0; i < RING_TICKS - 1; i++)
      if (s_arc[k][i] >= 0)
        draw_arc(ctx, i, k ? LV_MAX((float)i, s_peak[k]) : i, k ? i + 1 : LV_MIN(i + 1.0f, s_peak[k]),
                 lv_color_mix(c, lv_color_black(), (uint8_t)(s_arc[k][i] * 255 / ARC_SHADES)));
    draw_bar(ctx, arc_end_bar(s_peak[k]), lv_color_mix(lv_color_white(), c, 115));
  }
  if (s_zero > 0) draw_bar(ctx, { s_sin[s_zero], s_cos[s_zero], s_r - ZERO_IN, s_r + ZERO_OUT, W_ZERO }, lv_color_hex(C4_VALUE));
  // Rot = Verbrauch und Stillstand, gruen = Rekuperation, weiss = Laden (Nullpunkt 0 = Ladeskala)
  draw_needle(ctx, s_drawn, s_zero == 0 ? C4_VALUE : s_drawn < s_zero ? C4_NEEDLE_CHG : C4_NEEDLE_USE);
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
    if (lit) c = lv_color_mix(ct, cf, (uint8_t)((int)(fabsf(i - (float)s_zero) / span * SHADES) * 255 / SHADES));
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
    needle_area(s_drawn, &a);
    invalidate(a);
    s_drawn = s_pos;
    needle_area(s_drawn, &a);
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
  memset(s_arc, -1, sizeof(s_arc));
  for (int k = 0; k < RING_LABELS; k++) {
    s_lbl[k] = ui4_label(s_obj, "", &f4_text_20, C4_MUTED);
    int i = k * RING_SECTION, rl = r - LABEL_DIST;
    int dy = lv_font_get_line_height(&f4_text_20) / 2 - ui4_cap_top(&f4_text_20) - 7;   // Mitte der Ziffern statt der Zeile
    lv_obj_align(s_lbl[k], LV_ALIGN_CENTER, (lv_coord_t)lroundf(rl * s_sin[i]), (lv_coord_t)lroundf(-rl * s_cos[i]) + dy);
  }
  lv_obj_add_event_cb(s_obj, draw_cb, LV_EVENT_DRAW_MAIN, NULL);
  lv_timer_create(timer_cb, 33, NULL);
}

void ring_set_scale(const char *const labels[RING_LABELS], int zero_tick, ring_color_cb_t color) {
  for (int k = 0; k < RING_LABELS; k++) ui4_set_text(s_lbl[k], labels[k]);
  s_zero = zero_tick;
  s_color = color;
  s_pos = s_target = zero_tick;
  s_peak[0] = s_peak[1] = -1;
  memset(s_arc, -1, sizeof(s_arc));
  update(true);
}

void ring_set_target(float p) { s_target = p < 0 ? 0 : p > RING_TICKS - 1 ? RING_TICKS - 1 : p; }

// Neu gezeichnet werden nur die Bogenstuecke, deren Helligkeit sich aendert, und das Ende
void ring_set_peak(bool recup, float p) {
  const int k = recup ? 1 : 0;
  float &cur = s_peak[k];
  if (p > RING_TICKS - 1) p = RING_TICKS - 1;
  if (s_zero <= 0) p = -1;
  if (p == cur || (p < 0 && cur < 0)) return;
  lv_area_t a, dirty;
  const float old = cur;
  cur = p;
  int n = 0;
  for (int i = 0; i < RING_TICKS - 1; i++) {
    int sh = arc_shade(k, i, p);
    bool end = (old >= 0 && fabsf(i + 0.5f - old) <= 1) || (p >= 0 && fabsf(i + 0.5f - p) <= 1);
    bool changed = sh != s_arc[k][i] || end;
    s_arc[k][i] = (int8_t)sh;
    if (changed) {
      arc_area(i, &a);
      if (n) _lv_area_join(&dirty, &dirty, &a);
      else dirty = a;
      n++;
    }
    if (n && (!changed || n == 6 || i == RING_TICKS - 2)) {
      invalidate(dirty);
      n = 0;
    }
  }
  if (old >= 0) {
    bar_area(arc_end_bar(old), &a);
    invalidate(a);
  }
  if (p >= 0) {
    bar_area(arc_end_bar(p), &a);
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
