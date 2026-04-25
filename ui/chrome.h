// Reusable UI chrome: screen wrapper, status bar, hint bar, ring progress, hold bar.
#pragma once
#include "lv_conf_setup.h"
#include <lvgl.h>

namespace zeus::ui::chrome {

// Base screen: black bg, 320x240. Pass in an existing lv_obj_t (usually the active screen).
lv_obj_t* make_screen();

// Top status bar (height 28). back_cb non-null draws a back chevron instead of status dot.
lv_obj_t* status_bar(lv_obj_t* parent,
                     const char* title,
                     const char* tone = "ok",
                     const char* time_str = "",
                     bool show_back = false,
                     lv_event_cb_t back_cb = nullptr,
                     void* back_user_data = nullptr,
                     lv_obj_t** out_time_label = nullptr);

// Bottom hint bar (height 26).  tone = "" (accent-less) | "accent" | "danger".
lv_obj_t* hint_bar(lv_obj_t* parent, const char* text, const char* tone = "");

// Bottom hold-to-start bar: fill animated separately via set_hold_progress.
lv_obj_t* hold_bar(lv_obj_t* parent, const char* label);
void      set_hold_progress(lv_obj_t* bar, float progress);  // 0..1

// Ring progress: arc + center label object reference returned via out_center.
lv_obj_t* ring_progress(lv_obj_t* parent,
                        int16_t cx, int16_t cy, int16_t size, int16_t stroke,
                        float progress,
                        lv_color_t track, lv_color_t fill,
                        lv_obj_t** out_center = nullptr);
void      set_ring_progress(lv_obj_t* arc, float progress);
void      set_ring_color(lv_obj_t* arc, lv_color_t c);

// Card helper (rounded, panel/card background).
lv_obj_t* card(lv_obj_t* parent, lv_coord_t w, lv_coord_t h,
               lv_color_t bg, bool bordered = false,
               lv_color_t border_color = lv_color_black());

// Pill / chip (duration badge etc.)
lv_obj_t* pill(lv_obj_t* parent, const char* text, lv_color_t fg, lv_color_t bg);

// Dashed tutorial image placeholder (100x112 in the mock, but sized by caller).
lv_obj_t* tutorial_img(lv_obj_t* parent, lv_coord_t w, lv_coord_t h, const char* label);

// Phase dots (rendered bottom-right of cycle card).
lv_obj_t* phase_dots(lv_obj_t* parent, uint8_t total, uint8_t active);

} // namespace zeus::ui::chrome
