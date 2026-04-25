// TFT_eSPI configuration for StinkBoxController v1.3.
// Include this BEFORE <TFT_eSPI.h> to bypass the library's User_Setup.h lookup.
#pragma once

#define USER_SETUP_LOADED
#define USER_SETUP_INFO "Zeus StinkBoxController v1.3"

#define ILI9341_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MISO -1
#define TFT_MOSI  2
#define TFT_SCLK 42
#define TFT_CS    4
#define TFT_DC    1
#define TFT_RST   5
#define TFT_BL   41

#define TFT_BACKLIGHT_ON HIGH

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define SMOOTH_FONT

#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000

#define USE_FSPI_PORT
