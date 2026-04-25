// TFT_eSPI configuration for StinkBoxController v1.3
// ILI9341V 240x320 (used in landscape 320x240), SPI, with FT6336G touch on I2C.
// This file is force-included by platformio.ini build_flags.

#pragma once

#define USER_SETUP_INFO "Zeus StinkBoxController v1.3"

#define ILI9341_DRIVER

// Display is 240x320 native portrait; rotation=1 makes it 320x240 landscape.
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// --- SPI pins (per carrier board pinout) ---
#define TFT_MISO -1
#define TFT_MOSI 2
#define TFT_SCLK 42
#define TFT_CS    4
#define TFT_DC    1
#define TFT_RST   5
#define TFT_BL   41          // PWM-able backlight

#define TFT_BACKLIGHT_ON HIGH

// Fonts we bundle (keep minimal to save flash).
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT

#define SPI_FREQUENCY        40000000
#define SPI_READ_FREQUENCY   20000000
#define SPI_TOUCH_FREQUENCY   2500000

#define USE_FSPI_PORT
