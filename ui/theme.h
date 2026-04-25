// LVGL theme derived from Zeus Interface styles.css.
#pragma once
#include "lv_conf_setup.h"
#include <lvgl.h>

namespace zeus::ui::theme {

// Palette. static const gives each TU its own copy (~34 bytes, acceptable for ESP32).
static const lv_color_t C_BG         = LV_COLOR_MAKE(0x00, 0x00, 0x00);
static const lv_color_t C_PANEL      = LV_COLOR_MAKE(0x16, 0x1E, 0x20);
static const lv_color_t C_CARD       = LV_COLOR_MAKE(0x1F, 0x1F, 0x1F);
static const lv_color_t C_BAR        = LV_COLOR_MAKE(0x15, 0x15, 0x15);
static const lv_color_t C_TEXT       = LV_COLOR_MAKE(0xFF, 0xFF, 0xFF);
static const lv_color_t C_TEXT_DIM   = LV_COLOR_MAKE(0x80, 0x80, 0x80);
static const lv_color_t C_TEXT_FAINT = LV_COLOR_MAKE(0x4D, 0x4D, 0x4D);
static const lv_color_t C_ACCENT     = LV_COLOR_MAKE(0x6B, 0xC8, 0xE9);
static const lv_color_t C_ACCENT_WARM= LV_COLOR_MAKE(0xE9, 0xB4, 0x6B);
static const lv_color_t C_DANGER     = LV_COLOR_MAKE(0xE9, 0x6B, 0x6B);
static const lv_color_t C_SUCCESS    = LV_COLOR_MAKE(0x6B, 0xE9, 0x8F);

// Dimmed panel / card variants.
static const lv_color_t C_PANEL_DIM  = LV_COLOR_MAKE(0x0A, 0x10, 0x13);
static const lv_color_t C_CARD_DIM   = LV_COLOR_MAKE(0x14, 0x1E, 0x20);

// Feedback tones for the 5-minute ozone purge backdrop.
static const lv_color_t C_DANGER_BG  = LV_COLOR_MAKE(0x3C, 0x0E, 0x0E);
static const lv_color_t C_SUCCESS_BG = LV_COLOR_MAKE(0x0D, 0x23, 0x29);

// Status-bar dot color helper
static inline lv_color_t dot_for_status(const char* tone) {
  if (!tone) return C_ACCENT;
  if (tone[0]=='o') return C_SUCCESS;          // "ok"
  if (tone[0]=='w') return C_ACCENT_WARM;      // "warn"
  if (tone[0]=='e') return C_DANGER;           // "err"
  return C_ACCENT;
}

} // namespace zeus::ui::theme
