# ZüS Carrier Board — Design Reference v2
**Project:** ZüS Ozone Sports Gear Cleaner  
**Board:** StinkBoxController v1.3  
**MCU:** ESP32-S3-WROOM-1 N16R8 (Hosyond dev board)  
**Board Size:** 91.5mm x 66.0mm  

---

## GPIO Assignment

### Left Header (top to bottom, USB end at bottom)

| Header Pin | GPIO | Function | Signal/Net |
|---|---|---|---|
| 1 | 3V3 | — | Unused |
| 2 | 3V3 | Display VCC, CTP_RST | Power rail |
| 3 | RST | — | Unused |
| 4 | 4 | LCD_CS | Net-(J8-LCD_CS) |
| 5 | 5 | LCD_RST | Net-(J8-LCD_RST) |
| 6 | 6 | LED strips MOSFET gate | Net-(Q2-G) |
| 7 | 7 | Button input | Net-(J1-NO) |
| 8 | 15 | Button LED MOSFET gate | Net-(Q7-G) |
| 9 | 16 | — | Unused |
| 10 | 17 | — | Unused |
| 11 | 18 | — | Unused |
| 12 | 8 | — | Unused |
| 13 | 3 | — | Unused |
| 14 | 46 | — | Unused |
| 15 | 9 | — | Unused |
| 16 | 10 | Circulation Fan PWM | Net-(J4-Pad4) |
| 17 | 11 | Filter Fan PWM | Net-(J2-Pad4) |
| 18 | 12 | — | Unused |
| 19 | 13 | — | Unused |
| 20 | 14 | Hall sensor 2 | Hall2 |
| 21 | 5V0 | Power in | +5V from L7805 |
| 22 | GND | Ground | GND |

### Right Header (top to bottom, USB end at bottom)

| Header Pin | GPIO | Function | Signal/Net |
|---|---|---|---|
| 23 | GND | Ground | GND |
| 24 | TX | — | Unused |
| 25 | RX | — | Unused |
| 26 | 1 | LCD_RS | LCDRS |
| 27 | 2 | LCD MOSI | SDI/MOSI |
| 28 | 42 | LCD SCK | SCK |
| 29 | 41 | LCD backlight | LED |
| 30 | 40 | CTP_SCL | CTP_SCL |
| 31 | 39 | CTP_SDA | CTP_SDA |
| 32 | 38 | CTP_INT | CTP_INT |
| 33 | 37 | — | Unused |
| 34 | 36 | — | Unused |
| 35 | 35 | — | Unused |
| 36 | 0 | — | Unused |
| 37 | 45 | — | Unused |
| 38 | 48 | — | Unused |
| 39 | 47 | Hall sensor 1 | Hall1 |
| 40 | 21 | Ozone MOSFET gate | Net-(Q4-G) |
| 41 | 20 | — | Unused |
| 42 | 19 | — | Unused |
| 43 | GND | Ground | GND |
| 44 | GND | Ground | GND |

---

## GPIOs to Avoid (Do Not Connect)

| GPIO | Reason |
|---|---|
| 0 (BOOT) | Boot strapping pin — connecting pulls mode |
| 19, 20 | USB D-/D+ — needed for USB programming |
| 26–32 | Internal flash (not broken out to header) |
| 35, 36, 37 | PSRAM bus — occupied internally |
| 45, 46 | Strapping pins |
| 48 | Onboard RGB NeoPixel |
| RST | Reset pin — never use as GPIO |

---

## System Overview

ZüS uses ozone gas to sanitize sports equipment inside a sealed bag.
The carrier board interfaces the ESP32-S3 dev board with all peripherals.

---

## Power Architecture

### Supply
- **Input:** 12V DC, 5A via Phoenix screw terminal (J7)
- **Recommended PSU:** 12V 5A (60W), 5.5mm x 2.1mm barrel jack

### Power Distribution
| Rail | Source | Current | Users |
|---|---|---|---|
| 12V | PSU | 5A total | Fans, ozone, LEDs, button LED |
| 5V | L7805 from 12V | ~150mA | ESP32 VIN, hall sensors |
| 3.3V | ESP32 onboard LDO | ~80mA | Display VCC, CTP_RST |

### L7805 Wiring
+12V ──► L7805 Pin 1 (IN)
L7805 Pin 2 (GND) ──► GND
L7805 Pin 3 (OUT) ──► 5V rail
C1: 100nF ceramic between Pin 1 and GND
C2: 100nF ceramic between Pin 3 and GND

---

## MOSFET Channels (3x IRLB8721)

Low-side switching. Body diode provides flyback protection.

### Gate Network (per channel)
ESP32 GPIO ──[220Ω]──► Gate
Gate ──[10kΩ]──► GND (pull-down)
Source ──► GND
Drain ──► Load (-)
+12V ──► Load (+)

### Channel Assignments
| Ref | Load | GPIO | Control | Current |
|---|---|---|---|---|
| Q2 | LED strips (x2 parallel) | GPIO6 | PWM | ~0.5A |
| Q4 | Ozone generator | GPIO21 | On/off | ~0.2A |
| Q7 | Button LED ring | GPIO15 | PWM | ~0.02A |

---

## Fan Wiring (4-Pin PWM, 12V DC)

No MOSFET — fans have internal motor controllers.

| Wire | Color | Connects To |
|---|---|---|
| Pin 1 | Red | +12V |
| Pin 2 | Black | GND |
| Pin 3 | Yellow | No connect (tach) |
| Pin 4 | Blue | ESP32 GPIO (PWM) |

| Fan | GPIO | Connector |
|---|---|---|
| Fan 1 (filter, 97mm) | GPIO10 | J4 (22053041) |
| Fan 2 (circulation, 120mm) | GPIO11 | J2 (22053041) |

PWM: 25kHz via ESP32 LEDC peripheral.

---

## Display (ILI9341V + FT6336G)

**Module:** Hosyond 2.8" IPS 240x320 Capacitive Touch  
**Display:** ILI9341V, 4-wire SPI  
**Touch:** FT6336G  
**Connector:** J8 (PinHeader 1x14 2.54mm)

### 14-Pin Header Connections
| Pin | Label | GPIO | Notes |
|---|---|---|---|
| 1 | VCC | — | 3.3V |
| 2 | GND | — | GND |
| 3 | LCD_CS | GPIO4 | — |
| 4 | LCD_RST | GPIO5 | — |
| 5 | LCD_RS (DC) | GPIO1 | LCDRS net |
| 6 | SDI (MOSI) | GPIO2 | — |
| 7 | SCK | GPIO42 | — |
| 8 | LED | GPIO41 | Backlight PWM |
| 9 | SDO (MISO) | — | No connect |
| 10 | CTP_SCL | GPIO40 | — |
| 11 | CTP_RST | — | Tied to 3.3V |
| 12 | CTP_SDA | GPIO39 | — |
| 13 | CTP_INT | GPIO38 | — |
| 14 | SD_CS | — | No connect |

> SD_CS unconnected — use ESP32 flash for image storage (16MB available).

### TFT_eSPI User_Setup.h
```cpp
#define ILI9341_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_RGB_ORDER TFT_BGR

#define TFT_CS   4
#define TFT_RST  5
#define TFT_DC   1    // LCD_RS
#define TFT_MOSI 2
#define TFT_SCLK 42
#define TFT_BL   41   // backlight

#define SPI_FREQUENCY      40000000
#define SPI_READ_FREQUENCY 16000000
```

### Touch Init
```cpp
#include <Wire.h>
#include <Adafruit_FT6206.h>

Adafruit_FT6206 ctp = Adafruit_FT6206();

void setup() {
  Wire.begin(39, 40); // SDA=GPIO39, SCL=GPIO40
  ctp.begin(40);
}
```

---

## Hall Effect Sensors (A3144)

Detects magnets embedded in filter 3D print.

### A3144 Notes
- Supply: 4.5–24V → use **5V rail**
- Output: open-collector → needs external pull-up
- Output HIGH = ~5V → needs voltage divider for 3.3V ESP32 GPIO

### Wiring (per sensor, 3 resistors)
5V ──[10kΩ pull-up]──┬── A3144 Pin 3 (Signal)
│
[10kΩ] divider top
│
├──► GPIO (Hall1 or Hall2)
│
[10kΩ] divider bottom
│
GND
5V  ──► A3144 Pin 1 (VCC)
GND ──► A3144 Pin 2 (GND)
GPIO sees ~2.5V (HIGH) when no magnet, ~0V (LOW) when magnet present.
Use `INPUT` mode (not INPUT_PULLUP — pull-up is external).

| Sensor | GPIO | Connector |
|---|---|---|
| Hall 1 (filter slot A) | GPIO47 | J5 (22057038) |
| Hall 2 (filter slot B) | GPIO14 | J6 (22057038) |

### Filter Detection
```cpp
bool filterInserted() {
  return (digitalRead(47) == LOW && digitalRead(14) == LOW);
}
```

---

## Button

**Type:** Stainless momentary, 12V LED ring  
**Connector:** J1 (22053041, 4-pin)  
**NC pin:** Leave unconnected

| J1 Pin | Label | Connects To |
|---|---|---|
| 1 | LED+ | +12V direct |
| 2 | LED- | MOSFET Q7 drain |
| 3 | NO | GPIO7 (INPUT_PULLUP) |
| 4 | COM | GND |

---

## Ozone Safety — Operating Sequence
IDLE → [filterInserted() AND button press]
RUNNING (t=0):
GPIO21 HIGH  → Ozone ON
GPIO10 PWM   → Fan 1 ON
GPIO11 PWM   → Fan 2 ON
GPIO6  HIGH  → LED strips ON
PURGING (t = cycle_time):
GPIO21 LOW   → Ozone OFF  ← ALWAYS FIRST
Fans continue
IDLE (t = cycle_time + 45s):
GPIO10 LOW   → Fan 1 OFF
GPIO11 LOW   → Fan 2 OFF
GPIO6  LOW   → LED strips OFF

---

## Display Images (No SD Card)

1. Resize image to 240x320px
2. Convert at javl.github.io/image2cpp (RGB565 format)
3. Include generated `.h` file
4. Display:
```cpp
tft.pushImage(0, 0, 240, 320, myImage);
```
16MB flash = ~100 full-screen images available.

---

## PCB Specifications

| Parameter | Value |
|---|---|
| Board size | 91.5 x 66.0mm |
| Layers | 2 |
| F.Cu | +12V copper pour |
| B.Cu | GND copper pour |
| Copper weight | 1oz |
| Min trace | 0.254mm (10mil) |
| Via drill | 0.381mm (15mil) |
| Via pad | 0.889mm |
| Zone clearance | 0.5mm |
| Thermal spoke width | 1.0mm |
| GND stitching vias | 12 |
| Surface finish | HASL (with lead) |
| Thickness | 1.6mm |

### JLCPCB Order Settings
- FR-4 TG135, 2 layers, 1.6mm
- Green solder mask, white silkscreen
- HASL with lead, 1oz copper
- Tented vias, remove mark
- Flying probe test, qty 5

---

## Power Budget

| Load | Current |
|---|---|
| Fan 1 (120mm) | 1.1A |
| Fan 2 (97mm) | 1.5A |
| Ozone generator | 0.2A |
| LED strips | 0.5A |
| Button LED | 0.02A |
| ESP32 via L7805 | 0.15A |
| Display | 0.08A |
| **Total** | **~3.55A** |

PSU: **12V 5A (60W)** recommended.

---

## Connectors

| Ref | Part | Pins | Function |
|---|---|---|---|
| J1 | Molex 22053041 | 4 | Button (switch + LED) |
| J2 | Molex 22053041 | 4 | Fan 2 (circulation) |
| J3 | Molex 22053021 | 2 | Ozone generator |
| J4 | Molex 22053041 | 4 | Fan 1 (filter) |
| J5 | Molex 22057038 | 3 | Hall sensor 1 |
| J6 | Molex 22057038 | 3 | Hall sensor 2 |
| J7 | Phoenix PT-1.5 5mm | 2 | 12V power input |
| J8 | PinHeader 1x14 2.54mm | 14 | Display module |
| J11 | Molex 22053021 | 2 | LED strip A |
| J12 | Molex 22053021 | 2 | LED strip B |

---

## Libraries

| Library | Use |
|---|---|
| TFT_eSPI (Bodmer) | Display |
| Adafruit_FT6336G | Capacitive touch |
| Wire | I2C |
| SPI | Display SPI bus |
| ESP32 LEDC | PWM fans + LEDs |