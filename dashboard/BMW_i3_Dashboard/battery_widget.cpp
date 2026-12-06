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

void battery_widget_set(battery_widget_t *w, float percent, uint32_t fill_color) {
  if (!w || !w->count) return;
  if (percent < 0) percent = 0;
  if (percent > 100) percent = 100;

  lv_color_t track = lv_color_hex(BW_COL_TRACK);
  lv_color_t fill = lv_color_hex(fill_color);
  float level = percent / 100.0f * (float)w->count;  // in "Balken"

  for (int i = 0; i < w->count; i++) {
    float f = level - (float)i;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    lv_color_t c = lv_color_mix(fill, track, (uint8_t)(f * 255.0f + 0.5f));
    lv_obj_set_style_bg_color(w->seg[i], c, 0);
  }
}
