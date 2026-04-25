#include "screens.h"
#include "chrome.h"
#include "theme.h"
#include "hardware/button_led.h"
#include "hardware/display.h"
#include "hardware/io.h"
#include "state/app_state.h"
#include "state/cycle.h"
#include "net/wifi_provision.h"
#include "config.h"
#include <time.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#if LVGL_VERSION_MAJOR < 9
LV_IMG_DECLARE(zeuscloudlogo);
#endif

namespace zeus::ui {

using namespace zeus::ui::theme;
namespace ch   = zeus::ui::chrome;
namespace btn  = zeus::hw::button_led;
namespace disp = zeus::hw::display;
namespace io   = zeus::hw::io;
namespace appst= zeus::state;

// ────────────────────── module-local state ──────────────────────
struct ScreenState {
  lv_obj_t* cur       = nullptr;
  ScreenId  id        = ScreenId::Boot;

  // Dynamic pointers that live updates need to find.
  lv_obj_t* time_label    = nullptr;
  uint32_t  time_marker   = UINT32_MAX;
  lv_obj_t* cycle_ring    = nullptr;
  lv_obj_t* cycle_time    = nullptr;
  lv_obj_t* cycle_eta     = nullptr;
  lv_obj_t* cycle_phase   = nullptr;
  lv_obj_t* cycle_dots    = nullptr;
  uint8_t   cycle_phase_idx = 0;
  lv_obj_t* abort_ring    = nullptr;
  lv_obj_t* abort_time    = nullptr;
  lv_obj_t* hold_bar      = nullptr;
  lv_obj_t* hold_ring     = nullptr;
  lv_obj_t* hold_sec_lbl  = nullptr;

  // Carousel page dots for mode select.
  lv_obj_t* mode_card_host = nullptr;
  lv_obj_t* mode_peek_left = nullptr;
  lv_obj_t* mode_peek_right = nullptr;
  lv_obj_t* mode_prev_btn  = nullptr;
  lv_obj_t* mode_next_btn  = nullptr;
  lv_obj_t* mode_page_dots[3] = {nullptr,nullptr,nullptr};

  // Pagination state for settings.
  uint8_t   settings_page = 0;

  // Onboarding / tutorial indices.
  uint8_t   onb_step = 0;
  uint8_t   tut_step = 1;

  // Error kind currently shown.
  ErrorKind err_kind = ErrorKind::FilterMissing;

  // Persistent carousel selection.
  uint8_t   mode_idx = 1;
};

static ScreenState S;
static constexpr uint32_t DEFAULT_CLOCK_START_MINUTES = (19UL * 60UL) + 42UL;
static uint32_t CLOCK_BASE_MINUTES = DEFAULT_CLOCK_START_MINUTES;
static uint32_t CLOCK_BASE_SET_MS  = 0;
static bool CLOCK_IS_INITIALIZED = false;

// Local "mode" catalog — mirrors config.h but with accent color and ordering.
struct ModeMeta {
  const CycleProfile* p;
  lv_color_t accent;
};
static ModeMeta MODES[3] = {
  {&CYCLE_QUICK,    C_ACCENT},
  {&CYCLE_STANDARD, C_ACCENT},
  {&CYCLE_DEEP,     C_ACCENT_WARM},
};

static const char* mode_name_for_index(uint8_t idx) {
  return MODES[idx % 3].p->name;
}

static uint8_t brightness_percent_from_duty(uint8_t duty) {
  return (uint8_t)((((uint32_t)duty * 100UL) + 127UL) / 255UL);
}

static uint8_t brightness_duty_from_percent(uint8_t percent) {
  if (percent > 100) percent = 100;
  return (uint8_t)((((uint32_t)percent * 255UL) + 50UL) / 100UL);
}

uint8_t  selected_mode_index()           { return S.mode_idx; }
void     set_selected_mode_index(uint8_t idx) { S.mode_idx = idx % 3; }
const CycleProfile* selected_profile()   { return MODES[S.mode_idx].p; }
ScreenId current_screen()                { return S.id; }

// ────────────────────── helpers ──────────────────────
static void swap_screen(lv_obj_t* next, ScreenId id) {
  lv_obj_t* old = S.cur;
  S.cur = next;
  S.id  = id;
  // Reset all dynamic pointers; individual screens repopulate as needed.
  S.time_label = S.cycle_ring = S.cycle_time = S.cycle_eta = nullptr;
  S.time_marker = UINT32_MAX;
  S.cycle_phase = S.cycle_dots = S.abort_ring = S.abort_time = nullptr;
  S.cycle_phase_idx = 0;
  S.hold_bar = S.hold_ring = S.hold_sec_lbl = nullptr;
  S.mode_card_host = nullptr;
  S.mode_peek_left = S.mode_peek_right = nullptr;
  S.mode_prev_btn = S.mode_next_btn = nullptr;
  S.mode_page_dots[0] = S.mode_page_dots[1] = S.mode_page_dots[2] = nullptr;
  lv_scr_load(next);
  if (old) lv_obj_del(old);
}

static void format_clock_minutes(char* out, size_t n, uint32_t total_minutes) {
  uint32_t minutes_in_day = total_minutes % (24UL * 60UL);
  uint32_t h = minutes_in_day / 60UL;
  uint32_t m = minutes_in_day % 60UL;
  const char* ampm = (h < 12) ? "AM" : "PM";
  int h12 = h % 12; if (h12 == 0) h12 = 12;
  snprintf(out, n, "%d:%02d %s", h12, m, ampm);
}

static void ensure_clock_seeded() {
  if (CLOCK_IS_INITIALIZED) return;
  CLOCK_BASE_MINUTES = persistedClockStartMinutes % (24UL * 60UL);
  CLOCK_BASE_SET_MS = millis();
  CLOCK_IS_INITIALIZED = true;
}

void init_clock_from_persisted() {
  CLOCK_BASE_MINUTES = persistedClockStartMinutes % (24UL * 60UL);
  CLOCK_BASE_SET_MS = millis();
  CLOCK_IS_INITIALIZED = true;
  S.time_marker = UINT32_MAX;
}

static uint32_t clock_total_minutes_at(uint32_t uptime_ms) {
  ensure_clock_seeded();
  uint32_t delta_minutes = (uptime_ms - CLOCK_BASE_SET_MS) / 60000UL;
  return CLOCK_BASE_MINUTES + delta_minutes;
}

static void current_time_string(char* out, size_t n) {
  format_clock_minutes(out, n, clock_total_minutes_at(millis()));
}

static void eta_time_string(char* out, size_t n, uint32_t seconds_from_now) {
  uint32_t future_ms = millis() + (seconds_from_now * 1000UL);
  format_clock_minutes(out, n, clock_total_minutes_at(future_ms));
}

static void set_clock_12h(int hour12, int minute, bool is_am) {
  uint32_t h24 = (uint32_t)(hour12 % 12);
  if (!is_am) h24 += 12UL;
  CLOCK_BASE_MINUTES = (h24 * 60UL) + (uint32_t)minute;
  CLOCK_BASE_SET_MS = millis();
  CLOCK_IS_INITIALIZED = true;
  save_clock_setting(CLOCK_BASE_MINUTES);
  S.time_marker = UINT32_MAX;
}

static void duration_string(char* out, size_t n, uint32_t seconds) {
  if (seconds >= 3600) {
    snprintf(out, n, "%u h %02u m", (unsigned)(seconds / 3600), (unsigned)((seconds % 3600) / 60));
  } else {
    snprintf(out, n, "%u m", (unsigned)((seconds + 59) / 60));
  }
}

// Event trampolines. user_data is reinterpret_cast to a function pointer.
static void click_cb_invoke_nav(lv_event_t* e) {
  auto fn = (void(*)())lv_event_get_user_data(e);
  if (fn) fn();
}
static void add_clickable_nav(lv_obj_t* obj, void(*fn)()) {
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(obj, click_cb_invoke_nav, LV_EVENT_CLICKED, (void*)fn);
}
static lv_obj_t* make_cloud_logo(lv_obj_t* parent, lv_coord_t w, lv_coord_t h, lv_color_t color);
#if LVGL_VERSION_MAJOR < 9
static lv_obj_t* make_cloud_logo_asset(lv_obj_t* parent, lv_coord_t w, lv_coord_t h);
#endif

static void touch_button_emulation_cb(lv_event_t* e) {
  if (!TOUCH_PRESS_EMULATES_BUTTON) return;

  lv_event_code_t code = lv_event_get_code(e);
  if (code == LV_EVENT_PRESSED || code == LV_EVENT_PRESSING) {
    io::force_button(true);
  } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST || code == LV_EVENT_DELETE) {
    io::force_button(false);
  }
}

// ────────────────────── Boot ──────────────────────
void show_boot() {
  lv_obj_t* scr = ch::make_screen();
#if LVGL_VERSION_MAJOR < 9
  lv_obj_t* logo = lv_img_create(scr);
  lv_img_set_src(logo, &zeuscloudlogo);
  lv_obj_set_style_img_recolor(logo, C_ACCENT, 0);
  lv_obj_set_style_img_recolor_opa(logo, LV_OPA_COVER, 0);
#else
  lv_obj_t* logo = make_cloud_logo(scr, 236, 142, C_ACCENT);
#endif
  lv_obj_center(logo);
  lv_obj_set_y(logo, -2);

  swap_screen(scr, ScreenId::Boot);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Main Menu ──────────────────────
static void nav_menu()        { appst::nav_menu(); }
static void nav_mode_select() { show_mode_select(defaultModeIndex); }
static void nav_info()        { appst::nav_info_hub(); }
static void nav_maint()       { appst::nav_maintenance(); }
static void nav_settings()    { appst::nav_settings(); }

// Compose the Zeus cloud silhouette out of LVGL primitives — base slab + three
// top bumps. Reproduces the SVG (viewBox 200x120) at runtime so we don't ship a
// rasterized bitmap on flash. Container w/h should keep ~5:3 aspect ratio.
static lv_obj_t* make_cloud_logo(lv_obj_t* parent, lv_coord_t w, lv_coord_t h, lv_color_t color) {
  lv_obj_t* root = lv_obj_create(parent);
  lv_obj_remove_style_all(root);
  lv_obj_set_size(root, w, h);
  lv_obj_clear_flag(root, LV_OBJ_FLAG_SCROLLABLE);

  auto add_circle = [&](float cx_v, float cy_v, float r_v) {
    lv_coord_t r  = (lv_coord_t)((r_v  * (float)w) / 200.0f);
    lv_coord_t cx = (lv_coord_t)((cx_v * (float)w) / 200.0f);
    lv_coord_t cy = (lv_coord_t)((cy_v * (float)h) / 120.0f);
    lv_obj_t* o = lv_obj_create(root);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_size(o, r * 2, r * 2);
    lv_obj_set_pos(o, cx - r, cy - r);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  };

  auto add_rect = [&](float x_v, float y_v, float w_v, float h_v, float r_v) {
    lv_coord_t x  = (lv_coord_t)((x_v  * (float)w) / 200.0f);
    lv_coord_t y  = (lv_coord_t)((y_v  * (float)h) / 120.0f);
    lv_coord_t ww = (lv_coord_t)((w_v  * (float)w) / 200.0f);
    lv_coord_t hh = (lv_coord_t)((h_v  * (float)h) / 120.0f);
    lv_coord_t rr = (lv_coord_t)((r_v  * (float)w) / 200.0f);
    lv_obj_t* o = lv_obj_create(root);
    lv_obj_remove_style_all(o);
    lv_obj_set_style_bg_color(o, color, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(o, rr, 0);
    lv_obj_set_size(o, ww, hh);
    lv_obj_set_pos(o, x, y);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  };

  add_rect  (18.f,  72.f, 164.f, 32.f, 16.f);
  add_circle(61.f,  63.f, 34.f);
  add_circle(104.f, 47.f, 42.f);
  add_circle(145.f, 66.f, 29.f);
  add_rect  (40.f,  88.f, 120.f, 18.f, 9.f);
  return root;
}

#if LVGL_VERSION_MAJOR < 9
static lv_obj_t* make_cloud_logo_asset(lv_obj_t* parent, lv_coord_t w, lv_coord_t h) {
  constexpr lv_coord_t kSrcW = 320;
  constexpr lv_coord_t kSrcH = 240;
  constexpr lv_coord_t kCropX = 53;
  constexpr lv_coord_t kCropY = 40;
  constexpr lv_coord_t kCropW = 214;
  constexpr lv_coord_t kCropH = 160;

  lv_obj_t* frame = lv_obj_create(parent);
  lv_obj_remove_style_all(frame);
  lv_obj_set_size(frame, w, h);
  lv_obj_set_style_bg_opa(frame, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_opa(frame, LV_OPA_TRANSP, 0);
  lv_obj_set_style_radius(frame, 1, 0);
  lv_obj_set_style_clip_corner(frame, true, 0);
  lv_obj_clear_flag(frame, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_OVERFLOW_VISIBLE);

  lv_obj_t* img = lv_img_create(frame);
  lv_img_set_src(img, &zeuscloudlogo);
  lv_obj_set_style_img_recolor(img, C_ACCENT, 0);
  lv_obj_set_style_img_recolor_opa(img, LV_OPA_COVER, 0);
  lv_obj_clear_flag(img, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_opa(img, LV_OPA_TRANSP, 0);

  // Sample the centered inner ~2/3 of the source so the logo reads larger
  // in the menu tile while keeping the boot logo unchanged.
  uint32_t zoom_w = ((uint32_t)w * 256U) / (uint32_t)kCropW;
  uint32_t zoom_h = ((uint32_t)h * 256U) / (uint32_t)kCropH;
  uint16_t zoom = (uint16_t)((zoom_w > zoom_h) ? zoom_w : zoom_h);
  if (zoom == 0) zoom = 1;
  lv_img_set_zoom(img, zoom);
  lv_img_set_offset_x(img, kCropX);
  lv_img_set_offset_y(img, kCropY);

  lv_coord_t draw_w = (lv_coord_t)(((int32_t)kSrcW * (int32_t)zoom) / 256);
  lv_coord_t draw_h = (lv_coord_t)(((int32_t)kSrcH * (int32_t)zoom) / 256);
  lv_obj_set_pos(img, (w - draw_w) / 2, (h - draw_h) / 2);
  return frame;
}
#endif

static lv_obj_t* make_tile(lv_obj_t* parent, const char* label, const char* symbol,
                           bool primary, void(*on_click)()) {
  lv_obj_t* tile = lv_obj_create(parent);
  lv_obj_remove_style_all(tile);
  lv_obj_set_style_radius(tile, 10, 0);
  lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
  if (primary) {
    lv_obj_set_style_bg_color(tile, lv_color_white(), 0);
  } else {
    lv_obj_set_style_bg_color(tile, C_CARD, 0);
  }
  lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(tile, 6, 0);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
  add_clickable_nav(tile, on_click);

  if (primary) {
#if LVGL_VERSION_MAJOR < 9
    make_cloud_logo_asset(tile, 126, 76);
#else
    make_cloud_logo(tile, 126, 76, C_ACCENT);
#endif

    lv_obj_t* lbl = lv_label_create(tile);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_make(0x00,0x10,0x18), 0);
  } else {
    lv_obj_t* icon = lv_label_create(tile);
    lv_label_set_text(icon, symbol);
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(icon, C_TEXT, 0);

    lv_obj_t* lbl = lv_label_create(tile);
    lv_label_set_text(lbl, label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, C_TEXT, 0);
  }
  return tile;
}

void show_menu() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;

  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Ready", "ok", ts, false, nullptr, nullptr, &time_label);

  // Top full-width clean tile, bottom row of three equal tiles.
  lv_obj_t* grid = lv_obj_create(scr);
  lv_obj_remove_style_all(grid);
  lv_obj_set_size(grid, 300, 206);
  lv_obj_set_pos(grid, 10, 32);
  lv_obj_clear_flag(grid, LV_OBJ_FLAG_SCROLLABLE);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(11), LV_GRID_FR(9), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(grid, col_dsc, row_dsc);
  lv_obj_set_style_pad_row(grid, 6, 0);
  lv_obj_set_style_pad_column(grid, 6, 0);
  lv_obj_set_layout(grid, LV_LAYOUT_GRID);

  lv_obj_t* t;
  t = make_tile(grid, "Clean",       LV_SYMBOL_POWER, true,  nav_mode_select);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 0, 3, LV_GRID_ALIGN_STRETCH, 0, 1);
  t = make_tile(grid, "Info",        LV_SYMBOL_KEYBOARD, false, nav_info);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 0, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
  t = make_tile(grid, "Maintenance", LV_SYMBOL_SETTINGS, false, nav_maint);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
  t = make_tile(grid, "Settings",    LV_SYMBOL_LIST, false, nav_settings);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 2, 1, LV_GRID_ALIGN_STRETCH, 1, 1);

  swap_screen(scr, ScreenId::Menu);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Mode Selector ──────────────────────
static void build_mode_card(lv_obj_t* host, const ModeMeta& meta) {
  lv_obj_clean(host);
  lv_obj_t* c = ch::card(host, 218, 158, C_PANEL, true, C_TEXT);
  lv_obj_center(c);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(c, 8, 0);

  lv_obj_t* name = lv_label_create(c);
  lv_label_set_text(name, meta.p->name);
  lv_obj_set_style_text_font(name, &lv_font_montserrat_36, 0);
  lv_obj_set_style_text_color(name, C_TEXT, 0);

  lv_obj_t* desc = lv_label_create(c);
  lv_label_set_text(desc, meta.p->desc);
  lv_obj_set_style_text_font(desc, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(desc, C_TEXT_DIM, 0);
  lv_label_set_long_mode(desc, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(desc, 188);
  lv_obj_set_style_text_align(desc, LV_TEXT_ALIGN_CENTER, 0);

  char dur[32]; duration_string(dur, sizeof(dur), cycle_total_s(*meta.p));
  ch::pill(c, dur, meta.accent, lv_color_mix(meta.accent, C_BG, 48));

  if (TOUCH_PRESS_EMULATES_BUTTON) {
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(c, touch_button_emulation_cb, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(c, touch_button_emulation_cb, LV_EVENT_PRESSING, nullptr);
    lv_obj_add_event_cb(c, touch_button_emulation_cb, LV_EVENT_RELEASED, nullptr);
    lv_obj_add_event_cb(c, touch_button_emulation_cb, LV_EVENT_PRESS_LOST, nullptr);
    lv_obj_add_event_cb(c, touch_button_emulation_cb, LV_EVENT_DELETE, nullptr);
  }
}

static void refresh_mode_selector_ui() {
  if (S.mode_card_host) build_mode_card(S.mode_card_host, MODES[S.mode_idx]);

  if (S.mode_peek_left) {
    if (S.mode_idx == 0) lv_obj_add_flag(S.mode_peek_left, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(S.mode_peek_left, LV_OBJ_FLAG_HIDDEN);
  }

  if (S.mode_peek_right) {
    if (S.mode_idx >= 2) lv_obj_add_flag(S.mode_peek_right, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(S.mode_peek_right, LV_OBJ_FLAG_HIDDEN);
  }

  for (int i = 0; i < 3; ++i) {
    if (!S.mode_page_dots[i]) continue;
    lv_obj_set_style_bg_color(S.mode_page_dots[i], i == S.mode_idx ? C_ACCENT : C_TEXT_FAINT, 0);
    lv_obj_set_width(S.mode_page_dots[i], i == S.mode_idx ? 14 : 5);
  }

  if (S.mode_prev_btn) {
    if (S.mode_idx == 0) lv_obj_add_flag(S.mode_prev_btn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(S.mode_prev_btn, LV_OBJ_FLAG_HIDDEN);
  }

  if (S.mode_next_btn) {
    if (S.mode_idx >= 2) lv_obj_add_flag(S.mode_next_btn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_clear_flag(S.mode_next_btn, LV_OBJ_FLAG_HIDDEN);
  }
}

static void nav_mode_prev() {
  if (S.mode_idx == 0) return;
  --S.mode_idx;
  refresh_mode_selector_ui();
}
static void nav_mode_next() {
  if (S.mode_idx >= 2) return;
  ++S.mode_idx;
  refresh_mode_selector_ui();
}

void show_mode_select(uint8_t index) {
  S.mode_idx = index % 3;
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Cleaning mode", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); }, nullptr, &time_label);

  // Peeks (behind the main card)
  lv_obj_t* peek_l = lv_obj_create(scr);
  lv_obj_remove_style_all(peek_l);
  lv_obj_set_size(peek_l, 48, 158);
  lv_obj_set_pos(peek_l, -41, 37);
  lv_obj_set_style_radius(peek_l, 10, 0);
  lv_obj_set_style_bg_color(peek_l, C_CARD_DIM, 0);
  lv_obj_set_style_bg_opa(peek_l, LV_OPA_60, 0);

  lv_obj_t* peek_r = lv_obj_create(scr);
  lv_obj_remove_style_all(peek_r);
  lv_obj_set_size(peek_r, 48, 158);
  lv_obj_set_pos(peek_r, 320 - 7, 37);
  lv_obj_set_style_radius(peek_r, 10, 0);
  lv_obj_set_style_bg_color(peek_r, C_CARD_DIM, 0);
  lv_obj_set_style_bg_opa(peek_r, LV_OPA_60, 0);

  // Host for the main mode card
  lv_obj_t* host = lv_obj_create(scr);
  lv_obj_remove_style_all(host);
  lv_obj_set_size(host, 218, 158);
  lv_obj_set_pos(host, (320 - 218) / 2, 37);
  lv_obj_clear_flag(host, LV_OBJ_FLAG_SCROLLABLE);
  build_mode_card(host, MODES[S.mode_idx]);

  // Chevrons
  auto make_chev = [&](int x, const char* sym, void(*fn)()) {
    lv_obj_t* c = lv_obj_create(scr);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 44, 44);
    lv_obj_set_pos(c, x, 37 + 54);
    lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(c, lv_color_mix(C_TEXT, C_BG, 20), 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c, C_TEXT_FAINT, 0);
    lv_obj_set_style_border_width(c, 1, 0);
    lv_obj_set_ext_click_area(c, 10);
    lv_obj_t* l = lv_label_create(c);
    lv_label_set_text(l, sym);
    lv_obj_center(l);
    lv_obj_set_style_text_color(l, C_TEXT, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_18, 0);
    add_clickable_nav(c, fn);
    return c;
  };
  lv_obj_t* prev_btn = make_chev(6, LV_SYMBOL_LEFT, nav_mode_prev);
  lv_obj_t* next_btn = make_chev(320 - 50, LV_SYMBOL_RIGHT, nav_mode_next);

  // Page dots
  lv_obj_t* dots = lv_obj_create(scr);
  lv_obj_remove_style_all(dots);
  lv_obj_set_size(dots, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(dots, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_gap(dots, 5, 0);
  for (int i = 0; i < 3; ++i) {
    lv_obj_t* d = lv_obj_create(dots);
    lv_obj_remove_style_all(d);
    lv_obj_set_size(d, i == S.mode_idx ? 14 : 5, 5);
    lv_obj_set_style_radius(d, 3, 0);
    lv_obj_set_style_bg_color(d, i == S.mode_idx ? C_ACCENT : C_TEXT_FAINT, 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
  }
  lv_obj_align(dots, LV_ALIGN_BOTTOM_MID, 0, -30);

  // Bottom hint bar (tap-and-hold the button IRL to start; also touch-hold here for demo)
  ch::hint_bar(scr, "PRESS AND HOLD BUTTON TO START", "accent");

  swap_screen(scr, ScreenId::ModeSelect);
  S.time_label = time_label;
  S.mode_card_host = host;
  S.mode_peek_left = peek_l;
  S.mode_peek_right = peek_r;
  S.mode_prev_btn = prev_btn;
  S.mode_next_btn = next_btn;
  for (int i = 0; i < 3; ++i) {
    S.mode_page_dots[i] = lv_obj_get_child(dots, i);
  }
  refresh_mode_selector_ui();
  btn::set_mode(btn::Mode::PulseSin);          // sinusoidal pulse per spec
}

// ────────────────────── Hold to Start ──────────────────────
void show_hold() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Starting...", "ok", ts, false, nullptr, nullptr, &time_label);

  lv_obj_t* panel = ch::card(scr, 288, 170, C_PANEL, false, C_PANEL);
  lv_obj_set_pos(panel, 16, 34);
  lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(panel, 6, 0);
  if (TOUCH_PRESS_EMULATES_BUTTON) {
    lv_obj_add_flag(panel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(panel, touch_button_emulation_cb, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(panel, touch_button_emulation_cb, LV_EVENT_PRESSING, nullptr);
    lv_obj_add_event_cb(panel, touch_button_emulation_cb, LV_EVENT_RELEASED, nullptr);
    lv_obj_add_event_cb(panel, touch_button_emulation_cb, LV_EVENT_PRESS_LOST, nullptr);
    lv_obj_add_event_cb(panel, touch_button_emulation_cb, LV_EVENT_DELETE, nullptr);
  }

  lv_obj_t* center;
  // Flex parent lays out the arc; its internal set_pos is ignored.
  lv_obj_t* arc = ch::ring_progress(panel, 0, 0, 116, 10, 0.0f,
                                    lv_color_mix(C_TEXT, C_BG, 32), C_ACCENT, &center);

  lv_obj_t* seclbl = lv_label_create(center);
  lv_label_set_text(seclbl, "2s");
  lv_obj_set_style_text_font(seclbl, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_color(seclbl, C_TEXT, 0);

  lv_obj_t* sub = lv_label_create(center);
  lv_label_set_text(sub, "HOLD");
  lv_obj_set_style_text_font(sub, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(sub, C_TEXT_DIM, 0);
  lv_obj_set_style_text_letter_space(sub, 1, 0);

  const CycleProfile* p = selected_profile();
  char meta[48];
  char dur[24]; duration_string(dur, sizeof(dur), cycle_total_s(*p));
  snprintf(meta, sizeof(meta), "%s  ·  %s", p->name, dur);
  lv_obj_t* metaL = lv_label_create(panel);
  lv_label_set_text(metaL, meta);
  lv_obj_set_style_text_font(metaL, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(metaL, C_TEXT_DIM, 0);

  lv_obj_t* bar = ch::hold_bar(scr, "HOLD BUTTON TO START");
  swap_screen(scr, ScreenId::Hold);
  S.time_label = time_label;
  S.hold_bar = bar;
  S.hold_ring = arc;
  S.hold_sec_lbl = seclbl;
}

void set_hold_progress_ui(float progress) {
  if (S.id != ScreenId::Hold) return;
  if (S.hold_bar) ch::set_hold_progress(S.hold_bar, progress);
  if (S.hold_ring) ch::set_ring_progress(S.hold_ring, progress);
  if (S.hold_sec_lbl) {
    int remaining = (int)ceilf(2.0f * (1.0f - progress));
    if (remaining < 0) remaining = 0;
    char t[8]; snprintf(t, sizeof(t), "%ds", remaining);
    lv_label_set_text(S.hold_sec_lbl, t);
  }
}

// ────────────────────── In-Cycle ──────────────────────
static const char* phase_name(cycle::Phase p) {
  switch (p) {
    case cycle::Phase::Drying:   return "DRYING";
    case cycle::Phase::Fill:     return "OZONE FILL";
    case cycle::Phase::Steep:    return "STEEPING";
    case cycle::Phase::Scrub:    return "SCRUBBING";
    case cycle::Phase::Purge:    return "PURGING";
    case cycle::Phase::Complete: return "DONE";
    default:                     return "IDLE";
  }
}
static uint8_t phase_index(cycle::Phase p) {
  // For the 4-dot phase strip we show (Drying / Fill-loop / Scrub-loop / Purge).
  // Compact mapping: Drying=1, Fill/Steep=2, Scrub=3, Purge=4.
  switch (p) {
    case cycle::Phase::Drying:   return 1;
    case cycle::Phase::Fill:
    case cycle::Phase::Steep:    return 2;
    case cycle::Phase::Scrub:    return 3;
    case cycle::Phase::Purge:    return 4;
    case cycle::Phase::Complete: return 4;
    default:                     return 0;
  }
}

void show_cycle() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Locked", "warn", ts, false, nullptr, nullptr, &time_label);

  lv_obj_t* cardo = ch::card(scr, 288, 190, C_CARD, false, C_CARD);
  lv_obj_set_pos(cardo, 16, 34);

  // Mode label top-left of card
  const CycleProfile* p = selected_profile();
  lv_obj_t* mode_lbl = lv_label_create(cardo);
  lv_label_set_text(mode_lbl, p->name);
  lv_obj_set_style_text_font(mode_lbl, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(mode_lbl, C_TEXT_DIM, 0);
  lv_obj_set_style_text_letter_space(mode_lbl, 1, 0);
  lv_obj_align(mode_lbl, LV_ALIGN_TOP_LEFT, 12, 10);

  // Center ring
  lv_obj_t* center;
  lv_obj_t* arc = ch::ring_progress(cardo, 144, 90, 150, 10, 0.0f,
                                    lv_color_mix(C_TEXT, C_BG, 32), MODES[S.mode_idx].accent,
                                    &center);

  lv_obj_t* t = lv_label_create(center);
  lv_label_set_text(t, "--:--");
  lv_obj_set_style_text_font(t, &lv_font_montserrat_36, 0);
  lv_obj_set_style_text_color(t, C_TEXT, 0);

  lv_obj_t* eta = lv_label_create(center);
  lv_label_set_text(eta, "ETA --:--");
  lv_obj_set_style_text_font(eta, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(eta, C_TEXT_DIM, 0);

  // Phase row bottom of card
  lv_obj_t* phase_lbl = lv_label_create(cardo);
  lv_label_set_text(phase_lbl, "DRYING");
  lv_obj_set_style_text_font(phase_lbl, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(phase_lbl, C_TEXT_DIM, 0);
  lv_obj_set_style_text_letter_space(phase_lbl, 1, 0);
  lv_obj_align(phase_lbl, LV_ALIGN_BOTTOM_LEFT, 14, -10);

  lv_obj_t* dots = ch::phase_dots(cardo, 4, 1);
  lv_obj_align(dots, LV_ALIGN_BOTTOM_RIGHT, -14, -10);

  // Make the whole card tap-to-abort.
  add_clickable_nav(cardo, [](){ appst::nav_abort_request(); });

  swap_screen(scr, ScreenId::InCycle);
  S.time_label = time_label;
  S.cycle_ring = arc;
  S.cycle_time = t;
  S.cycle_eta = eta;
  S.cycle_phase = phase_lbl;
  S.cycle_dots = dots;
  S.cycle_phase_idx = 1;
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Complete ──────────────────────
void show_complete() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Done", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); }, nullptr, &time_label);

  lv_obj_t* cardo = ch::card(scr, 288, 190, C_CARD, false, C_CARD);
  lv_obj_set_pos(cardo, 16, 34);
  lv_obj_set_style_bg_color(cardo, C_SUCCESS_BG, 0);

  lv_obj_t* center;
  lv_obj_t* arc = ch::ring_progress(cardo, 144, 95, 150, 10, 1.0f,
                                    lv_color_mix(C_SUCCESS, C_BG, 48), C_SUCCESS, &center);
  (void)arc;

  lv_obj_t* big = lv_label_create(center);
  lv_label_set_text(big, "Complete");
  lv_obj_set_style_text_font(big, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_color(big, C_SUCCESS, 0);

  lv_obj_t* sub = lv_label_create(center);
  lv_label_set_text(sub, "Safe to open");
  lv_obj_set_style_text_font(sub, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(sub, C_SUCCESS, 0);
  lv_obj_set_style_text_opa(sub, LV_OPA_80, 0);

  ch::hint_bar(scr, "REMOVE GEAR", "accent");
  swap_screen(scr, ScreenId::Complete);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Abort Confirm modal ──────────────────────
void show_abort_confirm() {
  lv_obj_t* scr = ch::make_screen();
  // Dimmer behind the modal.
  lv_obj_set_style_bg_color(scr, C_BG, 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);

  lv_obj_t* modal = lv_obj_create(scr);
  lv_obj_remove_style_all(modal);
  lv_obj_set_size(modal, 280, 200);
  lv_obj_center(modal);
  lv_obj_set_style_radius(modal, 12, 0);
  lv_obj_set_style_bg_color(modal, C_PANEL, 0);
  lv_obj_set_style_bg_opa(modal, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(modal, lv_color_mix(C_DANGER, C_BG, 140), 0);
  lv_obj_set_style_border_width(modal, 1, 0);
  lv_obj_set_flex_flow(modal, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(modal, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(modal, 14, 0);
  lv_obj_clear_flag(modal, LV_OBJ_FLAG_SCROLLABLE);

  // Upper block: icon + title + body
  lv_obj_t* top = lv_obj_create(modal);
  lv_obj_remove_style_all(top);
  lv_obj_set_size(top, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(top, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(top, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(top, 6, 0);
  lv_obj_clear_flag(top, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* iconwrap = lv_obj_create(top);
  lv_obj_remove_style_all(iconwrap);
  lv_obj_set_size(iconwrap, 36, 36);
  lv_obj_set_style_bg_color(iconwrap, lv_color_mix(C_DANGER, C_BG, 40), 0);
  lv_obj_set_style_bg_opa(iconwrap, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(iconwrap, LV_RADIUS_CIRCLE, 0);
  lv_obj_t* icon = lv_label_create(iconwrap);
  lv_label_set_text(icon, LV_SYMBOL_WARNING);
  lv_obj_center(icon);
  lv_obj_set_style_text_color(icon, C_DANGER, 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_18, 0);

  lv_obj_t* title = lv_label_create(top);
  lv_label_set_text(title, "Cancel this cycle?");
  lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);

  lv_obj_t* body = lv_label_create(top);
  char msg[96];
  snprintf(msg, sizeof(msg),
           "Lid stays locked ~%u min while ozone is purged.",
           (unsigned)(ABORT_PURGE_S / 60));
  lv_label_set_text(body, msg);
  lv_obj_set_style_text_font(body, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(body, C_TEXT_DIM, 0);
  lv_obj_set_width(body, 240);
  lv_obj_set_style_text_align(body, LV_TEXT_ALIGN_CENTER, 0);

  // Buttons row
  lv_obj_t* row = lv_obj_create(modal);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 252, 36);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, 8, 0);

  auto make_btn = [&](const char* text, lv_color_t bg, lv_color_t fg, void(*fn)()) {
    lv_obj_t* b = lv_btn_create(row);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 122, 34);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_bg_color(b, bg, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    add_clickable_nav(b, fn);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, text);
    lv_obj_center(l);
    lv_obj_set_style_text_color(l, fg, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
  };
  make_btn("Keep running", C_CARD, C_TEXT, [](){ appst::nav_cycle(); });
  make_btn("Abort",        C_DANGER, C_TEXT, [](){ appst::nav_abort_execute(); });

  swap_screen(scr, ScreenId::AbortConfirm);
  // LED stays steady during confirm (still in cycle)
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Abort Countdown ──────────────────────
void show_abort_countdown() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Aborting", "err", ts, false, nullptr, nullptr, &time_label);

  lv_obj_t* cardo = ch::card(scr, 288, 182, C_DANGER_BG, false, C_DANGER_BG);
  lv_obj_set_pos(cardo, 16, 34);
  lv_obj_set_flex_flow(cardo, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(cardo, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(cardo, 4, 0);

  lv_obj_t* kicker = lv_label_create(cardo);
  lv_label_set_text(kicker, "PURGING OZONE");
  lv_obj_set_style_text_font(kicker, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(kicker, C_DANGER, 0);
  lv_obj_set_style_text_letter_space(kicker, 2, 0);

  lv_obj_t* center;
  lv_obj_t* arc = ch::ring_progress(cardo, 0, 0, 120, 8, 0.0f,
                                    lv_color_mix(C_DANGER, C_BG, 40), C_DANGER, &center);
  (void)arc;

  lv_obj_t* big = lv_label_create(center);
  lv_label_set_text(big, "5:00");
  lv_obj_set_style_text_font(big, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_color(big, C_TEXT, 0);

  lv_obj_t* sub = lv_label_create(center);
  lv_label_set_text(sub, "UNTIL SAFE");
  lv_obj_set_style_text_font(sub, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(sub, C_TEXT_DIM, 0);
  lv_obj_set_style_text_letter_space(sub, 1, 0);

  lv_obj_t* foot = lv_label_create(cardo);
  lv_label_set_text(foot, "Do not open. Filters scrubbing residual ozone.");
  lv_obj_set_style_text_font(foot, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(foot, C_TEXT_DIM, 0);
  lv_label_set_long_mode(foot, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(foot, 260);
  lv_obj_set_style_text_align(foot, LV_TEXT_ALIGN_CENTER, 0);

  ch::hint_bar(scr, "DO NOT OPEN", "danger");
  swap_screen(scr, ScreenId::AbortCountdown);
  S.time_label = time_label;
  S.abort_ring = arc;
  S.abort_time = big;
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Error screen ──────────────────────
void show_error(ErrorKind kind) {
  S.err_kind = kind;
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));

  const char* title; const char* body; const char* img_label;
  const char* tone_dot = "err"; bool warn = false;
  switch (kind) {
    case ErrorKind::FilterMissing:
      title = "Filter missing";
      body  = "Insert the filter cartridge before starting a cycle.";
      img_label = "INSERT\nFILTER"; break;
    case ErrorKind::LidNotClosed:
      title = "Lid not closed";
      body  = "Seal the lid fully. Ozone will not start until the latch reads closed.";
      img_label = "CLOSE\nLID"; break;
    case ErrorKind::FanFault:
      title = "Fan fault";
      body  = "Circulation fan is not spinning. Run Fan Self-Test from Maintenance.";
      img_label = "FAN\nFAULT"; break;
    case ErrorKind::FilterLife:
      title = "Filter life low";
      body  = "Only 4 hours left on this filter. Order a replacement soon.";
      img_label = "REPLACE\nFILTER";
      tone_dot = "warn"; warn = true; break;
  }
  ch::status_bar(scr, warn ? "Warning" : "Error", tone_dot, ts, false, nullptr, nullptr, &time_label);

  lv_obj_t* cardo = ch::card(scr, 288, 182, C_PANEL, true,
                             warn ? C_ACCENT_WARM : C_DANGER);
  lv_obj_set_pos(cardo, 16, 34);
  lv_obj_set_flex_flow(cardo, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(cardo, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(cardo, 12, 0);
  lv_obj_set_style_pad_all(cardo, 12, 0);

  ch::tutorial_img(cardo, 88, 140, img_label);

  lv_obj_t* right = lv_obj_create(cardo);
  lv_obj_remove_style_all(right);
  lv_obj_set_size(right, 160, 140);
  lv_obj_set_flex_flow(right, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(right, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_gap(right, 6, 0);
  lv_obj_clear_flag(right, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* iconwrap = lv_obj_create(right);
  lv_obj_remove_style_all(iconwrap);
  lv_obj_set_size(iconwrap, 32, 32);
  lv_obj_set_style_radius(iconwrap, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(iconwrap, lv_color_mix(warn ? C_ACCENT_WARM : C_DANGER, C_BG, 40), 0);
  lv_obj_set_style_bg_opa(iconwrap, LV_OPA_COVER, 0);
  lv_obj_t* icon = lv_label_create(iconwrap);
  lv_label_set_text(icon, warn ? LV_SYMBOL_WARNING : LV_SYMBOL_CLOSE);
  lv_obj_center(icon);
  lv_obj_set_style_text_color(icon, warn ? C_ACCENT_WARM : C_DANGER, 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_14, 0);

  lv_obj_t* t = lv_label_create(right);
  lv_label_set_text(t, title);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_16, 0);

  lv_obj_t* b = lv_label_create(right);
  lv_label_set_text(b, body);
  lv_obj_set_style_text_font(b, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(b, C_TEXT_DIM, 0);
  lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(b, 160);

  ch::hint_bar(scr, "TAP TO DISMISS", warn ? "accent" : "danger");

  // Whole screen is dismissable.
  add_clickable_nav(scr, [](){ appst::nav_menu(); });

  swap_screen(scr, ScreenId::Error);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Info Hub ──────────────────────
struct InfoRow { const char* label; const char* hint; const char* symbol; void(*fn)(); };

static void info_open_onboard() { appst::nav_onboarding(0); }
static void info_open_tutorial(){ appst::nav_tutorial_filter(1); }
static void info_open_cycle_help(){ appst::nav_onboarding(2); }   // reuse onboarding
static void info_open_ozone_help(){ appst::nav_onboarding(3); }

void show_info_hub() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Info", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); }, nullptr, &time_label);

  InfoRow rows[] = {
    {"How to use",          "4 steps", LV_SYMBOL_KEYBOARD, info_open_onboard},
    {"Change the filter",   "4 steps", LV_SYMBOL_REFRESH,  info_open_tutorial},
    {"Start a cycle",       "3 steps", LV_SYMBOL_PLAY,     info_open_cycle_help},
    {"About ozone safety",  "Read me", LV_SYMBOL_WARNING,  info_open_ozone_help},
  };

  lv_obj_t* list = lv_obj_create(scr);
  lv_obj_remove_style_all(list);
  lv_obj_set_size(list, 296, 176);
  lv_obj_set_pos(list, 12, 34);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_gap(list, 6, 0);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);

  for (size_t i = 0; i < sizeof(rows)/sizeof(rows[0]); ++i) {
    lv_obj_t* row = lv_obj_create(list);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 38);
    lv_obj_set_style_bg_color(row, C_CARD, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_pad_hor(row, 12, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (i == 3) {
      lv_obj_set_style_border_color(row, C_ACCENT_WARM, 0);
      lv_obj_set_style_border_width(row, 1, 0);
      lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
    }
    add_clickable_nav(row, rows[i].fn);

    lv_obj_t* left = lv_obj_create(row);
    lv_obj_remove_style_all(left);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    lv_obj_t* lbl = lv_label_create(left);
    lv_label_set_text(lbl, rows[i].label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);

    lv_obj_t* right = lv_label_create(row);
    lv_label_set_text_fmt(right, "%s  " LV_SYMBOL_RIGHT, rows[i].hint);
    lv_obj_set_style_text_color(right, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(right, &lv_font_montserrat_12, 0);
  }

  swap_screen(scr, ScreenId::InfoHub);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Onboarding ──────────────────────
struct OnbStep { const char* title; const char* body; const char* art; };
static const OnbStep ONB[4] = {
  {"Place gear inside", "Open the lid and lay sports gear loosely so air can circulate.", "BAG + GEAR"},
  {"Check the filter",  "Make sure the filter is secure on the underside of the lid.",     "FILTER"},
  {"Pick a mode",       "Quick for freshen-ups, Standard for daily use, Deep for rank gear.","MODE"},
  {"Hold the button",   "Hold 2 seconds to lock the lid and begin sanitizing.",            "BUTTON"},
};

static void onb_prev() {
  if (S.onb_step > 0) appst::nav_onboarding(S.onb_step - 1);
  else appst::nav_info_hub();
}
static void onb_next() {
  if (S.onb_step < 3) appst::nav_onboarding(S.onb_step + 1);
  else appst::nav_info_hub();
}

void show_onboarding(uint8_t step) {
  if (step > 3) step = 3;
  S.onb_step = step;
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  char title[24]; snprintf(title, sizeof(title), "How to use · %u/4", step+1);
  ch::status_bar(scr, title, "ok", ts, true, [](lv_event_t*){ appst::nav_info_hub(); }, nullptr, &S.time_label);

  lv_obj_t* row = lv_obj_create(scr);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 296, 170);
  lv_obj_set_pos(row, 12, 34);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, 10, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  char art[32]; snprintf(art, sizeof(art), "STEP %u\n%s", step+1, ONB[step].art);
  ch::tutorial_img(row, 90, 140, art);

  lv_obj_t* text = lv_obj_create(row);
  lv_obj_remove_style_all(text);
  lv_obj_set_size(text, 186, 140);
  lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(text, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_gap(text, 4, 0);
  lv_obj_clear_flag(text, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* kicker = lv_label_create(text);
  char k[16]; snprintf(k, sizeof(k), "STEP %u OF 4", step+1);
  lv_label_set_text(kicker, k);
  lv_obj_set_style_text_color(kicker, C_ACCENT, 0);
  lv_obj_set_style_text_font(kicker, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_letter_space(kicker, 2, 0);

  lv_obj_t* t = lv_label_create(text);
  lv_label_set_text(t, ONB[step].title);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_16, 0);

  lv_obj_t* b = lv_label_create(text);
  lv_label_set_text(b, ONB[step].body);
  lv_obj_set_style_text_font(b, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(b, C_TEXT_DIM, 0);
  lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(b, 186);

  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK  ·  NEXT  " LV_SYMBOL_RIGHT, "");

  // Split the hint bar area into left/right touch zones.
  lv_obj_t* left_hit = lv_obj_create(scr);
  lv_obj_remove_style_all(left_hit);
  lv_obj_set_size(left_hit, 160, 26);
  lv_obj_set_pos(left_hit, 0, 214);
  lv_obj_set_style_bg_opa(left_hit, LV_OPA_TRANSP, 0);
  add_clickable_nav(left_hit, onb_prev);

  lv_obj_t* right_hit = lv_obj_create(scr);
  lv_obj_remove_style_all(right_hit);
  lv_obj_set_size(right_hit, 160, 26);
  lv_obj_set_pos(right_hit, 160, 214);
  lv_obj_set_style_bg_opa(right_hit, LV_OPA_TRANSP, 0);
  add_clickable_nav(right_hit, onb_next);

  swap_screen(scr, ScreenId::Onboarding);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Tutorial: Filter swap ──────────────────────
struct TutStep { const char* title; const char* body; const char* art; };
static const TutStep TUT[4] = {
  {"Power off device",    "Unplug before opening the rear access panel.",                    "POWER OFF"},
  {"Pull filter slot",    "Twist filter counterclockwise and pull outward when loose.",      "REMOVE"},
  {"Insert new filter",   "Align tabs with grooves and twist clockwise until you hear a click.","INSERT"},
  {"Reset filter hours",  "Maintenance → Reset filter life.",                            "RESET HOURS"},
};

static void tut_prev() {
  if (S.tut_step > 1) appst::nav_tutorial_filter(S.tut_step - 1);
  else appst::nav_info_hub();
}
static void tut_next() {
  if (S.tut_step < 4) appst::nav_tutorial_filter(S.tut_step + 1);
  else appst::nav_info_hub();
}

void show_tutorial_filter(uint8_t step) {
  if (step < 1) step = 1; if (step > 4) step = 4;
  S.tut_step = step;
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  char title[32]; snprintf(title, sizeof(title), "Filter swap · %u/4", step);
  ch::status_bar(scr, title, "ok", ts, true, [](lv_event_t*){ appst::nav_info_hub(); }, nullptr, &S.time_label);

  lv_obj_t* row = lv_obj_create(scr);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 296, 170);
  lv_obj_set_pos(row, 12, 34);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, 10, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  char art[32]; snprintf(art, sizeof(art), "STEP %u\n%s", step, TUT[step-1].art);
  ch::tutorial_img(row, 90, 140, art);

  lv_obj_t* text = lv_obj_create(row);
  lv_obj_remove_style_all(text);
  lv_obj_set_size(text, 186, 140);
  lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(text, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_gap(text, 4, 0);
  lv_obj_clear_flag(text, LV_OBJ_FLAG_SCROLLABLE);

  char kicker[16]; snprintf(kicker, sizeof(kicker), "STEP %u OF 4", step);
  lv_obj_t* k = lv_label_create(text);
  lv_label_set_text(k, kicker);
  lv_obj_set_style_text_color(k, C_ACCENT, 0);
  lv_obj_set_style_text_font(k, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_letter_space(k, 2, 0);

  lv_obj_t* t = lv_label_create(text);
  lv_label_set_text(t, TUT[step-1].title);
  lv_obj_set_style_text_font(t, &lv_font_montserrat_16, 0);

  lv_obj_t* b = lv_label_create(text);
  lv_label_set_text(b, TUT[step-1].body);
  lv_obj_set_style_text_font(b, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(b, C_TEXT_DIM, 0);
  lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(b, 186);

  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK  ·  NEXT  " LV_SYMBOL_RIGHT, "");

  lv_obj_t* left_hit = lv_obj_create(scr);
  lv_obj_remove_style_all(left_hit);
  lv_obj_set_size(left_hit, 160, 26);
  lv_obj_set_pos(left_hit, 0, 214);
  lv_obj_set_style_bg_opa(left_hit, LV_OPA_TRANSP, 0);
  add_clickable_nav(left_hit, tut_prev);

  lv_obj_t* right_hit = lv_obj_create(scr);
  lv_obj_remove_style_all(right_hit);
  lv_obj_set_size(right_hit, 160, 26);
  lv_obj_set_pos(right_hit, 160, 214);
  lv_obj_set_style_bg_opa(right_hit, LV_OPA_TRANSP, 0);
  add_clickable_nav(right_hit, tut_next);

  swap_screen(scr, ScreenId::TutorialFilter);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Settings (paginated) ──────────────────────
struct SettingRow { const char* label; const char* value; const char* symbol; void(*fn)(); };

static void open_time_setter() { appst::nav_time_setter(); }
static void open_brightness_picker() { appst::nav_brightness_picker(); }
static void open_default_mode_picker() { appst::nav_default_mode_picker(); }
static void open_wifi_settings() { appst::nav_wifi_settings(); }

// Format the saved phone number as ***-***-1234 if at least 4 digits exist,
// else echo the raw value. Returns "Not set" when nothing is saved.
static void format_phone_masked(char* out, size_t n) {
  char raw[PHONE_MAX_LEN];
  if (!load_phone_number(raw, sizeof(raw))) { snprintf(out, n, "Not set"); return; }
  // Collect just the digits.
  char digits[PHONE_MAX_LEN]; size_t d = 0;
  for (size_t i = 0; raw[i] && d + 1 < sizeof(digits); ++i) {
    if (raw[i] >= '0' && raw[i] <= '9') digits[d++] = raw[i];
  }
  digits[d] = 0;
  if (d >= 4) {
    snprintf(out, n, "***-***-%s", digits + (d - 4));
  } else {
    snprintf(out, n, "%s", raw);
  }
}

static void format_wifi_ssid(char* out, size_t n) {
  if (zeus::net::is_sta_connected()) {
    const char* s = zeus::net::current_ssid();
    if (s && *s) { snprintf(out, n, "%s", s); return; }
  }
  if (has_saved_wifi()) {
    char ssid[WIFI_SSID_MAX_LEN], pass[WIFI_PASS_MAX_LEN];
    if (load_wifi_credentials(ssid, sizeof(ssid), pass, sizeof(pass)) && ssid[0]) {
      snprintf(out, n, "%s", ssid);
      return;
    }
  }
  snprintf(out, n, "Set up");
}

static const SettingRow SETTINGS[] = {
  {"Time",          "",         LV_SYMBOL_KEYBOARD, open_time_setter},
  {"Wi-Fi",         "",         LV_SYMBOL_WIFI,     open_wifi_settings},
  {"Phone",         "",         LV_SYMBOL_CALL,     open_wifi_settings},
  {"Brightness",    "",         LV_SYMBOL_BELL,     open_brightness_picker},
  {"Language",      "English",  LV_SYMBOL_COPY,     nullptr},
  {"Default mode",  "",         LV_SYMBOL_OK,       open_default_mode_picker},
};
static constexpr uint8_t SETTINGS_PER_PAGE = 3;
static constexpr uint8_t SETTINGS_TOTAL    = sizeof(SETTINGS)/sizeof(SETTINGS[0]);

static void settings_page_prev() {
  if (S.settings_page > 0) { S.settings_page--; show_settings(); }
}
static void settings_page_next() {
  uint8_t pages = (SETTINGS_TOTAL + SETTINGS_PER_PAGE - 1) / SETTINGS_PER_PAGE;
  if (S.settings_page + 1 < pages) { S.settings_page++; show_settings(); }
}

void show_settings() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Settings", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); }, nullptr, &time_label);

  uint8_t pages = (SETTINGS_TOTAL + SETTINGS_PER_PAGE - 1) / SETTINGS_PER_PAGE;
  if (S.settings_page >= pages) S.settings_page = 0;
  uint8_t start = S.settings_page * SETTINGS_PER_PAGE;

  lv_obj_t* list = lv_obj_create(scr);
  lv_obj_remove_style_all(list);
  lv_obj_set_size(list, 264, 196);
  lv_obj_set_pos(list, 8, 34);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_gap(list, 8, 0);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);

  for (uint8_t i = 0; i < SETTINGS_PER_PAGE; ++i) {
    uint8_t idx = start + i;
    if (idx >= SETTINGS_TOTAL) break;
    const SettingRow& r = SETTINGS[idx];
    lv_obj_t* row = lv_obj_create(list);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, 260, 60);
    lv_obj_set_style_bg_color(row, C_CARD, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_pad_hor(row, 12, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (r.fn) add_clickable_nav(row, r.fn);

    lv_obj_t* left = lv_obj_create(row);
    lv_obj_remove_style_all(left);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(left, 10, 0);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    lv_obj_t* ic = lv_label_create(left);
    lv_label_set_text(ic, r.symbol);
    lv_obj_set_style_text_color(ic, C_ACCENT, 0);
    lv_obj_set_style_text_font(ic, &lv_font_montserrat_14, 0);

    lv_obj_t* lbl = lv_label_create(left);
    lv_label_set_text(lbl, r.label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);

    lv_obj_t* vv = lv_label_create(row);
    char dynamic_value[36];
    const char* value = r.value;
    if (r.fn == open_time_setter) {
      current_time_string(dynamic_value, sizeof(dynamic_value));
      value = dynamic_value;
    } else if (r.fn == open_brightness_picker) {
      snprintf(dynamic_value, sizeof(dynamic_value), "%u%%", (unsigned)brightness_percent_from_duty(uiBrightnessDuty));
      value = dynamic_value;
    } else if (r.fn == open_default_mode_picker) {
      snprintf(dynamic_value, sizeof(dynamic_value), "%s", mode_name_for_index(defaultModeIndex));
      value = dynamic_value;
    } else if (strcmp(r.label, "Wi-Fi") == 0) {
      format_wifi_ssid(dynamic_value, sizeof(dynamic_value));
      value = dynamic_value;
    } else if (strcmp(r.label, "Phone") == 0) {
      format_phone_masked(dynamic_value, sizeof(dynamic_value));
      value = dynamic_value;
    }
    lv_label_set_text_fmt(vv, "%s  " LV_SYMBOL_RIGHT, value);
    lv_obj_set_style_text_color(vv, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(vv, &lv_font_montserrat_12, 0);
  }

  // Right-side pagination column
  auto make_scrlbtn = [&](int y, bool up, void(*fn)(), bool disabled) {
    lv_obj_t* b = lv_obj_create(scr);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 40, 76);
    lv_obj_set_pos(b, 280, y);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, lv_color_mix(C_TEXT, C_BG, disabled ? 10 : 26), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(b, C_TEXT_FAINT, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, up ? LV_SYMBOL_UP : LV_SYMBOL_DOWN);
    lv_obj_center(l);
    lv_obj_set_style_text_color(l, C_ACCENT, 0);
    if (!disabled) add_clickable_nav(b, fn);
    lv_obj_set_style_opa(b, disabled ? LV_OPA_40 : LV_OPA_COVER, 0);
    return b;
  };
  make_scrlbtn(42,  true,  settings_page_prev, S.settings_page == 0);
  make_scrlbtn(144, false, settings_page_next, S.settings_page + 1 >= pages);

  char pg[8]; snprintf(pg, sizeof(pg), "%u/%u", S.settings_page + 1, pages);
  lv_obj_t* pgl = lv_label_create(scr);
  lv_label_set_text(pgl, pg);
  lv_obj_set_pos(pgl, 290, 124);
  lv_obj_set_style_text_color(pgl, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(pgl, &lv_font_montserrat_10, 0);

  swap_screen(scr, ScreenId::Settings);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Time Setter ──────────────────────
static uint8_t bp_percent = 0;
static lv_obj_t* bp_value_lbl = nullptr;
static lv_obj_t* bp_preview_fill = nullptr;

static void bp_refresh() {
  if (bp_value_lbl) {
    char text[8];
    snprintf(text, sizeof(text), "%u%%", (unsigned)bp_percent);
    lv_label_set_text(bp_value_lbl, text);
  }
  if (bp_preview_fill) {
    lv_obj_set_width(bp_preview_fill, (lv_coord_t)((120UL * bp_percent) / 100UL));
  }
  uint8_t duty = brightness_duty_from_percent(bp_percent);
  disp::set_backlight(duty);
  save_brightness_setting(duty);
}

static void bp_up() {
  if (bp_percent < 100) {
    bp_percent = (uint8_t)(((bp_percent + 5U) > 100U) ? 100U : (bp_percent + 5U));
    bp_refresh();
  }
}

static void bp_down() {
  if (bp_percent > 10) {
    bp_percent = (uint8_t)((bp_percent <= 10U) ? 10U : (bp_percent - 5U));
    bp_refresh();
  }
}

void show_brightness_picker() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Brightness", "ok", ts, true, [](lv_event_t*){ appst::nav_settings(); }, nullptr, &time_label);

  bp_percent = brightness_percent_from_duty(uiBrightnessDuty);
  if (bp_percent < 10) bp_percent = 10;

  lv_obj_t* card = ch::card(scr, 288, 180, C_CARD, false, C_CARD);
  lv_obj_set_pos(card, 16, 34);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(card, 14, 0);

  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 240, 70);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  auto make_btn = [&](const char* sym, void(*fn)()) {
    lv_obj_t* b = lv_obj_create(row);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 44, 44);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(b, lv_color_mix(C_TEXT, C_BG, 20), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(b, C_TEXT_FAINT, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, sym);
    lv_obj_center(l);
    add_clickable_nav(b, fn);
    return b;
  };
  make_btn(LV_SYMBOL_LEFT, bp_down);

  lv_obj_t* middle = lv_obj_create(row);
  lv_obj_remove_style_all(middle);
  lv_obj_set_size(middle, 132, 70);
  lv_obj_set_flex_flow(middle, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(middle, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(middle, 8, 0);

  bp_value_lbl = lv_label_create(middle);
  lv_label_set_text(bp_value_lbl, "0%");
  lv_obj_set_style_text_font(bp_value_lbl, &lv_font_montserrat_36, 0);

  lv_obj_t* bar = lv_obj_create(middle);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, 120, 12);
  lv_obj_set_style_radius(bar, 6, 0);
  lv_obj_set_style_bg_color(bar, C_BAR, 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);

  bp_preview_fill = lv_obj_create(bar);
  lv_obj_remove_style_all(bp_preview_fill);
  lv_obj_set_size(bp_preview_fill, 0, 12);
  lv_obj_set_style_radius(bp_preview_fill, 6, 0);
  lv_obj_set_style_bg_color(bp_preview_fill, C_ACCENT, 0);
  lv_obj_set_style_bg_opa(bp_preview_fill, LV_OPA_COVER, 0);

  make_btn(LV_SYMBOL_RIGHT, bp_up);

  bp_refresh();
  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK WHEN DONE", "");

  swap_screen(scr, ScreenId::BrightnessPicker);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

static lv_obj_t* dm_value_lbl = nullptr;
static lv_obj_t* dm_desc_lbl = nullptr;
static lv_obj_t* dm_pill_lbl = nullptr;

static void dm_refresh() {
  uint8_t idx = defaultModeIndex % 3;
  const CycleProfile* p = MODES[idx].p;
  char dur[24];
  duration_string(dur, sizeof(dur), cycle_total_s(*p));

  if (dm_value_lbl) lv_label_set_text(dm_value_lbl, p->name);
  if (dm_desc_lbl) lv_label_set_text(dm_desc_lbl, p->desc);
  if (dm_pill_lbl) lv_label_set_text(dm_pill_lbl, dur);
}

static void dm_prev() {
  uint8_t next = (defaultModeIndex == 0) ? 0 : (defaultModeIndex - 1);
  save_default_mode_setting(next);
  dm_refresh();
}

static void dm_next() {
  uint8_t next = (defaultModeIndex >= 2) ? 2 : (defaultModeIndex + 1);
  save_default_mode_setting(next);
  dm_refresh();
}

void show_default_mode_picker() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Default mode", "ok", ts, true, [](lv_event_t*){ appst::nav_settings(); }, nullptr, &time_label);

  lv_obj_t* card = ch::card(scr, 288, 180, C_CARD, false, C_CARD);
  lv_obj_set_pos(card, 16, 34);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(card, 14, 0);

  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 252, 96);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  auto make_btn = [&](const char* sym, void(*fn)()) {
    lv_obj_t* b = lv_obj_create(row);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 44, 44);
    lv_obj_set_style_radius(b, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(b, lv_color_mix(C_TEXT, C_BG, 20), 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(b, C_TEXT_FAINT, 0);
    lv_obj_set_style_border_width(b, 1, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, sym);
    lv_obj_center(l);
    add_clickable_nav(b, fn);
    return b;
  };
  make_btn(LV_SYMBOL_LEFT, dm_prev);

  lv_obj_t* middle = lv_obj_create(row);
  lv_obj_remove_style_all(middle);
  lv_obj_set_size(middle, 156, 96);
  lv_obj_set_flex_flow(middle, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(middle, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(middle, 8, 0);

  dm_value_lbl = lv_label_create(middle);
  lv_label_set_text(dm_value_lbl, "--");
  lv_obj_set_style_text_font(dm_value_lbl, &lv_font_montserrat_36, 0);

  dm_desc_lbl = lv_label_create(middle);
  lv_label_set_text(dm_desc_lbl, "");
  lv_obj_set_style_text_font(dm_desc_lbl, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_color(dm_desc_lbl, C_TEXT_DIM, 0);
  lv_label_set_long_mode(dm_desc_lbl, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(dm_desc_lbl, 156);
  lv_obj_set_style_text_align(dm_desc_lbl, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t* pill = ch::pill(middle, "", C_ACCENT, lv_color_mix(C_ACCENT, C_BG, 48));
  dm_pill_lbl = lv_obj_get_child(pill, 0);
  lv_obj_set_style_text_font(dm_pill_lbl, &lv_font_montserrat_14, 0);

  make_btn(LV_SYMBOL_RIGHT, dm_next);

  dm_refresh();
  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK WHEN DONE", "");

  swap_screen(scr, ScreenId::DefaultModePicker);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

static int ts_hour = 7, ts_min = 42; static bool ts_am = false;
static lv_obj_t* ts_hour_lbl = nullptr;
static lv_obj_t* ts_min_lbl  = nullptr;
static lv_obj_t* ts_ampm_am  = nullptr;
static lv_obj_t* ts_ampm_pm  = nullptr;

static void sync_time_setter_from_clock() {
  uint32_t total_minutes = clock_total_minutes_at(millis()) % (24UL * 60UL);
  uint32_t h24 = total_minutes / 60UL;
  ts_min = (int)(total_minutes % 60UL);
  ts_am = h24 < 12UL;
  uint32_t h12 = h24 % 12UL;
  if (h12 == 0UL) h12 = 12UL;
  ts_hour = (int)h12;
}

static void ts_refresh() {
  char h[4], m[4];
  snprintf(h, sizeof(h), "%02d", ts_hour);
  snprintf(m, sizeof(m), "%02d", ts_min);
  if (ts_hour_lbl) lv_label_set_text(ts_hour_lbl, h);
  if (ts_min_lbl)  lv_label_set_text(ts_min_lbl, m);
  if (ts_ampm_am) {
    lv_obj_set_style_bg_color(ts_ampm_am, ts_am ? C_ACCENT : C_CARD, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(ts_ampm_am, 0), ts_am ? lv_color_make(0,16,24) : C_TEXT_DIM, 0);
  }
  if (ts_ampm_pm) {
    lv_obj_set_style_bg_color(ts_ampm_pm, !ts_am ? C_ACCENT : C_CARD, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(ts_ampm_pm, 0), !ts_am ? lv_color_make(0,16,24) : C_TEXT_DIM, 0);
  }
  set_clock_12h(ts_hour, ts_min, ts_am);
}
static void ts_h_up()   { ts_hour = (ts_hour % 12) + 1; ts_refresh(); }
static void ts_h_dn()   { ts_hour = (ts_hour == 1) ? 12 : ts_hour - 1; ts_refresh(); }
static void ts_m_up()   { ts_min  = (ts_min + 1) % 60; ts_refresh(); }
static void ts_m_dn()   { ts_min  = (ts_min + 59) % 60; ts_refresh(); }
static void ts_am_set() { ts_am = true; ts_refresh(); }
static void ts_pm_set() { ts_am = false; ts_refresh(); }

void show_time_setter() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Set time", "ok", ts, true, [](lv_event_t*){ appst::nav_settings(); }, nullptr, &time_label);
  sync_time_setter_from_clock();

  lv_obj_t* row = lv_obj_create(scr);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 296, 180);
  lv_obj_set_pos(row, 12, 32);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, 10, 0);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  auto make_col = [&](const char* label, lv_obj_t** value_out, void(*up)(), void(*dn)()) {
    lv_obj_t* col = lv_obj_create(row);
    lv_obj_remove_style_all(col);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(col, 4, 0);
    lv_obj_set_size(col, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    auto chev = [&](const char* sym, void(*fn)()) {
      lv_obj_t* c = lv_obj_create(col);
      lv_obj_remove_style_all(c);
      lv_obj_set_size(c, 36, 30);
      lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
      lv_obj_set_style_bg_color(c, lv_color_mix(C_TEXT, C_BG, 20), 0);
      lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
      lv_obj_set_style_border_color(c, C_TEXT_FAINT, 0);
      lv_obj_set_style_border_width(c, 1, 0);
      lv_obj_t* l = lv_label_create(c);
      lv_label_set_text(l, sym);
      lv_obj_center(l);
      lv_obj_set_style_text_color(l, C_TEXT, 0);
      add_clickable_nav(c, fn);
      return c;
    };
    chev(LV_SYMBOL_UP, up);
    lv_obj_t* v = lv_obj_create(col);
    lv_obj_remove_style_all(v);
    lv_obj_set_size(v, 68, 48);
    lv_obj_set_style_radius(v, 8, 0);
    lv_obj_set_style_bg_color(v, C_CARD, 0);
    lv_obj_set_style_bg_opa(v, LV_OPA_COVER, 0);
    lv_obj_t* vl = lv_label_create(v);
    lv_label_set_text(vl, "--");
    lv_obj_set_style_text_font(vl, &lv_font_montserrat_28, 0);
    lv_obj_center(vl);
    *value_out = vl;
    chev(LV_SYMBOL_DOWN, dn);

    lv_obj_t* lb = lv_label_create(col);
    lv_label_set_text(lb, label);
    lv_obj_set_style_text_color(lb, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(lb, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_letter_space(lb, 1, 0);
  };

  make_col("HOUR", &ts_hour_lbl, ts_h_up, ts_h_dn);

  lv_obj_t* colon = lv_label_create(row);
  lv_label_set_text(colon, ":");
  lv_obj_set_style_text_font(colon, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_opa(colon, LV_OPA_60, 0);

  make_col("MIN",  &ts_min_lbl,  ts_m_up, ts_m_dn);

  // AM/PM column
  lv_obj_t* am = lv_obj_create(row);
  lv_obj_remove_style_all(am);
  lv_obj_set_flex_flow(am, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_gap(am, 4, 0);
  lv_obj_set_size(am, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

  auto make_ampm = [&](const char* txt, bool is_am) {
    lv_obj_t* b = lv_obj_create(am);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 44, 34);
    lv_obj_set_style_radius(b, 8, 0);
    lv_obj_set_style_bg_color(b, C_CARD, 0);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_center(l);
    lv_obj_set_style_text_color(l, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
    add_clickable_nav(b, is_am ? ts_am_set : ts_pm_set);
    return b;
  };
  ts_ampm_am = make_ampm("AM", true);
  ts_ampm_pm = make_ampm("PM", false);

  ts_refresh();
  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK WHEN DONE", "");

  swap_screen(scr, ScreenId::TimeSetter);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Maintenance ──────────────────────
void show_maintenance() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Maintenance", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); }, nullptr, &time_label);

  struct Row { const char* label; const char* value; bool ok; };
  Row rows[] = {
    {"Filter life",    "72 hrs left", true},
    {"Fan self-test",  "Run "  LV_SYMBOL_PLAY, false},
    {"Firmware",       "v1.3.2", false},
    {"Factory reset",  "Hold 5s", false},
  };

  lv_obj_t* list = lv_obj_create(scr);
  lv_obj_remove_style_all(list);
  lv_obj_set_size(list, 296, 180);
  lv_obj_set_pos(list, 12, 34);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_gap(list, 6, 0);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);

  for (size_t i = 0; i < sizeof(rows)/sizeof(rows[0]); ++i) {
    lv_obj_t* row = lv_obj_create(list);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 38);
    lv_obj_set_style_bg_color(row, C_CARD, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(row, 8, 0);
    lv_obj_set_style_pad_hor(row, 12, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t* l = lv_label_create(row);
    lv_label_set_text(l, rows[i].label);

    lv_obj_t* v = lv_label_create(row);
    lv_label_set_text(v, rows[i].value);
    lv_obj_set_style_text_color(v, rows[i].ok ? C_SUCCESS : C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(v, &lv_font_montserrat_12, 0);
  }
  swap_screen(scr, ScreenId::Maintenance);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Wi-Fi settings / provisioning ──────────────────────
namespace {

void wifi_back_to_settings() { appst::nav_settings(); }

void wifi_forget_and_setup() {
  zeus::net::forget_credentials();
  appst::nav_wifi_provision();
}

void wifi_start_setup() { appst::nav_wifi_provision(); }

void wifi_cancel_provisioning() {
  zeus::net::cancel_provisioning();
  appst::nav_wifi_settings();
}

lv_obj_t* wifi_info_row(lv_obj_t* parent, const char* label, const char* value) {
  lv_obj_t* row = lv_obj_create(parent);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, LV_PCT(100), 38);
  lv_obj_set_style_bg_color(row, C_CARD, 0);
  lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(row, 8, 0);
  lv_obj_set_style_pad_hor(row, 12, 0);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t* l = lv_label_create(row);
  lv_label_set_text(l, label);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);

  lv_obj_t* v = lv_label_create(row);
  lv_label_set_text(v, value);
  lv_obj_set_style_text_color(v, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(v, &lv_font_montserrat_12, 0);
  return row;
}

lv_obj_t* wifi_action_btn(lv_obj_t* parent, const char* label, lv_color_t bg,
                          lv_color_t fg, void(*on_click)()) {
  lv_obj_t* b = lv_obj_create(parent);
  lv_obj_remove_style_all(b);
  lv_obj_set_size(b, 124, 38);
  lv_obj_set_style_radius(b, 8, 0);
  lv_obj_set_style_bg_color(b, bg, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(b, C_TEXT_FAINT, 0);
  lv_obj_set_style_border_width(b, 1, 0);

  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, label);
  lv_obj_set_style_text_color(l, fg, 0);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
  lv_obj_center(l);
  add_clickable_nav(b, on_click);
  return b;
}

} // namespace

void show_wifi_settings() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Wi-Fi", "ok", ts, true,
                 [](lv_event_t*){ wifi_back_to_settings(); }, nullptr, &time_label);

  bool provisioned = has_saved_wifi();

  lv_obj_t* card = ch::card(scr, 296, 184, C_CARD, false, C_CARD);
  lv_obj_set_pos(card, 12, 32);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(card, 12, 0);
  lv_obj_set_style_pad_gap(card, 8, 0);

  if (provisioned) {
    char ssid[40]; format_wifi_ssid(ssid, sizeof(ssid));
    char phone[40]; format_phone_masked(phone, sizeof(phone));

    const char* status = zeus::net::is_sta_connected() ? "Connected" : "Saved";
    lv_obj_t* head = lv_label_create(card);
    lv_label_set_text(head, status);
    lv_obj_set_style_text_color(head, zeus::net::is_sta_connected() ? C_SUCCESS : C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(head, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_letter_space(head, 2, 0);

    wifi_info_row(card, "Network", ssid);
    wifi_info_row(card, "Phone",   phone);

    lv_obj_t* row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 44);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    wifi_action_btn(row, "Forget",   C_CARD, C_DANGER, wifi_forget_and_setup);
    wifi_action_btn(row, "Set up",   lv_color_mix(C_ACCENT, C_BG, 80),
                                     lv_color_make(0,16,24), wifi_start_setup);
  } else {
    lv_obj_t* head = lv_label_create(card);
    lv_label_set_text(head, "No network saved.");
    lv_obj_set_style_text_color(head, C_TEXT, 0);
    lv_obj_set_style_text_font(head, &lv_font_montserrat_16, 0);

    lv_obj_t* body = lv_label_create(card);
    lv_label_set_text(body,
      "Set up Wi-Fi to receive a text when a Zeus cycle finishes.");
    lv_obj_set_style_text_color(body, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_12, 0);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(body, 270);

    lv_obj_t* row = lv_obj_create(card);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, LV_PCT(100), 44);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    wifi_action_btn(row, "Set up Wi-Fi",
                    lv_color_mix(C_ACCENT, C_BG, 80),
                    lv_color_make(0,16,24), wifi_start_setup);
  }

  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK", "");
  swap_screen(scr, ScreenId::WifiSettings);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

void show_wifi_provision() {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Wi-Fi setup", "warn", ts, true,
                 [](lv_event_t*){ wifi_cancel_provisioning(); }, nullptr, &time_label);

  lv_obj_t* row = lv_obj_create(scr);
  lv_obj_remove_style_all(row);
  lv_obj_set_size(row, 308, 184);
  lv_obj_set_pos(row, 6, 30);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

  // QR code on a white quiet-zone — phones scan more reliably with a margin.
  constexpr lv_coord_t QR_SIZE = 132;
  lv_obj_t* qr_wrap = lv_obj_create(row);
  lv_obj_remove_style_all(qr_wrap);
  lv_obj_set_size(qr_wrap, QR_SIZE + 12, QR_SIZE + 12);
  lv_obj_set_style_bg_color(qr_wrap, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(qr_wrap, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(qr_wrap, 6, 0);
  lv_obj_set_style_pad_all(qr_wrap, 6, 0);
  lv_obj_clear_flag(qr_wrap, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* qr = lv_qrcode_create(qr_wrap, QR_SIZE, lv_color_black(), lv_color_white());
  const char* payload = zeus::net::softap_qr_payload();
  lv_qrcode_update(qr, payload, strlen(payload));
  lv_obj_align(qr, LV_ALIGN_CENTER, 0, 0);

  // Right column: SSID + open-network indicator + hint.
  lv_obj_t* col = lv_obj_create(row);
  lv_obj_remove_style_all(col);
  lv_obj_set_size(col, 144, 170);
  lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  lv_obj_set_style_pad_gap(col, 6, 0);
  lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t* tag = lv_label_create(col);
  lv_label_set_text(tag, "SCAN OR JOIN");
  lv_obj_set_style_text_color(tag, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(tag, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_letter_space(tag, 3, 0);

  lv_obj_t* ssid_lbl = lv_label_create(col);
  lv_label_set_text(ssid_lbl, SOFTAP_SSID);
  lv_obj_set_style_text_color(ssid_lbl, C_TEXT, 0);
  lv_obj_set_style_text_font(ssid_lbl, &lv_font_montserrat_18, 0);

  lv_obj_t* open_pill = ch::pill(col, "OPEN \xC2\xB7 NO PASSWORD", C_ACCENT,
                                 lv_color_mix(C_ACCENT, C_BG, 48));
  lv_obj_set_style_text_font(lv_obj_get_child(open_pill, 0), &lv_font_montserrat_10, 0);

  lv_obj_t* hint = lv_label_create(col);
  lv_label_set_text(hint, "Setup page opens automatically once joined.");
  lv_obj_set_style_text_color(hint, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_10, 0);
  lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(hint, 144);

  ch::hint_bar(scr, LV_SYMBOL_LEFT "  CANCEL", "");
  swap_screen(scr, ScreenId::WifiProvision);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

void show_wifi_result(bool success) {
  lv_obj_t* scr = ch::make_screen();
  lv_obj_t* time_label = nullptr;
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, success ? "Connected" : "Setup failed",
                 success ? "ok" : "err", ts, true,
                 [](lv_event_t*){ appst::nav_wifi_settings(); }, nullptr, &time_label);

  lv_obj_t* card = ch::card(scr, 296, 184, C_CARD, false, C_CARD);
  lv_obj_set_pos(card, 12, 32);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_all(card, 14, 0);
  lv_obj_set_style_pad_gap(card, 12, 0);

  lv_obj_t* icon = lv_label_create(card);
  lv_label_set_text(icon, success ? LV_SYMBOL_OK : LV_SYMBOL_WARNING);
  lv_obj_set_style_text_color(icon, success ? C_SUCCESS : C_DANGER, 0);
  lv_obj_set_style_text_font(icon, &lv_font_montserrat_36, 0);

  lv_obj_t* title = lv_label_create(card);
  if (success) {
    char ssid[40]; format_wifi_ssid(ssid, sizeof(ssid));
    lv_label_set_text_fmt(title, "Connected to %s", ssid);
  } else {
    const char* err = zeus::net::last_error();
    lv_label_set_text(title, (err && *err) ? err : "Couldn't connect.");
  }
  lv_obj_set_style_text_color(title, C_TEXT, 0);
  lv_obj_set_style_text_font(title, &lv_font_montserrat_14, 0);
  lv_label_set_long_mode(title, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(title, 264);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t* hint = lv_label_create(card);
  lv_label_set_text(hint, success ? "You're all set."
                                  : "Try again from settings.");
  lv_obj_set_style_text_color(hint, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);

  ch::hint_bar(scr, LV_SYMBOL_LEFT "  BACK", "");
  swap_screen(scr, ScreenId::WifiResult);
  S.time_label = time_label;
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Live tick ──────────────────────
void tick_active_screen() {
  uint32_t minute_marker = clock_total_minutes_at(millis()) % (24UL * 60UL);
  if (minute_marker != S.time_marker) {
    S.time_marker = minute_marker;
    save_clock_setting(minute_marker);
    if (S.time_label) {
      char ts[12];
      current_time_string(ts, sizeof(ts));
      lv_label_set_text(S.time_label, ts);
    }
  }

  if (S.id == ScreenId::InCycle) {
    auto st = cycle::status();
    if (!S.cycle_ring) return;
    float p = 0.0f;
    if (st.total_duration_s > 0)
      p = (float)st.total_elapsed_s / (float)st.total_duration_s;
    if (p < 0) p = 0; if (p > 1) p = 1;
    ch::set_ring_progress(S.cycle_ring, p);

    uint32_t rem = cycle::total_remaining_s();
    char tbuf[10];
    uint32_t rounded_minutes = (rem + 30U) / 60U;
    snprintf(tbuf, sizeof(tbuf), "%u:%02u",
             (unsigned)(rounded_minutes / 60U),
             (unsigned)(rounded_minutes % 60U));
    if (S.cycle_time) lv_label_set_text(S.cycle_time, tbuf);

    // ETA
    char eta_time[12];
    eta_time_string(eta_time, sizeof(eta_time), rem);
    char e[20];
    snprintf(e, sizeof(e), "ETA %s", eta_time);
    if (S.cycle_eta) lv_label_set_text(S.cycle_eta, e);
    if (S.cycle_phase) lv_label_set_text(S.cycle_phase, phase_name(st.phase));
    uint8_t idx = phase_index(st.phase);
    if (S.cycle_dots && idx != S.cycle_phase_idx) {
      lv_obj_del(S.cycle_dots);
      lv_obj_t* parent = lv_obj_get_parent(S.cycle_phase);
      S.cycle_dots = ch::phase_dots(parent, 4, idx);
      lv_obj_align(S.cycle_dots, LV_ALIGN_BOTTOM_RIGHT, -14, -10);
      S.cycle_phase_idx = idx;
    }
  }
  else if (S.id == ScreenId::AbortCountdown) {
    if (!S.abort_ring) return;
    uint32_t rem = cycle::phase_remaining_s();
    if (rem > ABORT_PURGE_S) rem = ABORT_PURGE_S;
    float p = 1.0f - (float)rem / (float)ABORT_PURGE_S;
    ch::set_ring_progress(S.abort_ring, p);
    char tbuf[10];
    snprintf(tbuf, sizeof(tbuf), "%u:%02u", (unsigned)(rem/60), (unsigned)(rem%60));
    if (S.abort_time) lv_label_set_text(S.abort_time, tbuf);
  }
}

} // namespace zeus::ui
