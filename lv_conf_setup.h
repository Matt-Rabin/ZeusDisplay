// Include this BEFORE <lvgl.h> in every file.
// LV_CONF_INCLUDE_SIMPLE tells LVGL to search the build include path for lv_conf.h
// rather than using the default relative ../../lv_conf.h path.
// lv_conf.h lives in the sketch root, which Arduino IDE puts on the include path.
#pragma once
#define LV_CONF_INCLUDE_SIMPLE
