#include "screens.h"
#include "chrome.h"
#include "theme.h"
#include "../hardware/button_led.h"
#include "../state/app_state.h"
#include "../state/cycle.h"
#include <time.h>
#include <stdio.h>
#include <math.h>

namespace zeus::ui {

using namespace zeus::ui::theme;
namespace ch   = zeus::ui::chrome;
namespace btn  = zeus::hw::button_led;
namespace appst= zeus::state;

// ────────────────────── module-local state ──────────────────────
struct ScreenState {
  lv_obj_t* cur       = nullptr;
  ScreenId  id        = ScreenId::Boot;

  // Dynamic pointers that live updates need to find.
  lv_obj_t* time_label    = nullptr;
  lv_obj_t* cycle_ring    = nullptr;
  lv_obj_t* cycle_time    = nullptr;
  lv_obj_t* cycle_eta     = nullptr;
  lv_obj_t* cycle_phase   = nullptr;
  lv_obj_t* cycle_dots    = nullptr;
  lv_obj_t* abort_ring    = nullptr;
  lv_obj_t* abort_time    = nullptr;
  lv_obj_t* hold_bar      = nullptr;
  lv_obj_t* hold_ring     = nullptr;
  lv_obj_t* hold_sec_lbl  = nullptr;

  // Carousel page dots for mode select.
  lv_obj_t* mode_card_host = nullptr;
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
  S.cycle_phase = S.cycle_dots = S.abort_ring = S.abort_time = nullptr;
  S.hold_bar = S.hold_ring = S.hold_sec_lbl = nullptr;
  S.mode_card_host = nullptr;
  S.mode_page_dots[0] = S.mode_page_dots[1] = S.mode_page_dots[2] = nullptr;
  lv_scr_load(next);
  if (old) lv_obj_del(old);
}

static void current_time_string(char* out, size_t n) {
  time_t tt = time(nullptr);
  struct tm lt;
  if (tt < 1700000000 || !localtime_r(&tt, &lt)) {
    snprintf(out, n, "7:42 PM");
    return;
  }
  int h = lt.tm_hour;
  int m = lt.tm_min;
  const char* ampm = (h < 12) ? "AM" : "PM";
  int h12 = h % 12; if (h12 == 0) h12 = 12;
  snprintf(out, n, "%d:%02d %s", h12, m, ampm);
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

// ────────────────────── Boot ──────────────────────
void show_boot() {
  lv_obj_t* scr = ch::make_screen();

  lv_obj_t* logo = lv_label_create(scr);
  lv_label_set_text(logo, "ZEUS");
  lv_obj_set_style_text_font(logo, &lv_font_montserrat_36, 0);
  lv_obj_set_style_text_color(logo, C_ACCENT, 0);
  lv_obj_set_style_text_letter_space(logo, 2, 0);
  lv_obj_align(logo, LV_ALIGN_CENTER, 0, -8);

  lv_obj_t* sub = lv_label_create(scr);
  lv_label_set_text(sub, "O Z O N E   C L E A N E R");
  lv_obj_set_style_text_font(sub, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(sub, C_TEXT_FAINT, 0);
  lv_obj_set_style_text_letter_space(sub, 2, 0);
  lv_obj_align(sub, LV_ALIGN_CENTER, 0, 28);

  swap_screen(scr, ScreenId::Boot);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Main Menu ──────────────────────
static void nav_menu()        { appst::nav_menu(); }
static void nav_mode_select() { appst::nav_mode_select(); }
static void nav_info()        { appst::nav_info_hub(); }
static void nav_maint()       { appst::nav_maintenance(); }
static void nav_settings()    { appst::nav_settings(); }

static lv_obj_t* make_tile(lv_obj_t* parent, const char* label, const char* symbol,
                           bool primary, void(*on_click)()) {
  lv_obj_t* tile = lv_obj_create(parent);
  lv_obj_remove_style_all(tile);
  lv_obj_set_style_radius(tile, 10, 0);
  lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, 0);
  if (primary) {
    lv_obj_set_style_bg_color(tile, C_ACCENT, 0);
    lv_obj_set_style_bg_grad_color(tile, lv_color_mix(C_ACCENT, C_BG, 120), 0);
    lv_obj_set_style_bg_grad_dir(tile, LV_GRAD_DIR_VER, 0);
  } else {
    lv_obj_set_style_bg_color(tile, C_CARD, 0);
  }
  lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(tile, 6, 0);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
  add_clickable_nav(tile, on_click);

  if (primary) {
    lv_obj_t* wordmark = lv_label_create(tile);
    lv_label_set_text(wordmark, "ZEUS");
    lv_obj_set_style_text_font(wordmark, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(wordmark, lv_color_make(0x00,0x10,0x18), 0);
    lv_obj_set_style_text_letter_space(wordmark, 1, 0);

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

  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Ready", "ok", ts);

  // 2x2 grid container
  lv_obj_t* grid = lv_obj_create(scr);
  lv_obj_remove_style_all(grid);
  lv_obj_set_size(grid, 300, 206);
  lv_obj_set_pos(grid, 10, 32);
  lv_obj_clear_flag(grid, LV_OBJ_FLAG_SCROLLABLE);

  static lv_coord_t col_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static lv_coord_t row_dsc[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(grid, col_dsc, row_dsc);
  lv_obj_set_style_pad_row(grid, 6, 0);
  lv_obj_set_style_pad_column(grid, 6, 0);
  lv_obj_set_layout(grid, LV_LAYOUT_GRID);

  lv_obj_t* t;
  t = make_tile(grid, "Clean",       LV_SYMBOL_POWER, true,  nav_mode_select);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 0, 1, LV_GRID_ALIGN_STRETCH, 0, 1);
  t = make_tile(grid, "Info",        LV_SYMBOL_KEYBOARD, false, nav_info);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 0, 1);
  t = make_tile(grid, "Maintenance", LV_SYMBOL_SETTINGS, false, nav_maint);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 0, 1, LV_GRID_ALIGN_STRETCH, 1, 1);
  t = make_tile(grid, "Settings",    LV_SYMBOL_LIST, false, nav_settings);
  lv_obj_set_grid_cell(t, LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 1, 1);

  swap_screen(scr, ScreenId::Menu);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Mode Selector ──────────────────────
static void build_mode_card(lv_obj_t* host, const ModeMeta& meta) {
  lv_obj_clean(host);
  lv_obj_t* c = ch::card(host, 218, 158, C_PANEL, true, C_TEXT);
  lv_obj_center(c);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(c, 4, 0);

  lv_obj_t* kicker = lv_label_create(c);
  lv_label_set_text(kicker, "CLEANING MODE");
  lv_obj_set_style_text_font(kicker, &lv_font_montserrat_10, 0);
  lv_obj_set_style_text_color(kicker, C_TEXT_DIM, 0);
  lv_obj_set_style_text_letter_space(kicker, 2, 0);

  lv_obj_t* name = lv_label_create(c);
  lv_label_set_text(name, meta.p->name);
  lv_obj_set_style_text_font(name, &lv_font_montserrat_28, 0);
  lv_obj_set_style_text_color(name, C_TEXT, 0);

  lv_obj_t* desc = lv_label_create(c);
  lv_label_set_text(desc, meta.p->desc);
  lv_obj_set_style_text_font(desc, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(desc, C_TEXT_DIM, 0);
  lv_label_set_long_mode(desc, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(desc, 180);
  lv_obj_set_style_text_align(desc, LV_TEXT_ALIGN_CENTER, 0);

  char dur[32]; duration_string(dur, sizeof(dur), cycle_total_s(*meta.p));
  ch::pill(c, dur, meta.accent, lv_color_mix(meta.accent, C_BG, 48));
}

static void nav_mode_prev() {
  S.mode_idx = (S.mode_idx + 2) % 3;
  if (S.mode_card_host) build_mode_card(S.mode_card_host, MODES[S.mode_idx]);
  for (int i=0; i<3; ++i) {
    if (!S.mode_page_dots[i]) continue;
    lv_obj_set_style_bg_color(S.mode_page_dots[i],
      i == S.mode_idx ? C_ACCENT : C_TEXT_FAINT, 0);
    lv_obj_set_width(S.mode_page_dots[i], i == S.mode_idx ? 14 : 5);
  }
}
static void nav_mode_next() {
  S.mode_idx = (S.mode_idx + 1) % 3;
  if (S.mode_card_host) build_mode_card(S.mode_card_host, MODES[S.mode_idx]);
  for (int i=0; i<3; ++i) {
    if (!S.mode_page_dots[i]) continue;
    lv_obj_set_style_bg_color(S.mode_page_dots[i],
      i == S.mode_idx ? C_ACCENT : C_TEXT_FAINT, 0);
    lv_obj_set_width(S.mode_page_dots[i], i == S.mode_idx ? 14 : 5);
  }
}

void show_mode_select(uint8_t index) {
  S.mode_idx = index % 3;
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Ready", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); });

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
  S.mode_card_host = host;
  build_mode_card(host, MODES[S.mode_idx]);

  // Chevrons
  auto make_chev = [&](int x, const char* sym, void(*fn)()) {
    lv_obj_t* c = lv_obj_create(scr);
    lv_obj_remove_style_all(c);
    lv_obj_set_size(c, 36, 36);
    lv_obj_set_pos(c, x, 37 + 58);
    lv_obj_set_style_radius(c, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(c, lv_color_mix(C_TEXT, C_BG, 20), 0);
    lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c, C_TEXT_FAINT, 0);
    lv_obj_set_style_border_width(c, 1, 0);
    lv_obj_t* l = lv_label_create(c);
    lv_label_set_text(l, sym);
    lv_obj_center(l);
    lv_obj_set_style_text_color(l, C_TEXT, 0);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_16, 0);
    add_clickable_nav(c, fn);
    return c;
  };
  make_chev(10, LV_SYMBOL_LEFT,  nav_mode_prev);
  make_chev(320 - 46, LV_SYMBOL_RIGHT, nav_mode_next);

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
    S.mode_page_dots[i] = d;
  }
  lv_obj_align(dots, LV_ALIGN_BOTTOM_MID, 0, -30);

  // Bottom hint bar (tap-and-hold the button IRL to start; also touch-hold here for demo)
  ch::hint_bar(scr, "PRESS AND HOLD BUTTON TO START", "accent");

  swap_screen(scr, ScreenId::ModeSelect);
  btn::set_mode(btn::Mode::PulseSin);          // sinusoidal pulse per spec
}

// ────────────────────── Hold to Start ──────────────────────
void show_hold() {
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Starting...", "ok", ts);

  lv_obj_t* panel = ch::card(scr, 288, 170, C_PANEL, false, C_PANEL);
  lv_obj_set_pos(panel, 16, 34);
  lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(panel, 6, 0);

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
  S.hold_bar     = bar;
  S.hold_ring    = arc;
  S.hold_sec_lbl = seclbl;

  swap_screen(scr, ScreenId::Hold);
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
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Locked", "warn", ts);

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
  add_clickable_nav(cardo, [](){ appst::nav_abort_confirm(); });

  S.cycle_ring  = arc;
  S.cycle_time  = t;
  S.cycle_eta   = eta;
  S.cycle_phase = phase_lbl;
  S.cycle_dots  = dots;

  swap_screen(scr, ScreenId::InCycle);
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Complete ──────────────────────
void show_complete() {
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Done", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); });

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
  make_btn("Abort",        C_DANGER, C_TEXT, [](){ appst::nav_abort_countdown(); });

  swap_screen(scr, ScreenId::AbortConfirm);
  // LED stays steady during confirm (still in cycle)
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Abort Countdown ──────────────────────
void show_abort_countdown() {
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Aborting", "err", ts);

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
  S.abort_ring = arc;
  S.abort_time = big;

  swap_screen(scr, ScreenId::AbortCountdown);
  btn::set_mode(btn::Mode::Steady);
}

// ────────────────────── Error screen ──────────────────────
void show_error(ErrorKind kind) {
  S.err_kind = kind;
  lv_obj_t* scr = ch::make_screen();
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
  ch::status_bar(scr, warn ? "Warning" : "Error", tone_dot, ts);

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
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Info", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); });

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
    if (i == 0) {
      lv_obj_set_style_border_color(row, C_ACCENT, 0);
      lv_obj_set_style_border_width(row, 1, 0);
      lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
    }
    add_clickable_nav(row, rows[i].fn);

    lv_obj_t* left = lv_obj_create(row);
    lv_obj_remove_style_all(left);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(left, 10, 0);
    lv_obj_set_size(left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    lv_obj_t* ic = lv_label_create(left);
    lv_label_set_text(ic, rows[i].symbol);
    lv_color_t ic_color = (i == 3) ? C_ACCENT_WARM : C_ACCENT;
    lv_obj_set_style_text_color(ic, ic_color, 0);
    lv_obj_set_style_text_font(ic, &lv_font_montserrat_14, 0);

    lv_obj_t* lbl = lv_label_create(left);
    lv_label_set_text(lbl, rows[i].label);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);

    lv_obj_t* right = lv_label_create(row);
    lv_label_set_text_fmt(right, "%s  " LV_SYMBOL_RIGHT, rows[i].hint);
    lv_obj_set_style_text_color(right, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(right, &lv_font_montserrat_12, 0);
  }

  swap_screen(scr, ScreenId::InfoHub);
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
  ch::status_bar(scr, title, "ok", ts, true, [](lv_event_t*){ appst::nav_info_hub(); });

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
  ch::status_bar(scr, title, "ok", ts, true, [](lv_event_t*){ appst::nav_info_hub(); });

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

static const SettingRow SETTINGS[] = {
  {"Time",          "7:42 PM",  LV_SYMBOL_KEYBOARD, open_time_setter},
  {"Wi-Fi",         "home-2.4g",LV_SYMBOL_WIFI,     nullptr},
  {"Brightness",    "75%",      LV_SYMBOL_BELL,     nullptr},
  {"Language",      "English",  LV_SYMBOL_COPY,     nullptr},
  {"Default mode",  "Standard", LV_SYMBOL_OK,       nullptr},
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
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Settings", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); });

  uint8_t pages = (SETTINGS_TOTAL + SETTINGS_PER_PAGE - 1) / SETTINGS_PER_PAGE;
  if (S.settings_page >= pages) S.settings_page = 0;
  uint8_t start = S.settings_page * SETTINGS_PER_PAGE;

  lv_obj_t* list = lv_obj_create(scr);
  lv_obj_remove_style_all(list);
  lv_obj_set_size(list, 264, 190);
  lv_obj_set_pos(list, 8, 30);
  lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(list, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_STRETCH, LV_FLEX_ALIGN_STRETCH);
  lv_obj_set_style_pad_gap(list, 6, 0);
  lv_obj_clear_flag(list, LV_OBJ_FLAG_SCROLLABLE);

  for (uint8_t i = 0; i < SETTINGS_PER_PAGE; ++i) {
    uint8_t idx = start + i;
    if (idx >= SETTINGS_TOTAL) break;
    const SettingRow& r = SETTINGS[idx];
    lv_obj_t* row = lv_obj_create(list);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, 260, 44);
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
    lv_label_set_text_fmt(vv, "%s  " LV_SYMBOL_RIGHT, r.value);
    lv_obj_set_style_text_color(vv, C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(vv, &lv_font_montserrat_12, 0);
  }

  // Right-side pagination column
  auto make_scrlbtn = [&](int y, bool up, void(*fn)(), bool disabled) {
    lv_obj_t* b = lv_obj_create(scr);
    lv_obj_remove_style_all(b);
    lv_obj_set_size(b, 34, 64);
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
  make_scrlbtn(38,  true,  settings_page_prev, S.settings_page == 0);
  make_scrlbtn(138, false, settings_page_next, S.settings_page + 1 >= pages);

  char pg[8]; snprintf(pg, sizeof(pg), "%u/%u", S.settings_page + 1, pages);
  lv_obj_t* pgl = lv_label_create(scr);
  lv_label_set_text(pgl, pg);
  lv_obj_set_pos(pgl, 290, 110);
  lv_obj_set_style_text_color(pgl, C_TEXT_DIM, 0);
  lv_obj_set_style_text_font(pgl, &lv_font_montserrat_10, 0);

  swap_screen(scr, ScreenId::Settings);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Time Setter ──────────────────────
static int ts_hour = 7, ts_min = 42; static bool ts_am = false;
static lv_obj_t* ts_hour_lbl = nullptr;
static lv_obj_t* ts_min_lbl  = nullptr;
static lv_obj_t* ts_ampm_am  = nullptr;
static lv_obj_t* ts_ampm_pm  = nullptr;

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
}
static void ts_h_up()   { ts_hour = (ts_hour % 12) + 1; ts_refresh(); }
static void ts_h_dn()   { ts_hour = (ts_hour == 1) ? 12 : ts_hour - 1; ts_refresh(); }
static void ts_m_up()   { ts_min  = (ts_min + 1) % 60; ts_refresh(); }
static void ts_m_dn()   { ts_min  = (ts_min + 59) % 60; ts_refresh(); }
static void ts_am_set() { ts_am = true; ts_refresh(); }
static void ts_pm_set() { ts_am = false; ts_refresh(); }

void show_time_setter() {
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Set time", "ok", ts, true, [](lv_event_t*){ appst::nav_settings(); });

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
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Maintenance ──────────────────────
void show_maintenance() {
  lv_obj_t* scr = ch::make_screen();
  char ts[12]; current_time_string(ts, sizeof(ts));
  ch::status_bar(scr, "Maintenance", "ok", ts, true, [](lv_event_t*){ appst::nav_menu(); });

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
    if (i == 0) {
      lv_obj_set_style_border_color(row, C_ACCENT, 0);
      lv_obj_set_style_border_width(row, 1, 0);
      lv_obj_set_style_border_opa(row, LV_OPA_COVER, 0);
    }

    lv_obj_t* l = lv_label_create(row);
    lv_label_set_text(l, rows[i].label);

    lv_obj_t* v = lv_label_create(row);
    lv_label_set_text(v, rows[i].value);
    lv_obj_set_style_text_color(v, rows[i].ok ? C_SUCCESS : C_TEXT_DIM, 0);
    lv_obj_set_style_text_font(v, &lv_font_montserrat_12, 0);
  }
  swap_screen(scr, ScreenId::Maintenance);
  btn::set_mode(btn::Mode::Off);
}

// ────────────────────── Live tick ──────────────────────
void tick_active_screen() {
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
    snprintf(tbuf, sizeof(tbuf), "%u:%02u", (unsigned)(rem/60), (unsigned)(rem%60));
    if (S.cycle_time) lv_label_set_text(S.cycle_time, tbuf);

    // ETA
    time_t tt = time(nullptr);
    tt += rem;
    struct tm lt;
    if (tt > 1700000000 && localtime_r(&tt, &lt)) {
      int h = lt.tm_hour; int m = lt.tm_min;
      const char* ampm = (h < 12) ? "AM" : "PM";
      int h12 = h % 12; if (h12 == 0) h12 = 12;
      char e[16]; snprintf(e, sizeof(e), "ETA %d:%02d %s", h12, m, ampm);
      if (S.cycle_eta) lv_label_set_text(S.cycle_eta, e);
    }
    if (S.cycle_phase) lv_label_set_text(S.cycle_phase, phase_name(st.phase));
    if (S.cycle_dots) {
      lv_obj_del(S.cycle_dots);
      lv_obj_t* parent = lv_obj_get_parent(S.cycle_phase);
      S.cycle_dots = ch::phase_dots(parent, 4, phase_index(st.phase));
      lv_obj_align(S.cycle_dots, LV_ALIGN_BOTTOM_RIGHT, -14, -10);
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
