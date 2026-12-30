#pragma once

#include <pebble.h>
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_KEY     1
#define SETTINGS_VERSION 6

// Fixed-point coordinate scale: 1/16 px
#define FP_SHIFT 4
#define FP_ONE   (1 << FP_SHIFT)

// Monolith digit styles
typedef enum {
  DIGIT_STYLE_STACKED    = 0, // 2-row brutalist HH / MM slabs
  DIGIT_STYLE_SINGLE_ROW = 1, // Single-row tall HH MM skyline blocks
} DigitStyle;

// Extrusion & shadow projection styles
typedef enum {
  SHADOW_STYLE_FLAT     = 0, // Flush digits + flat translucent drop shadow
  SHADOW_STYLE_EXTRUDED = 1, // Swept extruded 3D volume + lit/shaded walls + swept shadow
  SHADOW_STYLE_PENUMBRA = 2, // Extruded volume + soft dithered outer penumbra
} ShadowStyle;

// Shadow height / length scale
typedef enum {
  SHADOW_SCALE_STANDARD = 0, // 1.0x architectural height
  SHADOW_SCALE_TALL     = 1, // 1.6x taller monolith shadows
  SHADOW_SCALE_DRAMATIC = 2, // 2.4x dramatic sweeping shadows
} ShadowScale;

// Rim / compass anchor markings
typedef enum {
  RIM_TICKS_NONE     = 0, // Pure courtyard
  RIM_TICKS_MINIMAL  = 1, // 12 subtle radial notches
  RIM_TICKS_CARDINAL = 2, // N/E/S/W hairline compass marks + 8 minor notches
  RIM_TICKS_MARKED   = 3, // 12 notches + 60 minute dots
} RimTicksStyle;

// Solar/lunar lighting modes
typedef enum {
  SOLAR_LIGHT_OFF    = 0, // Static top-left studio light
  SOLAR_LIGHT_SHADOW = 1, // Moving sun/moon shadow & wall flip (keeps custom colors)
  SOLAR_LIGHT_WARM   = 2, // Moving shadow + low-sun dimming (keeps bright dial)
  SOLAR_LIGHT_FULL   = 3, // Full day-night + moonlight phase + eclipse dimming
} SolarLightingMode;

// Time format
typedef enum {
  TIME_MODE_12H = 0,
  TIME_MODE_24H = 1,
} TimeMode;

// Optional date readout along bottom rim
typedef enum {
  DATE_DISPLAY_NONE    = 0,
  DATE_DISPLAY_DAY     = 1, // 29
  DATE_DISPLAY_DOW_DAY = 2, // TUE 29
  DATE_DISPLAY_MON_DAY = 3, // DEC 29
  DATE_DISPLAY_MD      = 4, // 12/29
  DATE_DISPLAY_DM      = 5, // 29/12
  DATE_DISPLAY_FULL    = 6, // TUE DEC 29
  DATE_DISPLAY_DOW     = 7, // TUE
  DATE_DISPLAY_MON     = 8, // DEC
} DateDisplay;

typedef struct {
  uint8_t schema_version;
  uint8_t digit_style;
  uint8_t shadow_style;
  uint8_t shadow_scale;
  uint8_t wall_shadows;
  GColor background_color;
  GColor shadow_color;
  GColor monolith_top_color;
  GColor wall_lit_color;
  GColor wall_shadow_color;
  GColor accent_color;
  uint8_t rim_ticks_style;
  uint8_t show_body_dot;
  uint8_t solar_lighting_mode;
  uint8_t time_mode;
  uint8_t leading_zero;
  uint8_t date_display;
  uint8_t has_location;
  int32_t lat_e4;
  int32_t lon_e4;
} ClaySettings;

extern ClaySettings g_settings;

// Pure integer helpers (zero float/double — gabbro has no FPU)
static inline int32_t min_i32(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t max_i32(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
static inline int32_t abs_i32(int32_t v) { return v < 0 ? -v : v; }

static inline void clock_trig(int32_t angle, int32_t *out_dx, int32_t *out_dy) {
  *out_dx = sin_lookup(angle);
  *out_dy = -cos_lookup(angle);
}

static inline uint32_t isqrt_u32(uint32_t n) {
  uint32_t res = 0;
  uint32_t bit = 1U << 30;
  while (bit > n) {
    bit >>= 2;
  }
  while (bit != 0) {
    if (n >= res + bit) {
      n -= res + bit;
      res = (res >> 1) + bit;
    } else {
      res >>= 1;
    }
    bit >>= 2;
  }
  return res;
}

void app_on_settings_saved(void);
