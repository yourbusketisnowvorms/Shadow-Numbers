#include "app_state.h"
#include "settings.h"

ClaySettings g_settings;

static int32_t tuple_to_int(const Tuple *t) {
  if (!t || t->length == 0) {
    return 0;
  }
  if (t->type == TUPLE_CSTRING) {
    return atoi(t->value->cstring);
  }
  if (t->type == TUPLE_UINT) {
    if (t->length == 1) return (int32_t)t->value->uint8;
    if (t->length == 2) return (int32_t)t->value->uint16;
    if (t->length == 4) return (int32_t)t->value->uint32;
    return 0;
  }
  if (t->type == TUPLE_INT) {
    if (t->length == 1) return (int32_t)t->value->int8;
    if (t->length == 2) return (int32_t)t->value->int16;
    if (t->length == 4) return (int32_t)t->value->int32;
    return 0;
  }
  return 0;
}

static void default_settings(void) {
  // Default palette: Cobalt & Red (all hex strictly in {00, 55, AA, FF})
  g_settings.schema_version      = SETTINGS_VERSION;
  g_settings.digit_style         = DIGIT_STYLE_STACKED;
  g_settings.shadow_style        = SHADOW_STYLE_EXTRUDED;
  g_settings.shadow_scale        = SHADOW_SCALE_TALL;
  g_settings.wall_shadows        = 1;
  g_settings.background_color    = GColorFromHEX(0x0055AA);
  g_settings.shadow_color        = GColorFromHEX(0x000055);
  g_settings.monolith_top_color  = GColorFromHEX(0xFF0000);
  g_settings.wall_lit_color      = GColorFromHEX(0xAA0000);
  g_settings.wall_shadow_color   = GColorFromHEX(0x550000);
  g_settings.accent_color        = GColorFromHEX(0xFFFFFF);
  g_settings.rim_ticks_style     = RIM_TICKS_NONE;
  g_settings.show_body_dot       = 1;
  g_settings.solar_lighting_mode = SOLAR_LIGHT_FULL;
  g_settings.time_mode           = TIME_MODE_12H;
  g_settings.leading_zero        = 1;
  g_settings.date_display        = DATE_DISPLAY_DOW_DAY;
  g_settings.has_location        = 0;
  g_settings.lat_e4              = 0;
  g_settings.lon_e4              = 0;
}

void load_settings(void) {
  default_settings();
  ClaySettings loaded;
  if (persist_read_data(SETTINGS_KEY, &loaded, sizeof(loaded)) == (int)sizeof(loaded) &&
      loaded.schema_version == SETTINGS_VERSION) {
    g_settings = loaded;
  }
}

static void save_settings(void) {
  persist_write_data(SETTINGS_KEY, &g_settings, sizeof(g_settings));
}

typedef struct {
  const uint32_t *key;
  uint16_t offset;
} ColorSpec;

typedef struct {
  const uint32_t *key;
  uint16_t offset;
  uint8_t min_val;
  uint8_t max_val;
  uint8_t is_bool;
} U8Spec;

static const ColorSpec k_colors[] = {
  { &MESSAGE_KEY_BackgroundColor,  offsetof(ClaySettings, background_color) },
  { &MESSAGE_KEY_ShadowColor,      offsetof(ClaySettings, shadow_color) },
  { &MESSAGE_KEY_MonolithTopColor, offsetof(ClaySettings, monolith_top_color) },
  { &MESSAGE_KEY_WallLitColor,     offsetof(ClaySettings, wall_lit_color) },
  { &MESSAGE_KEY_WallShadowColor,  offsetof(ClaySettings, wall_shadow_color) },
  { &MESSAGE_KEY_AccentColor,      offsetof(ClaySettings, accent_color) },
};

static const U8Spec k_u8[] = {
  { &MESSAGE_KEY_DigitStyle,        offsetof(ClaySettings, digit_style),         DIGIT_STYLE_STACKED,   DIGIT_STYLE_SINGLE_ROW, 0 },
  { &MESSAGE_KEY_ShadowStyle,       offsetof(ClaySettings, shadow_style),        SHADOW_STYLE_FLAT,     SHADOW_STYLE_PENUMBRA,  0 },
  { &MESSAGE_KEY_ShadowScale,       offsetof(ClaySettings, shadow_scale),        SHADOW_SCALE_STANDARD, SHADOW_SCALE_DRAMATIC,  0 },
  { &MESSAGE_KEY_WallShadows,       offsetof(ClaySettings, wall_shadows),        0,                     1,                      1 },
  { &MESSAGE_KEY_RimTicksStyle,     offsetof(ClaySettings, rim_ticks_style),     RIM_TICKS_NONE,      RIM_TICKS_MARKED,      0 },
  { &MESSAGE_KEY_ShowBodyDot,       offsetof(ClaySettings, show_body_dot),       0,                   1,                     1 },
  { &MESSAGE_KEY_SolarLightingMode, offsetof(ClaySettings, solar_lighting_mode), SOLAR_LIGHT_OFF,     SOLAR_LIGHT_FULL,      0 },
  { &MESSAGE_KEY_TimeMode,          offsetof(ClaySettings, time_mode),           TIME_MODE_12H,       TIME_MODE_24H,         0 },
  { &MESSAGE_KEY_LeadingZero,       offsetof(ClaySettings, leading_zero),        0,                   1,                     1 },
  { &MESSAGE_KEY_DateDisplay,       offsetof(ClaySettings, date_display),        DATE_DISPLAY_NONE,   DATE_DISPLAY_MON,      0 },
};

void inbox_received_handler(DictionaryIterator *iter, void *context) {
  (void)context;
  bool updated = false;
  uint8_t *base = (uint8_t *)&g_settings;

  for (size_t i = 0; i < ARRAY_LENGTH(k_colors); i++) {
    Tuple *t = dict_find(iter, *k_colors[i].key);
    if (t) {
      GColor val = GColorFromHEX((uint32_t)tuple_to_int(t));
      GColor *dst = (GColor *)(base + k_colors[i].offset);
      if (!gcolor_equal(val, *dst)) {
        *dst = val;
        updated = true;
      }
    }
  }

  for (size_t i = 0; i < ARRAY_LENGTH(k_u8); i++) {
    Tuple *t = dict_find(iter, *k_u8[i].key);
    if (t) {
      int32_t raw = tuple_to_int(t);
      uint8_t val = k_u8[i].is_bool
        ? (raw ? 1 : 0)
        : (uint8_t)clamp_i32(raw, k_u8[i].min_val, k_u8[i].max_val);
      uint8_t *dst = base + k_u8[i].offset;
      if (val != *dst) {
        *dst = val;
        updated = true;
      }
    }
  }

  Tuple *t_lat = dict_find(iter, MESSAGE_KEY_LocationLat);
  Tuple *t_lon = dict_find(iter, MESSAGE_KEY_LocationLon);
  if (t_lat && t_lon) {
    int32_t lat_e4 = tuple_to_int(t_lat);
    int32_t lon_e4 = tuple_to_int(t_lon);
    if (lat_e4 >= -900000 && lat_e4 <= 900000 && lon_e4 >= -1800000 && lon_e4 <= 1800000) {
      if (!g_settings.has_location || g_settings.lat_e4 != lat_e4 || g_settings.lon_e4 != lon_e4) {
        g_settings.has_location = 1;
        g_settings.lat_e4 = lat_e4;
        g_settings.lon_e4 = lon_e4;
        updated = true;
      }
    }
  }

  if (updated) {
    save_settings();
    app_on_settings_saved();
  }
}
