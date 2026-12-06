#include "battery_widget.h"

#define BW_COL_GREEN  0x639922
#define BW_COL_AMBER  0xEF9F27
#define BW_COL_RED    0xE24B4A
#define BW_COL_FRAME  0x8a8a86
#define BW_COL_TRACK  0x2c2c28   // leerer Balken - sichtbar heller als der Kartenhintergrund

#define BW_NUB_W      6
#define BW_BORDER     2
#define BW_PAD        3
#define BW_GAP        2

uint32_t battery_widget_color_for_percent(float percent) {
  if (percent <= 15.0f) return BW_COL_RED;
  if (percent <= 30.0f) return BW_COL_AMBER;
  return BW_COL_GREEN;
}

void battery_widget_create(battery_widget_t *w, lv_obj_t *parent, int width, int height, int segments) {
  if (segments < 1) segments = 1;
  if (segments > BATTERY_WIDGET_MAX_SEGMENTS) segments = BATTERY_WIDGET_MAX_SEGMENTS;
  w->count = segments;
  w->level = 0;
  w->fill = BW_COL_GREEN;
  w->charging = false;
  w->pulse_idx = -1;

  w->root = lv_obj_create(parent);
  lv_obj_remove_style_all(w->root);
  lv_obj_set_size(w->root, width, height);
  lv_obj_clear_flag(w->root, LV_OBJ_FLAG_SCROLLABLE);

  // Rahmen (ohne Nase)
  int body_w = width - BW_NUB_W;
  w->body = lv_obj_create(w->root);
  lv_obj_remove_style_all(w->body);
  lv_obj_set_size(w->body, body_w, height);
  lv_obj_align(w->body, LV_ALIGN_LEFT_MID, 0, 0);
  lv_obj_set_style_radius(w->body, 7, 0);
  lv_obj_set_style_border_width(w->body, BW_BORDER, 0);
  lv_obj_set_style_border_color(w->body, lv_color_hex(BW_COL_FRAME), 0);
  lv_obj_set_style_border_opa(w->body, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_opa(w->body, LV_OPA_TRANSP, 0);
  lv_obj_clear_flag(w->body, LV_OBJ_FLAG_SCROLLABLE);

  // Pol-Nase rechts
  w->nub = lv_obj_create(w->root);
  lv_obj_remove_style_all(w->nub);
  lv_obj_set_size(w->nub, BW_NUB_W, height / 3);
  lv_obj_align(w->nub, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_set_style_radius(w->nub, 2, 0);
  lv_obj_set_style_bg_color(w->nub, lv_color_hex(BW_COL_FRAME), 0);
  lv_obj_set_style_bg_opa(w->nub, LV_OPA_COVER, 0);

  // Balken: Innenmass = Rahmen minus Rand minus Abstand, Restpixel mittig verteilt
  int inner_w = body_w - 2 * (BW_BORDER + BW_PAD);
  int inner_h = height - 2 * (BW_BORDER + BW_PAD);
  int seg_w = (inner_w - (segments - 1) * BW_GAP) / segments;
  if (seg_w < 1) seg_w = 1;
  int used_w = seg_w * segments + (segments - 1) * BW_GAP;
  int x0 = BW_BORDER + BW_PAD + (inner_w - used_w) / 2;
  int y0 = BW_BORDER + BW_PAD;

  for (int i = 0; i < segments; i++) {
    lv_obj_t *s = lv_obj_create(w->body);
    lv_obj_remove_style_all(s);
    lv_obj_set_size(s, seg_w, inner_h);
    lv_obj_set_pos(s, x0 - BW_BORDER + i * (seg_w + BW_GAP), y0 - BW_BORDER);
    lv_obj_set_style_radius(s, 2, 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(BW_COL_TRACK), 0);
    w->seg[i] = s;
  }
}

static uint32_t s_pulse_color = 0x9BDB4A;

static lv_color_t seg_color(battery_widget_t *w, int i) {
  float f = w->level - (float)i;
  if (f < 0) f = 0;
  if (f > 1) f = 1;
  return lv_color_mix(lv_color_hex(w->fill), lv_color_hex(BW_COL_TRACK), (uint8_t)(f * 255.0f + 0.5f));
}

static void pulse_cb(void *var, int32_t v) {
  battery_widget_t *w = (battery_widget_t *)var;
  if (w->pulse_idx < 0 || w->pulse_idx >= w->count) return;
  lv_obj_set_style_bg_color(w->seg[w->pulse_idx], lv_color_mix(lv_color_hex(s_pulse_color), seg_color(w, w->pulse_idx), (uint8_t)v), 0);
}

static void retarget_pulse(battery_widget_t *w) {
  int idx = (int)w->level;
  if (idx >= w->count) idx = w->count - 1;   // voll: letzter Balken pulsiert weiter
  if (idx != w->pulse_idx && w->pulse_idx >= 0 && w->pulse_idx < w->count)
    lv_obj_set_style_bg_color(w->seg[w->pulse_idx], seg_color(w, w->pulse_idx), 0);
  w->pulse_idx = idx;
}

void battery_widget_set_charging(battery_widget_t *w, bool charging, uint32_t pulse_color) {
  if (!w || !w->count) return;
  s_pulse_color = pulse_color;
  if (charging == w->charging) return;
  w->charging = charging;
  if (charging) {
    retarget_pulse(w);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, w);
    lv_anim_set_exec_cb(&a, pulse_cb);
    lv_anim_set_values(&a, 0, 255);
    lv_anim_set_time(&a, 800);
    lv_anim_set_playback_time(&a, 800);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);
  } else {
    lv_anim_del(w, pulse_cb);
    if (w->pulse_idx >= 0 && w->pulse_idx < w->count)
      lv_obj_set_style_bg_color(w->seg[w->pulse_idx], seg_color(w, w->pulse_idx), 0);
    w->pulse_idx = -1;
  }
}

void battery_widget_set(battery_widget_t *w, float percent, uint32_t fill_color) {
  if (!w || !w->count) return;
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;

  w->level = percent / 100.0f * (float)w->count;  // in "Balken"
  w->fill = fill_color;
  for (int i = 0; i < w->count; i++) lv_obj_set_style_bg_color(w->seg[i], seg_color(w, i), 0);
  if (w->charging) retarget_pulse(w);
}
