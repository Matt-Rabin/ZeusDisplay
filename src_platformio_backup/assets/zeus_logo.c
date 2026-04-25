// Placeholder LVGL image descriptor.
// Generate the real one via https://lvgl.io/tools/imageconverter
//   Color format: CF_TRUE_COLOR (RGB565 swap)
//   Output: C array
// Then drop the generated file here and replace the data below.
//
// To use the image, include screens.cpp / wherever, and call:
//   extern const lv_img_dsc_t zeus_logo;
//   lv_obj_t* img = lv_img_create(parent);
//   lv_img_set_src(img, &zeus_logo);

#include <lvgl.h>

// 2x2 solid accent (RGB565 0x6C9D = approx #6BC8E9 swapped) — just so linking succeeds.
static const uint8_t zeus_logo_map[] = {
  0x9D, 0x6C,  0x9D, 0x6C,
  0x9D, 0x6C,  0x9D, 0x6C,
};

const lv_img_dsc_t zeus_logo = {
  { /* header */
    LV_IMG_CF_TRUE_COLOR, /* cf */
    0,                    /* always_zero */
    0,                    /* reserved */
    2,                    /* w */
    2,                    /* h */
  },
  sizeof(zeus_logo_map),  /* data_size */
  zeus_logo_map,          /* data */
};
