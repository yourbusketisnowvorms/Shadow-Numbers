#pragma once

#include <pebble.h>
#include <stdint.h>

// Instantaneous Sun & Moon ENU unit vectors (scaled by TRIG_MAX_RATIO = 65536),
// lunar phase illumination (with lunar eclipse attenuation), and solar eclipse state.
// Watch assumed flat on the ground with 12 o'clock facing North (+x = East, +y = South).
typedef struct {
  int32_t sun_east_65k;
  int32_t sun_north_65k;
  int32_t sun_sin_alt_65k;
  int32_t moon_east_65k;
  int32_t moon_north_65k;
  int32_t moon_sin_alt_65k;
  int16_t moon_illum_1024; // 0 (new/eclipsed) .. 1024 (full moon)
  uint8_t solar_eclipse;   // 0 = none, 1 = partial, 2 = deep/total (observer-local)
} SkyState;

void compute_sky_state(const struct tm *tm_local, SkyState *out);
