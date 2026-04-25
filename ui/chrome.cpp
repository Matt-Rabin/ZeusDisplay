#include "chrome.h"
#include "theme.h"

namespace zeus::ui::chrome {

using namespace zeus::ui::theme;

lv_obj_t* make_screen() {
  lv_obj_t* scr = lv_obj_create(nullptr);
  lv_obj_remove_style_all(scr);
  lv_obj_set_size(scr, 320, 240);
  lv_obj_set_style_bg_color(scr, C_BG, 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(scr, C_TEXT, 0);
  lv_obj_set_style_text_font(scr, &lv_font_montserrat_14, 0);
  lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  return scr;
}

// ──────────── Status bar ────────────
lv_obj_t* status_bar(lv_obj_t* parent, const char* title, const char* tone,
                     const char* time_str, bool show_back,
                     lv_event_cb_t back_cb, void* back_user_data,
                     lv_obj_t** out_time_label) {
  lv_obj_t* bar = lv_obj_create(parent);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 320, 28);
  lv_obj_set_pos(bar, 0, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_pad_left(bar, 12, 0);
  lv_obj_set_style_pad_right(bar, 12, 0);

  // Left cluster
  lv_obj_t* left = lv_obj_create(bar);
  lv_obj_remove_style_all(left);
  lv_obj_set_size(left, LV_SIZE_CONTENT, 28);
  lv_obj_set_pos(left, 0, 0);
  lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(left, 6, 0);
  lv_obj_clear_flag(left, LV_OBJ_FLAG_SCROLLABLE);

  if (show_back) {
    lv_obj_t* back = lv_obj_create(left);
    lv_obj_remove_style_all(back);
    lv_obj_set_size(back, 36, 28);
    lv_obj_set_style_bg_opa(back, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(back, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t* chev = lv_label_create(back);
    lv_label_set_text(chev, LV_SYMBOL_LEFT);
    lv_obj_center(chev);
    lv_obj_set_style_text_color(chev, C_TEXT, 0);
    lv_obj_set_style_text_font(chev, &lv_font_montserrat_18, 0);
    if (back_cb) {
      lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_ext_click_area(back, 12);
      lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, back_user_data);
    }
  } else {
    // Status dot
    lv_obj_t* dot = lv_obj_create(left);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 6, 6);
    lv_obj_set_style_bg_color(dot, dot_for_status(tone), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  }

  lv_obj_t* title_lbl = lv_label_create(left);
  lv_label_set_text(title_lbl, title);
  lv_obj_set_style_text_color(title_lbl, C_TEXT, 0);
  lv_obj_set_style_text_font(title_lbl, &lv_font_montserrat_16, 0);

  // Right cluster: wifi + time
  lv_obj_t* right = lv_obj_create(bar);
  lv_obj_remove_style_all(right);
  lv_obj_set_size(right, LV_SIZE_CONTENT, 28);
  lv_obj_align(right, LV_ALIGN_RIGHT_MID, 0, 0);
  lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(right, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(right, 6, 0);
  lv_obj_clear_flag(right, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* wifi = lv_label_create(right);
  lv_label_set_text(wifi, LV_SYMBOL_WIFI);
  lv_obj_set_style_text_color(wifi, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(wifi, &lv_font_montserrat_12, 0);

  lv_obj_t* time_lbl = lv_label_create(right);
  lv_label_set_text(time_lbl, time_str);
  lv_obj_set_style_text_color(time_lbl, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(time_lbl, &lv_font_montserrat_12, 0);
  if (out_time_label) *out_time_label = time_lbl;

  return bar;
}

// ──────────── Hint bar ────────────
lv_obj_t* hint_bar(lv_obj_t* parent, const char* text, const char* tone) {
  lv_obj_t* bar = lv_obj_create(parent);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 320, 26);
  lv_obj_set_pos(bar, 0, 240 - 26);
  lv_obj_set_style_bg_color(bar, C_BAR, 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* lbl = lv_label_create(bar);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
  lv_color_t c = C_TEXT;
  if (tone) {
    if (tone[0] == 'a') c = C_ACCENT;
    else if (tone[0] == 'd') c = C_DANGER;
  }
  lv_obj_set_style_text_color(lbl, c, 0);
  lv_obj_center(lbl);
  return bar;
}

// ──────────── Hold bar ────────────
struct HoldBarData {
  lv_obj_t* fill;
  lv_obj_t* label;
};
lv_obj_t* hold_bar(lv_obj_t* parent, const char* label) {
  lv_obj_t* bar = lv_obj_create(parent);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 320, 26);
  lv_obj_set_pos(bar, 0, 240 - 26);
  lv_obj_set_style_bg_color(bar, C_BAR, 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
  lv_obj_set_style_clip_corner(bar, true, 0);
  lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* fill = lv_obj_create(bar);
  lv_obj_remove_style_all(fill);
  lv_obj_set_size(fill, 0, 26);
  lv_obj_set_pos(fill, 0, 0);
  lv_obj_set_style_bg_color(fill, C_ACCENT, 0);
  lv_obj_set_style_bg_opa(fill, LV_OPA_COVER, 0);

  lv_obj_t* lbl = lv_label_create(bar);
  lv_label_set_text(lbl, label);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl, C_TEXT, 0);
  lv_obj_center(lbl);
  lv_obj_move_foreground(lbl);

  auto* data = (HoldBarData*)lv_mem_alloc(sizeof(HoldBarData));
  data->fill = fill; data->label = lbl;
  lv_obj_set_user_data(bar, data);
  lv_obj_add_event_cb(bar, [](lv_event_t* e){
    auto* d = (HoldBarData*)lv_obj_get_user_data(lv_event_get_target(e));
    if (d) lv_mem_free(d);
  }, LV_EVENT_DELETE, nullptr);
  return bar;
}
void set_hold_progress(lv_obj_t* bar, float progress) {
  if (!bar) return;
  auto* d = (HoldBarData*)lv_obj_get_user_data(bar);
  if (!d) return;
  if (progress < 0) progress = 0; if (progress > 1) progress = 1;
  lv_obj_set_width(d->fill, (lv_coord_t)(320 * progress));
}

// ──────────── Ring progress ────────────
lv_obj_t* ring_progress(lv_obj_t* parent, int16_t cx, int16_t cy,
                        int16_t size, int16_t stroke, float progress,
                        lv_color_t track, lv_color_t fill, lv_obj_t** out_center) {
  lv_obj_t* arc = lv_arc_create(parent);
  lv_obj_set_size(arc, size, size);
  lv_obj_set_pos(arc, cx - size / 2, cy - size / 2);
  lv_arc_set_rotation(arc, 270);
  lv_arc_set_bg_angles(arc, 0, 360);
  lv_arc_set_range(arc, 0, 1000);
  lv_arc_set_value(arc, (int)(progress * 1000));
  lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
  lv_obj_clear_flag(arc, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_width(arc, stroke, LV_PART_MAIN);
  lv_obj_set_style_arc_color(arc, track, LV_PART_MAIN);
  lv_obj_set_style_arc_width(arc, stroke, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arc, fill, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arc, true, LV_PART_INDICATOR);

  if (out_center) {
    lv_obj_t* c = lv_obj_create(arc);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, size - stroke * 2, size - stroke * 2);
    lv_obj_center(c);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(c, 2, 0);
    lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    *out_center = c;
  }
  return arc;
}
void set_ring_progress(lv_obj_t* arc, float progress) {
  if (progress < 0) progress = 0; if (progress > 1) progress = 1;
  lv_arc_set_value(arc, (int)(progress * 1000));
}
void set_ring_color(lv_obj_t* arc, lv_color_t c) {
  lv_obj_set_style_arc_color(arc, c, LV_PART_INDICATOR);
}

// ──────────── Card ────────────
lv_obj_t* card(lv_obj_t* parent, lv_coord_t w, lv_coord_t h,
               lv_color_t bg, bool bordered, lv_color_t border_color) {
  lv_obj_t* c = lv_obj_create(parent);
  lv_obj_remove_style_all(c);
  lv_obj_set_size(c, w, h);
  lv_obj_set_style_bg_color(c, bg, 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(c, 10, 0);
  if (bordered) {
    lv_obj_set_style_border_color(c, border_color, 0);
    lv_obj_set_style_border_width(c, 1, 0);
    lv_obj_set_style_border_opa(c, LV_OPA_COVER, 0);
  }
  lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

// ──────────── Pill ────────────
lv_obj_t* pill(lv_obj_t* parent, const char* text, lv_color_t fg, lv_color_t bg) {
  lv_obj_t* p = lv_obj_create(parent);
  lv_obj_remove_style_all(p);
  lv_obj_set_size(p, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_bg_color(p, bg, 0);
  lv_obj_set_style_bg_opa(p, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(p, 12, 0);
  lv_obj_set_style_pad_hor(p, 10, 0);
  lv_obj_set_style_pad_ver(p, 3, 0);
  lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* lbl = lv_label_create(p);
  lv_label_set_text(lbl, text);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(lbl, fg, 0);
  return p;
}

// ──────────── Tutorial image placeholder ────────────
lv_obj_t* tutorial_img(lv_obj_t* parent, lv_coord_t w, lv_coord_t h, const char* label) {
  lv_obj_t* box = lv_obj_create(parent);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, w, h);
  lv_obj_set_style_bg_color(box, C_CARD, 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(box, 6, 0);
  lv_obj_set_style_border_color(box, lv_color_mix(C_ACCENT, C_BG, 128), 0);
  lv_obj_set_style_border_width(box, 1, 0);
  lv_obj_set_style_border_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(box, 3, 0);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* icon = lv_label_create(box);
  lv_label_set_text(icon, LV_SYMBOL_IMAGE);
  lv_obj_set_style_text_color(icon, lv_color_mix(C_ACCENT, C_BG, 128), 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_18, 0);

  lv_obj_t* lbl = lv_label_create(box);
  lv_label_set_text(lbl, label);
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_color(lbl, lv_color_mix(C_ACCENT, C_BG, 96), 0);
  lv_obj_set_style_text_font(lbl, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_letter_space(lbl, 1, 0);
  return box;
}

// ──────────── Phase dots ────────────
lv_obj_t* phase_dots(lv_obj_t* parent, uint8_t total, uint8_t active) {
  lv_obj_t* row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_gap(row, 3, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  for (uint8_t i = 0; i < total; ++i) {
    lv_obj_t* d = lv_obj_create(row);
    lv_obj_remove_style_all(d);
    lv_obj_set_size(d, 5, 5);
    lv_obj_set_style_radius(d, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(d, i < active ? C_ACCENT : lv_color_mix(C_TEXT, C_BG, 48), 0);
  }
  return row;
}

} // namespace zeus::ui::chrome
