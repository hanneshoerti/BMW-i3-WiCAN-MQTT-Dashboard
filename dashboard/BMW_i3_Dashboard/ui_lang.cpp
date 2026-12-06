/*
 * ui_lang.cpp - siehe ui_lang.h
 */
#include "ui_lang.h"

#define MAX_TR 64

struct TrLabel {
  lv_obj_t *label;
  const char *de;
  const char *en;
};

static TrLabel s_tr[MAX_TR];
static int s_count = 0;
static int s_lang = 0;

int ui_lang() { return s_lang; }

const char *ui_t(const char *de, const char *en) { return s_lang == 1 ? en : de; }

void ui_tr_register(lv_obj_t *label, const char *de, const char *en) {
  if (!label || s_count >= MAX_TR) return;
  s_tr[s_count++] = { label, de, en };
  lv_label_set_text(label, ui_t(de, en));
}

lv_obj_t *ui_tr_label(lv_obj_t *parent, const char *de, const char *en, const lv_font_t *font, uint32_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  ui_tr_register(l, de, en);
  return l;
}

void ui_set_lang(int lang) {
  lang = lang == 1 ? 1 : 0;
  s_lang = lang;
  for (int i = 0; i < s_count; i++) lv_label_set_text(s_tr[i].label, ui_t(s_tr[i].de, s_tr[i].en));
}
