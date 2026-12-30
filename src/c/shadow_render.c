#include "app_state.h"
#include "shadow_render.h"
#include "raster.h"
#include "solar.h"

#define DIAL_CX_PX 130
#define DIAL_CY_PX 130

typedef struct {
  int16_t x0, y0, x1, y1; // Normalized [0..1000] x [0..1000]
} NormSlab;

// Non-overlapping solid brutalist architectural blocks for digits 0-9.
// Full horizontal bars ensure every front (South) wall is a single seamless polygon.
// Ordered back-to-front (ascending y1) so closer slabs occlude rear walls cleanly.
static const NormSlab k_d0[] = {
  {   0,   0, 1000,  220 },
  {   0, 220,  260,  780 },
  { 740, 220, 1000,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d1[] = {
  { 180,   0,  390,  220 },
  { 390,   0,  690, 1000 },
};
static const NormSlab k_d2[] = {
  {   0,   0, 1000,  220 },
  { 740, 220, 1000,  390 },
  {   0, 390, 1000,  610 },
  {   0, 610,  260,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d3[] = {
  {   0,   0, 1000,  220 },
  { 740, 220, 1000,  390 },
  { 160, 390, 1000,  610 },
  { 740, 610, 1000,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d4[] = {
  {   0,   0,  260,  390 },
  { 740,   0, 1000,  390 },
  {   0, 390, 1000,  610 },
  { 740, 610, 1000, 1000 },
};
static const NormSlab k_d5[] = {
  {   0,   0, 1000,  220 },
  {   0, 220,  260,  390 },
  {   0, 390, 1000,  610 },
  { 740, 610, 1000,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d6[] = {
  {   0,   0, 1000,  220 },
  {   0, 220,  260,  390 },
  {   0, 390, 1000,  610 },
  {   0, 610,  260,  780 },
  { 740, 610, 1000,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d7[] = {
  {   0,   0, 1000,  220 },
  { 740, 220, 1000, 1000 },
};
static const NormSlab k_d8[] = {
  {   0,   0, 1000,  220 },
  {   0, 220,  260,  390 },
  { 740, 220, 1000,  390 },
  {   0, 390, 1000,  610 },
  {   0, 610,  260,  780 },
  { 740, 610, 1000,  780 },
  {   0, 780, 1000, 1000 },
};
static const NormSlab k_d9[] = {
  {   0,   0, 1000,  220 },
  {   0, 220,  260,  390 },
  { 740, 220, 1000,  390 },
  {   0, 390, 1000,  610 },
  { 740, 610, 1000,  780 },
  {   0, 780, 1000, 1000 },
};

typedef struct {
  const NormSlab *slabs;
  uint8_t count;
} DigitDef;

static const DigitDef k_digits[10] = {
  { k_d0, ARRAY_LENGTH(k_d0) },
  { k_d1, ARRAY_LENGTH(k_d1) },
  { k_d2, ARRAY_LENGTH(k_d2) },
  { k_d3, ARRAY_LENGTH(k_d3) },
  { k_d4, ARRAY_LENGTH(k_d4) },
  { k_d5, ARRAY_LENGTH(k_d5) },
  { k_d6, ARRAY_LENGTH(k_d6) },
  { k_d7, ARRAY_LENGTH(k_d7) },
  { k_d8, ARRAY_LENGTH(k_d8) },
  { k_d9, ARRAY_LENGTH(k_d9) },
};

// Screen-space slab in 1/16 px fixed-point
typedef struct {
  int32_t x0, y0, x1, y1;
} SlabFP;

#define MAX_SLABS 32

typedef struct {
  GColor8 bg;
  GColor8 shadow;
  GColor8 top;
  GColor8 wall_lit;
  GColor8 wall_shad;
  GColor8 accent;
  GColor8 edge;
  GColor8 tick;
  GColor8 text;
  GColor8 dot_color;
  bool has_shadow;
  bool show_dot;
  bool is_moon;
  int32_t lx_65k;      // Screen light dir +x = East
  int32_t ly_65k;      // Screen light dir +y = South
  int32_t sin_alt_65k; // Elevation [0..65536]
} RenderPal;

static inline int32_t manhattan_rgb(GColor8 a, GColor8 b) {
  return abs_i32((int32_t)a.r - (int32_t)b.r) +
         abs_i32((int32_t)a.g - (int32_t)b.g) +
         abs_i32((int32_t)a.b - (int32_t)b.b);
}

static inline int32_t luma_sum(GColor8 c) {
  return (int32_t)c.r + (int32_t)c.g + (int32_t)c.b;
}

static inline GColor8 lift_gcolor(GColor8 c, int steps) {
  if (steps <= 0) return c;
  return (GColor8){
    .a = 3,
    .r = (uint8_t)min_i32(3, (int32_t)c.r + steps),
    .g = (uint8_t)min_i32(3, (int32_t)c.g + steps),
    .b = (uint8_t)min_i32(3, (int32_t)c.b + steps),
  };
}

static void resolve_palette(const SkyState *sky, RenderPal *p) {
  uint8_t mode = g_settings.solar_lighting_mode;
  p->bg        = g_settings.background_color;
  p->shadow    = g_settings.shadow_color;
  p->top       = g_settings.monolith_top_color;
  p->wall_lit  = g_settings.wall_lit_color;
  p->wall_shad = g_settings.wall_shadow_color;
  p->accent    = g_settings.accent_color;
  p->has_shadow = true;
  p->show_dot   = false;
  p->is_moon    = false;

  // Determine light source vector
  if (mode == SOLAR_LIGHT_OFF || !sky) {
    // Classic studio light from top-left (~45 deg) casting shadow down-right
    p->lx_65k      = -46340;
    p->ly_65k      = -46340;
    p->sin_alt_65k = 36000;
  } else if (sky->sun_sin_alt_65k >= 0) {
    p->lx_65k      = sky->sun_east_65k;
    p->ly_65k      = -sky->sun_north_65k;
    p->sin_alt_65k = sky->sun_sin_alt_65k;
    p->show_dot    = true;
    p->is_moon     = false;
  } else if (sky->moon_sin_alt_65k > 0 && sky->moon_illum_1024 >= 120) {
    p->lx_65k      = sky->moon_east_65k;
    p->ly_65k      = -sky->moon_north_65k;
    p->sin_alt_65k = sky->moon_sin_alt_65k;
    p->show_dot    = true;
    p->is_moon     = true;
  } else {
    // Moonless night: gentle overhead moonlight fallback for geometry
    p->lx_65k      = -32768;
    p->ly_65k      = -46340;
    p->sin_alt_65k = 46340;
    p->show_dot    = false;
    p->is_moon     = true;
  }

  // Apply lighting transformation
  if (mode == SOLAR_LIGHT_WARM && sky) {
    if (sky->solar_eclipse == 2) {
      p->shadow    = dim_gcolor(p->shadow, 1, true);
      p->wall_lit  = dim_gcolor(p->wall_lit, 1, true);
      p->wall_shad = dim_gcolor(p->wall_shad, 1, true);
    } else if (sky->sun_sin_alt_65k < 0) {
      // Gently cool walls at night while preserving light dial
      p->wall_lit  = dim_gcolor(p->wall_lit, 1, true);
      p->shadow    = GColorFromHEX(0x5555AA);
    } else if (sky->sun_sin_alt_65k < 18000) {
      p->wall_lit = dim_gcolor(p->wall_lit, 1, true);
    }
  } else if (mode == SOLAR_LIGHT_FULL && sky) {
    if (sky->sun_sin_alt_65k >= 0) {
      if (sky->solar_eclipse == 2) {
        // Total / deep solar eclipse: dramatic indigo twilight
        p->bg        = GColorFromHEX(0x000055);
        p->shadow    = GColorFromHEX(0x000000);
        p->top       = GColorFromHEX(0xAAAAFF);
        p->wall_lit  = GColorFromHEX(0x5555AA);
        p->wall_shad = GColorFromHEX(0x000000);
        p->accent    = GColorFromHEX(0xFFAA55);
      } else if (sky->solar_eclipse == 1) {
        p->bg        = dim_gcolor(p->bg, 1, true);
        p->shadow    = dim_gcolor(p->shadow, 1, false);
        p->wall_lit  = dim_gcolor(p->wall_lit, 1, true);
        p->wall_shad = dim_gcolor(p->wall_shad, 1, false);
      } else if (sky->sun_sin_alt_65k < 8000) {
        // Deep golden hour / horizon: allow neutral shadow to dim cleanly to black
        p->bg        = dim_gcolor(p->bg, 1, true);
        p->shadow    = dim_gcolor(p->shadow, 1, false);
        p->wall_lit  = dim_gcolor(p->wall_lit, 1, true);
        p->wall_shad = dim_gcolor(p->wall_shad, 1, false);
      }
    } else if (sky->moon_sin_alt_65k > 0 && sky->moon_illum_1024 >= 120) {
      if (sky->moon_illum_1024 >= 640) {
        // Bright gibbous / full moon courtyard
        p->bg        = GColorFromHEX(0x5555AA);
        p->shadow    = GColorFromHEX(0x000055);
        p->top       = (sky->moon_illum_1024 >= 840) ? GColorFromHEX(0xFFFFFF) : GColorFromHEX(0xAAAAFF);
        p->wall_lit  = GColorFromHEX(0x5555AA);
        p->wall_shad = GColorFromHEX(0x000000);
        p->accent    = GColorFromHEX(0xFFFFAA);
      } else {
        // Quarter / crescent moonlight
        p->bg        = GColorFromHEX(0x000055);
        p->shadow    = GColorFromHEX(0x000000);
        p->top       = GColorFromHEX(0xAAAAFF);
        p->wall_lit  = GColorFromHEX(0x5555AA);
        p->wall_shad = GColorFromHEX(0x000000);
        p->accent    = GColorFromHEX(0x55AAAA);
      }
    } else {
      // Moonless night or total lunar eclipse: ultra-legible dark slate
      p->bg         = GColorFromHEX(0x000000);
      p->shadow     = GColorFromHEX(0x000000);
      p->has_shadow = false;
      p->top        = GColorFromHEX(0x5555AA);
      p->wall_lit   = GColorFromHEX(0x000055);
      p->wall_shad  = GColorFromHEX(0x000000);
      p->accent     = GColorFromHEX(0x55AAAA);
    }
  }

  // ---- Contrast Guards across all 64-color states ----
  if (p->has_shadow && gcolor_equal(p->shadow, p->bg)) {
    GColor8 stepped = dim_gcolor(p->bg, 1, false);
    if (!gcolor_equal(stepped, p->bg)) {
      p->shadow = stepped;
    } else {
      p->has_shadow = false;
    }
  }

  if (gcolor_equal(p->top, p->bg)) {
    p->top = (luma_sum(p->bg) >= 5) ? dim_gcolor(p->bg, 1, false) : lift_gcolor(p->bg, 1);
  }

  bool bg_is_light = (luma_sum(p->bg) >= 5);
  bool bg_is_cool  = (p->bg.b > p->bg.r) || (luma_sum(p->bg) == 0);
  if (bg_is_light) {
    p->edge = dim_gcolor(p->bg, 1, true);
  } else if (bg_is_cool) {
    p->edge = GColorFromHEX(0x5555AA);
  } else {
    // Keep neutral/warm dimmed dials (e.g. Concrete #555555 at sunset) neutral — no blue tint!
    p->edge = lift_gcolor(p->bg, 1);
  }
  if (gcolor_equal(p->edge, p->top) || gcolor_equal(p->edge, p->bg)) {
    p->edge = bg_is_light ? GColorFromHEX(0x555555)
                          : (bg_is_cool ? GColorFromHEX(0xAAAAFF) : GColorFromHEX(0xAAAAAA));
  }

  // Tick & text colors guaranteed readable against bg AND never equal to shadow
  // (otherwise cast shadows swallow compass letters via the non-stacking check).
  p->tick = bg_is_light ? GColorFromHEX(0x555555)
                        : (bg_is_cool ? GColorFromHEX(0xAAAAFF) : GColorFromHEX(0xAAAAAA));
  if (manhattan_rgb(p->tick, p->bg) < 2 || (p->has_shadow && gcolor_equal(p->tick, p->shadow))) {
    p->tick = bg_is_light ? GColorFromHEX(0x000000) : GColorFromHEX(0xFFFFFF);
  }
  p->text = bg_is_light ? GColorFromHEX(0x000000) : GColorFromHEX(0xFFFFFF);
  if (mode == SOLAR_LIGHT_FULL && sky && sky->sun_sin_alt_65k < 0 &&
      (sky->moon_sin_alt_65k <= 0 || sky->moon_illum_1024 < 640)) {
    p->text = GColorFromHEX(0xAAAAFF);
  }

  // Azimuth indicator dot color
  if (p->is_moon) {
    p->dot_color = (bg_is_light) ? GColorFromHEX(0x000055) : GColorFromHEX(0xFFFFFF);
  } else {
    p->dot_color = p->accent;
    if (manhattan_rgb(p->dot_color, p->bg) < 2) {
      p->dot_color = bg_is_light ? GColorFromHEX(0xAA0000) : GColorFromHEX(0xFFFF55);
    }
  }
}

static inline int32_t snap_px_fp(int32_t v_fp) {
  return ((v_fp + (FP_ONE / 2)) >> FP_SHIFT) << FP_SHIFT;
}

static void add_digit_slabs(int digit, int32_t x_px, int32_t y_px, int32_t w_px, int32_t h_px,
                            SlabFP *out, int *count) {
  if (digit < 0 || digit > 9) return;
  const DigitDef *d = &k_digits[digit];
  for (int i = 0; i < d->count && *count < MAX_SLABS; i++) {
    const NormSlab *ns = &d->slabs[i];
    SlabFP *s = &out[(*count)++];
    // Snap abutting slabs to exact integer pixel boundaries to eliminate AA hairline seams.
    s->x0 = snap_px_fp((x_px << FP_SHIFT) + (ns->x0 * w_px * FP_ONE) / 1000);
    s->y0 = snap_px_fp((y_px << FP_SHIFT) + (ns->y0 * h_px * FP_ONE) / 1000);
    s->x1 = snap_px_fp((x_px << FP_SHIFT) + (ns->x1 * w_px * FP_ONE) / 1000);
    s->y1 = snap_px_fp((y_px << FP_SHIFT) + (ns->y1 * h_px * FP_ONE) / 1000);
  }
}

// Compute swept convex shadow polygon (4 or 6 vertices) of an axis-aligned slab.
static void fill_swept_shadow(GBitmap *fb, GRect bounds, bool is_8bit,
                              SlabFP s, int32_t sdx_fp, int32_t sdy_fp, int32_t pad_fp,
                              GColor8 bg, GColor8 shadow, uint8_t dither_thresh) {
  int32_t x0 = s.x0, y0 = s.y0, x1 = s.x1, y1 = s.y1;
  int32_t tx0 = x0 + sdx_fp - pad_fp;
  int32_t ty0 = y0 + sdy_fp - pad_fp;
  int32_t tx1 = x1 + sdx_fp + pad_fp;
  int32_t ty1 = y1 + sdy_fp + pad_fp;

  int32_t xs[6], ys[6];
  int n = 0;

  // Collapse nearly axis-aligned sweeps (<=1 px cross-axis) to a clean 4-vertex rect
  // so shallow diagonal slivers never punch multi-pixel notches at slab joints.
  if ((sdx_fp == 0 && sdy_fp == 0) ||
      (abs_i32(sdy_fp) <= FP_ONE && abs_i32(sdx_fp) >= 2 * FP_ONE) ||
      (abs_i32(sdx_fp) <= FP_ONE && abs_i32(sdy_fp) >= 2 * FP_ONE)) {
    xs[0] = min_i32(x0, tx0); ys[0] = min_i32(y0, ty0);
    xs[1] = max_i32(x1, tx1); ys[1] = ys[0];
    xs[2] = xs[1];             ys[2] = max_i32(y1, ty1);
    xs[3] = xs[0];             ys[3] = ys[2];
    n = 4;
  } else if (sdx_fp >= 0 && sdy_fp >= 0) {
    xs[0] = x0;  ys[0] = y0;
    xs[1] = x1;  ys[1] = y0;
    xs[2] = tx1; ys[2] = ty0;
    xs[3] = tx1; ys[3] = ty1;
    xs[4] = tx0; ys[4] = ty1;
    xs[5] = x0;  ys[5] = y1;
    n = 6;
  } else if (sdx_fp >= 0 && sdy_fp < 0) {
    xs[0] = x0;  ys[0] = y1;
    xs[1] = x0;  ys[1] = y0;
    xs[2] = tx0; ys[2] = ty0;
    xs[3] = tx1; ys[3] = ty0;
    xs[4] = tx1; ys[4] = ty1;
    xs[5] = x1;  ys[5] = y1;
    n = 6;
  } else if (sdx_fp < 0 && sdy_fp >= 0) {
    xs[0] = x1;  ys[0] = y0;
    xs[1] = x1;  ys[1] = y1;
    xs[2] = tx1; ys[2] = ty1;
    xs[3] = tx0; ys[3] = ty1;
    xs[4] = tx0; ys[4] = ty0;
    xs[5] = x0;  ys[5] = y0;
    n = 6;
  } else {
    xs[0] = x1;  ys[0] = y1;
    xs[1] = x0;  ys[1] = y1;
    xs[2] = tx0; ys[2] = ty1;
    xs[3] = tx0; ys[3] = ty0;
    xs[4] = tx1; ys[4] = ty0;
    xs[5] = x1;  ys[5] = y0;
    n = 6;
  }

  fb_fill_cast_shadow_poly_aa(fb, bounds, is_8bit, xs, ys, n, bg, shadow, dither_thresh);
}

static void draw_quad_aa(GBitmap *fb, GRect bounds, bool is_8bit,
                         int32_t x0, int32_t y0, int32_t x1, int32_t y1,
                         int32_t x2, int32_t y2, int32_t x3, int32_t y3,
                         GColor8 color) {
  int32_t xs[4] = { x0, x1, x2, x3 };
  int32_t ys[4] = { y0, y1, y2, y3 };
  fb_fill_convex_poly_aa(fb, bounds, is_8bit, xs, ys, 4, color);
}

// Stamp solid 1:1 45-degree diagonal pixels (eliminates cross-hue AA halos like
// teal between cobalt & maroon, and prevents background/shadow bleed at wall seams).
static void stamp_diag_45(GBitmap *fb, GRect bounds, bool is_8bit,
                          int32_t x0_px, int32_t y0_px, int32_t len_px, GColor8 color) {
  if (!is_8bit) return;
  for (int32_t i = 0; i < len_px; i++) {
    int32_t x = x0_px + i;
    int32_t y = y0_px + i;
    if (y < 0 || y >= bounds.size.h) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)y);
    if (x >= row.min_x && x <= row.max_x) {
      row.data[x] = color.argb;
    }
  }
}

#define COPLANAR_LEFT  (1U << 0)
#define COPLANAR_RIGHT (1U << 1)
#define COPLANAR_ABOVE (1U << 2)
#define COPLANAR_BELOW (1U << 3)

static uint8_t coplanar_mask(const SlabFP *all, int n, int idx) {
  SlabFP s = all[idx];
  uint8_t mask = 0;
  for (int j = 0; j < n; j++) {
    if (j == idx) continue;
    bool same_y1 = abs_i32(all[j].y1 - s.y1) <= FP_ONE;
    bool same_x1 = abs_i32(all[j].x1 - s.x1) <= FP_ONE;
    if (same_y1 && abs_i32(all[j].x1 - s.x0) <= FP_ONE) mask |= COPLANAR_LEFT;
    if (same_y1 && abs_i32(all[j].x0 - s.x1) <= FP_ONE) mask |= COPLANAR_RIGHT;
    if (same_x1 && abs_i32(all[j].y1 - s.y0) <= FP_ONE) mask |= COPLANAR_ABOVE;
    if (same_x1 && abs_i32(all[j].y0 - s.y1) <= FP_ONE) mask |= COPLANAR_BELOW;
  }
  return mask;
}

static bool is_buried_east(const SlabFP *all, int count, int idx, int32_t xw_px, int32_t yb) {
  for (int k = 0; k < count; k++) {
    if (k == idx) continue;
    if ((all[k].x0 >> FP_SHIFT) <= xw_px && (all[k].x1 >> FP_SHIFT) > xw_px &&
        (all[k].y0 >> FP_SHIFT) <= yb && yb < (all[k].y1 >> FP_SHIFT)) {
      return true;
    }
  }
  return false;
}

static bool is_buried_south(const SlabFP *all, int count, int idx, int32_t yw_px, int32_t xb) {
  for (int k = 0; k < count; k++) {
    if (k == idx) continue;
    if ((all[k].y0 >> FP_SHIFT) <= yw_px && (all[k].y1 >> FP_SHIFT) > yw_px &&
        (all[k].x0 >> FP_SHIFT) <= xb && xb < (all[k].x1 >> FP_SHIFT)) {
      return true;
    }
  }
  return false;
}

// Cast wall-only shadows from equal-height slabs onto a lit East wall.
// Uses exact 3D cabinet coordinates and only recolors wall_lit pixels so seams,
// top faces, and background edges can never be touched.
static void apply_wall_shadow_east(GBitmap *fb, GRect bounds, bool is_8bit,
                                   const SlabFP *all, int count, int idx,
                                   int32_t dlen, int32_t sdx_fp, int32_t sdy_fp,
                                   GColor8 lit_col, GColor8 shad_col) {
  if (!is_8bit || sdx_fp >= 0 || dlen <= 0 || gcolor_equal(lit_col, shad_col)) return;
  const SlabFP a = all[idx];
  const int32_t xw_px = a.x1 >> FP_SHIFT;
  const int32_t y0_px = a.y0 >> FP_SHIFT;
  const int32_t y1_px = a.y1 >> FP_SHIFT;
  const int32_t neg_sdx = -sdx_fp;

  for (int32_t c = 0; c < dlen; c++) {
    const int32_t px = xw_px - 1 - c;
    const int32_t s_max_q12 = ((dlen - c) * 4096 - 2048) / dlen;
    if (s_max_q12 <= 0) continue;

    for (int j = 0; j < count; j++) {
      if (j == idx) continue;
      const SlabFP b = all[j];
      if (b.x1 <= a.x1) continue;

      int32_t s0_q12 = (b.x0 <= a.x1) ? 0
        : (int32_t)(((int64_t)(b.x0 - a.x1) * 4096) / neg_sdx);
      if (s0_q12 >= s_max_q12) continue;
      int32_t s1_q12 = (int32_t)(((int64_t)(b.x1 - a.x1) * 4096) / neg_sdx);
      if (s1_q12 > s_max_q12) s1_q12 = s_max_q12;
      if (s0_q12 >= s1_q12) continue;

      int32_t dy0 = (int32_t)(((int64_t)s0_q12 * sdy_fp) >> 12);
      int32_t dy1 = (int32_t)(((int64_t)s1_q12 * sdy_fp) >> 12);
      int32_t ylo_px = (b.y0 + min_i32(dy0, dy1) + 8) >> FP_SHIFT;
      int32_t yhi_px = (b.y1 + max_i32(dy0, dy1) + 8) >> FP_SHIFT;
      if (ylo_px >= y1_px || yhi_px <= y0_px) continue;
      int32_t yb_lo = max_i32(y0_px - 1, ylo_px);
      int32_t yb_hi = min_i32(y1_px, yhi_px);

      for (int32_t yb = yb_lo; yb < yb_hi; yb++) {
        int32_t py = yb - c;
        if (py < 0 || py >= bounds.size.h) continue;
        GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)py);
        if (px >= row.min_x && px <= row.max_x && row.data[px] == lit_col.argb &&
            !is_buried_east(all, count, idx, xw_px, yb)) {
          row.data[px] = shad_col.argb;
        }
      }
    }
  }
}

static void apply_wall_shadow_south(GBitmap *fb, GRect bounds, bool is_8bit,
                                    const SlabFP *all, int count, int idx,
                                    int32_t dlen, int32_t sdx_fp, int32_t sdy_fp,
                                    GColor8 lit_col, GColor8 shad_col) {
  if (!is_8bit || sdy_fp >= 0 || dlen <= 0 || gcolor_equal(lit_col, shad_col)) return;
  const SlabFP a = all[idx];
  const int32_t yw_px = a.y1 >> FP_SHIFT;
  const int32_t x0_px = a.x0 >> FP_SHIFT;
  const int32_t x1_px = a.x1 >> FP_SHIFT;
  const int32_t neg_sdy = -sdy_fp;

  for (int32_t r = 0; r < dlen; r++) {
    const int32_t py = yw_px - 1 - r;
    if (py < 0 || py >= bounds.size.h) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)py);
    const int32_t s_max_q12 = ((dlen - r) * 4096 - 2048) / dlen;
    if (s_max_q12 <= 0) continue;

    for (int j = 0; j < count; j++) {
      if (j == idx) continue;
      const SlabFP b = all[j];
      if (b.y1 <= a.y1) continue;

      int32_t s0_q12 = (b.y0 <= a.y1) ? 0
        : (int32_t)(((int64_t)(b.y0 - a.y1) * 4096) / neg_sdy);
      if (s0_q12 >= s_max_q12) continue;
      int32_t s1_q12 = (int32_t)(((int64_t)(b.y1 - a.y1) * 4096) / neg_sdy);
      if (s1_q12 > s_max_q12) s1_q12 = s_max_q12;
      if (s0_q12 >= s1_q12) continue;

      int32_t dx0 = (int32_t)(((int64_t)s0_q12 * sdx_fp) >> 12);
      int32_t dx1 = (int32_t)(((int64_t)s1_q12 * sdx_fp) >> 12);
      int32_t xlo_px = (b.x0 + min_i32(dx0, dx1) + 8) >> FP_SHIFT;
      int32_t xhi_px = (b.x1 + max_i32(dx0, dx1) + 8) >> FP_SHIFT;
      if (xlo_px >= x1_px || xhi_px <= x0_px) continue;
      int32_t xb_lo = max_i32(x0_px - 1, xlo_px);
      int32_t xb_hi = min_i32(x1_px, xhi_px);

      for (int32_t xb = xb_lo; xb < xb_hi; xb++) {
        int32_t px = xb - r;
        if (px >= row.min_x && px <= row.max_x && row.data[px] == lit_col.argb &&
            !is_buried_south(all, count, idx, yw_px, xb)) {
          row.data[px] = shad_col.argb;
        }
      }
    }
  }
}

static void draw_slab_walls(GBitmap *fb, GRect bounds, bool is_8bit,
                            const SlabFP *all, int idx, uint8_t cm,
                            int32_t ext_dx_fp, int32_t ext_dy_fp,
                            const RenderPal *pal) {
  SlabFP base = all[idx];
  int32_t tx0 = base.x0 + ext_dx_fp;
  int32_t ty0 = base.y0 + ext_dy_fp;
  int32_t tx1 = base.x1 + ext_dx_fp;
  int32_t ty1 = base.y1 + ext_dy_fp;
  bool join_left  = (cm & COPLANAR_LEFT)  != 0;
  bool join_above = (cm & COPLANAR_ABOVE) != 0;
  bool join_below = (cm & COPLANAR_BELOW) != 0;
  int32_t dlen = (-ext_dx_fp) >> FP_SHIFT;

  // South wall (+y normal, extrusion always negative)
  if (ext_dy_fp < 0) {
    bool lit = (pal->ly_65k > 0);
    int32_t sx0 = join_left ? (base.x0 - 2 * FP_ONE) : base.x0;
    int32_t stx0 = join_left ? (tx0 - 2 * FP_ONE) : tx0;
    GColor8 wc = lit ? pal->wall_lit : pal->wall_shad;
    draw_quad_aa(fb, bounds, is_8bit,
                 sx0, base.y1, base.x1, base.y1, tx1, ty1, stx0, ty1, wc);
    bool wc_low_contrast = gcolor_equal(wc, pal->bg) ||
                           (pal->has_shadow && gcolor_equal(wc, pal->shadow));
    if (!wc_low_contrast && !join_left && ext_dy_fp == ext_dx_fp) {
      stamp_diag_45(fb, bounds, is_8bit, tx0 >> FP_SHIFT, ty1 >> FP_SHIFT, dlen, wc);
    }
  }

  // East wall (+x normal, extrusion always negative)
  if (ext_dx_fp < 0) {
    bool lit = (pal->lx_65k > 0);
    int32_t ey1 = join_below ? (base.y1 + 2 * FP_ONE) : base.y1;
    int32_t ety1 = join_below ? (ty1 + 2 * FP_ONE) : ty1;
    GColor8 wc = lit ? pal->wall_lit : pal->wall_shad;
    draw_quad_aa(fb, bounds, is_8bit,
                 base.x1, base.y0, base.x1, ey1, tx1, ety1, tx1, ty0, wc);
    bool wc_low_contrast = gcolor_equal(wc, pal->bg) ||
                           (pal->has_shadow && gcolor_equal(wc, pal->shadow));
    if (!wc_low_contrast && ext_dy_fp == ext_dx_fp) {
      if (!join_above) {
        stamp_diag_45(fb, bounds, is_8bit, tx1 >> FP_SHIFT, ty0 >> FP_SHIFT, dlen, wc);
      }
      if (!join_below) {
        stamp_diag_45(fb, bounds, is_8bit, tx1 >> FP_SHIFT, ty1 >> FP_SHIFT, dlen, wc);
      }
    }
  }
}

static void apply_slab_wall_shadows(GBitmap *fb, GRect bounds, bool is_8bit,
                                    const SlabFP *all, int count, int idx,
                                    int32_t ext_dx_fp, int32_t ext_dy_fp,
                                    int32_t sdx_fp, int32_t sdy_fp,
                                    const RenderPal *pal) {
  if (!g_settings.wall_shadows || !pal->has_shadow || ext_dy_fp != ext_dx_fp) return;
  int32_t dlen = (-ext_dx_fp) >> FP_SHIFT;
  if (ext_dy_fp < 0 && pal->ly_65k > 0) {
    apply_wall_shadow_south(fb, bounds, is_8bit, all, count, idx,
                            dlen, sdx_fp, sdy_fp, pal->wall_lit, pal->wall_shad);
  }
  if (ext_dx_fp < 0 && pal->lx_65k > 0) {
    apply_wall_shadow_east(fb, bounds, is_8bit, all, count, idx,
                           dlen, sdx_fp, sdy_fp, pal->wall_lit, pal->wall_shad);
  }
}

static void draw_slab_wall_edges(GBitmap *fb, GRect bounds, bool is_8bit,
                                 const SlabFP *all, int count, int idx, uint8_t cm,
                                 int32_t ext_dx_fp, int32_t ext_dy_fp,
                                 const RenderPal *pal) {
  SlabFP base = all[idx];
  int32_t tx0 = base.x0 + ext_dx_fp;
  int32_t ty0 = base.y0 + ext_dy_fp;
  int32_t tx1 = base.x1 + ext_dx_fp;
  int32_t ty1 = base.y1 + ext_dy_fp;
  bool join_left  = (cm & COPLANAR_LEFT)  != 0;
  bool join_above = (cm & COPLANAR_ABOVE) != 0;
  bool join_below = (cm & COPLANAR_BELOW) != 0;

  if (ext_dy_fp < 0) {
    GColor8 wc = (pal->ly_65k > 0) ? pal->wall_lit : pal->wall_shad;
    if (gcolor_equal(wc, pal->bg) || (pal->has_shadow && gcolor_equal(wc, pal->shadow))) {
      int32_t yw_px = base.y1 >> FP_SHIFT;
      int32_t py = yw_px - 1;
      if (is_8bit && py >= 0 && py < bounds.size.h) {
        GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)py);
        int32_t x0_px = base.x0 >> FP_SHIFT;
        int32_t x1_px = base.x1 >> FP_SHIFT;
        for (int32_t x = max_i32(x0_px, row.min_x); x < min_i32(x1_px, row.max_x + 1); x++) {
          if (!is_buried_south(all, count, idx, yw_px, x)) {
            row.data[x] = pal->edge.argb;
          }
        }
      }
      if (!join_left) {
        fb_draw_line_aa(fb, bounds, is_8bit, base.x0 + 8, base.y1 - 8, tx0 + 8, ty1, 16, pal->edge);
      }
    }
  }
  if (ext_dx_fp < 0) {
    GColor8 wc = (pal->lx_65k > 0) ? pal->wall_lit : pal->wall_shad;
    if (gcolor_equal(wc, pal->bg) || (pal->has_shadow && gcolor_equal(wc, pal->shadow))) {
      int32_t xw_px = base.x1 >> FP_SHIFT;
      int32_t px = xw_px - 1;
      if (is_8bit) {
        int32_t y0_px = max_i32(0, base.y0 >> FP_SHIFT);
        int32_t y1_px = min_i32(bounds.size.h, base.y1 >> FP_SHIFT);
        for (int32_t y = y0_px; y < y1_px; y++) {
          GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)y);
          if (px >= row.min_x && px <= row.max_x &&
              !is_buried_east(all, count, idx, xw_px, y)) {
            row.data[px] = pal->edge.argb;
          }
        }
      }
      if (!join_above) {
        // Exact 45 deg top-right miter stopping flush against the lit top face.
        fb_draw_line_aa(fb, bounds, is_8bit, base.x1 - 8, base.y0 + 8, tx1 + 8, ty0 + 16, 16, pal->edge);
      }
      if (!join_below) {
        fb_draw_line_aa(fb, bounds, is_8bit, base.x1 - 8, base.y1 - 8, tx1, ty1 - 8, 16, pal->edge);
      }
    }
  }
}

static void draw_slab_top(GBitmap *fb, GRect bounds, bool is_8bit,
                          SlabFP base, int32_t ext_dx_fp, int32_t ext_dy_fp,
                          GColor8 top_color) {
  int32_t tx0 = base.x0 + ext_dx_fp;
  int32_t ty0 = base.y0 + ext_dy_fp;
  int32_t tx1 = base.x1 + ext_dx_fp;
  int32_t ty1 = base.y1 + ext_dy_fp;
  draw_quad_aa(fb, bounds, is_8bit,
               tx0, ty0, tx1, ty0, tx1, ty1, tx0, ty1, top_color);
}

static void draw_slab_flat(GBitmap *fb, GRect bounds, bool is_8bit,
                           SlabFP s, GColor8 top_color) {
  draw_quad_aa(fb, bounds, is_8bit,
               s.x0, s.y0, s.x1, s.y0, s.x1, s.y1, s.x0, s.y1, top_color);
}

static void draw_rim_ticks(GBitmap *fb, GRect bounds, bool is_8bit, const RenderPal *pal) {
  uint8_t style = g_settings.rim_ticks_style;
  if (style == RIM_TICKS_NONE) return;

  const int32_t cx_fp = DIAL_CX_PX << FP_SHIFT;
  const int32_t cy_fp = DIAL_CY_PX << FP_SHIFT;

  if (style == RIM_TICKS_MARKED) {
    // 60 subtle minute dots around the outer bezel
    for (int i = 0; i < 60; i++) {
      if (i % 5 == 0) continue;
      int32_t angle = (i * TRIG_MAX_ANGLE) / 60;
      int32_t dx, dy;
      clock_trig(angle, &dx, &dy);
      int32_t r_fp = 123 << FP_SHIFT;
      int32_t px = cx_fp + ((r_fp * dx) >> 16);
      int32_t py = cy_fp + ((r_fp * dy) >> 16);
      fb_fill_circle_aa(fb, bounds, is_8bit, px, py, 12, pal->tick);
    }
  }

  for (int i = 0; i < 12; i++) {
    bool is_card = (i % 3 == 0);
    if (style == RIM_TICKS_CARDINAL && is_card) {
      // Cardinal letter replaces tick notch
      continue;
    }
    int32_t angle = (i * TRIG_MAX_ANGLE) / 12;
    int32_t dx, dy;
    clock_trig(angle, &dx, &dy);
    int32_t r_out = 126 << FP_SHIFT;
    int32_t r_in  = (is_card ? 116 : 120) << FP_SHIFT;
    int32_t x0 = cx_fp + ((r_in * dx) >> 16);
    int32_t y0 = cy_fp + ((r_in * dy) >> 16);
    int32_t x1 = cx_fp + ((r_out * dx) >> 16);
    int32_t y1 = cy_fp + ((r_out * dy) >> 16);
    fb_draw_line_aa(fb, bounds, is_8bit, x0, y0, x1, y1, is_card ? 20 : 12, pal->tick);
  }
}

static void draw_compass_letters(GBitmap *fb, GRect bounds, bool is_8bit, const RenderPal *pal) {
  if (g_settings.rim_ticks_style != RIM_TICKS_CARDINAL) return;
  fb_draw_vector_text(fb, bounds, is_8bit, "N", 130,  11, 5, 18, pal->accent);
  fb_draw_vector_text(fb, bounds, is_8bit, "E", 249, 130, 5, 18, pal->tick);
  fb_draw_vector_text(fb, bounds, is_8bit, "S", 130, 249, 5, 18, pal->tick);
  fb_draw_vector_text(fb, bounds, is_8bit, "W",  11, 130, 5, 18, pal->tick);
}

static void draw_body_dot(GBitmap *fb, GRect bounds, bool is_8bit, const RenderPal *pal) {
  if (!g_settings.show_body_dot || !pal->show_dot) return;
  int32_t len_sq = (int32_t)(((int64_t)pal->lx_65k * pal->lx_65k +
                              (int64_t)pal->ly_65k * pal->ly_65k) >> 16);
  // Skip dot if body is directly at zenith
  if (len_sq < 64) return;
  uint32_t len = isqrt_u32((uint32_t)len_sq);
  if (len == 0) return;
  int32_t r_fp = ((g_settings.rim_ticks_style == RIM_TICKS_CARDINAL) ? 109 : 119) << FP_SHIFT;
  int32_t ux_q8 = (pal->lx_65k) / (int32_t)len; // scaled ~256
  int32_t uy_q8 = (pal->ly_65k) / (int32_t)len;
  int32_t px = (DIAL_CX_PX << FP_SHIFT) + ((r_fp * ux_q8) >> 8);
  int32_t py = (DIAL_CY_PX << FP_SHIFT) + ((r_fp * uy_q8) >> 8);
  // Small crisp azimuth ring/disc
  fb_fill_circle_aa(fb, bounds, is_8bit, px, py, 56, pal->bg);
  fb_fill_circle_aa(fb, bounds, is_8bit, px, py, 44, pal->dot_color);
}

static void format_date(const struct tm *tm_local, uint8_t fmt, char *buf, size_t len) {
  static const char *const k_dow[7] = { "SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT" };
  static const char *const k_mon[12] = {
    "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
    "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"
  };
  int wday = clamp_i32(tm_local->tm_wday, 0, 6);
  int mon  = clamp_i32(tm_local->tm_mon, 0, 11);
  int mday = clamp_i32(tm_local->tm_mday, 1, 31);
  switch (fmt) {
    case DATE_DISPLAY_DAY:     snprintf(buf, len, "%d", mday); break;
    case DATE_DISPLAY_DOW_DAY: snprintf(buf, len, "%s %d", k_dow[wday], mday); break;
    case DATE_DISPLAY_MON_DAY: snprintf(buf, len, "%s %d", k_mon[mon], mday); break;
    case DATE_DISPLAY_MD:      snprintf(buf, len, "%d/%d", mon + 1, mday); break;
    case DATE_DISPLAY_DM:      snprintf(buf, len, "%d/%d", mday, mon + 1); break;
    case DATE_DISPLAY_FULL:    snprintf(buf, len, "%s %s %d", k_dow[wday], k_mon[mon], mday); break;
    case DATE_DISPLAY_DOW:     snprintf(buf, len, "%s", k_dow[wday]); break;
    case DATE_DISPLAY_MON:     snprintf(buf, len, "%s", k_mon[mon]); break;
    default: buf[0] = '\0'; break;
  }
}

static void sort_slabs_back_to_front(SlabFP *slabs, int n, int32_t ext_dx_fp) {
  for (int i = 1; i < n; i++) {
    SlabFP key = slabs[i];
    int j = i - 1;
    while (j >= 0) {
      bool swap = false;
      if (slabs[j].y1 > key.y1) {
        swap = true;
      } else if (slabs[j].y1 == key.y1) {
        // Tie-break opposite horizontal extrusion so rear-facing side walls never overlap front slabs
        if (ext_dx_fp <= 0 && slabs[j].x1 < key.x1) swap = true;
        else if (ext_dx_fp > 0 && slabs[j].x0 > key.x0) swap = true;
      }
      if (!swap) break;
      slabs[j + 1] = slabs[j];
      j--;
    }
    slabs[j + 1] = key;
  }
}

void shadow_render_frame(GContext *ctx, GRect bounds, const struct tm *tm_local) {
  if (!tm_local) return;

  SkyState sky;
  const SkyState *sky_ptr = NULL;
  if (g_settings.solar_lighting_mode != SOLAR_LIGHT_OFF) {
    compute_sky_state(tm_local, &sky);
    sky_ptr = &sky;
  }

  RenderPal pal;
  resolve_palette(sky_ptr, &pal);

  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  GRect fb_bounds = gbitmap_get_bounds(fb);
  bool is_8bit = (gbitmap_get_format(fb) == GBitmapFormat8BitCircular ||
                  gbitmap_get_format(fb) == GBitmapFormat8Bit);

  // Pass 0: Clear dial background cleanly
  if (is_8bit) {
    for (int y = 0; y < fb_bounds.size.h; y++) {
      GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)y);
      if (row.max_x >= row.min_x) {
        memset(row.data + row.min_x, pal.bg.argb, (size_t)(row.max_x - row.min_x + 1));
      }
    }
  } else {
    graphics_context_set_fill_color(ctx, pal.bg);
    graphics_fill_rect(ctx, bounds, 0, GCornerNone);
  }

  // Rim ticks & compass markings painted before shadows so shadows sweep across them!
  draw_rim_ticks(fb, fb_bounds, is_8bit, &pal);

  // Format hour & minute digits
  int hour = tm_local->tm_hour;
  if (g_settings.time_mode == TIME_MODE_12H) {
    hour %= 12;
    if (hour == 0) hour = 12;
  }
  int min = tm_local->tm_min;
  int h_tens = hour / 10;
  int h_ones = hour % 10;
  int m_tens = min / 10;
  int m_ones = min % 10;
  bool show_h_tens = g_settings.leading_zero || (h_tens > 0);

  uint8_t dstyle = g_settings.digit_style;
  uint8_t sstyle = g_settings.shadow_style;

  // Build list of base slabs in screen fixed-point coords
  SlabFP slabs[MAX_SLABS];
  int slab_count = 0;
  int32_t ext_dx_fp, ext_dy_fp, height_px, date_y_px;

  if (dstyle == DIGIT_STYLE_SINGLE_ROW) {
    // Tall architectural skyline: 4 x 38x84 digits with center colon cubes
    int32_t dw = 38, dh = 84, igap = 8, cgap = 20;
    int32_t total_w = dw * 4 + igap * 2 + cgap; // 188 px
    int32_t start_x = DIAL_CX_PX - total_w / 2; // 36 px
    int32_t start_y = DIAL_CY_PX - dh / 2 + 6;  // 94 px (centered visually with upward extrusion)
    if (show_h_tens) {
      add_digit_slabs(h_tens, start_x, start_y, dw, dh, slabs, &slab_count);
    }
    add_digit_slabs(h_ones, start_x + dw + igap, start_y, dw, dh, slabs, &slab_count);
    // Tiny monolith colon cubes
    int32_t cx_col = start_x + dw * 2 + igap + cgap / 2 - 3;
    if (slab_count + 2 <= MAX_SLABS) {
      slabs[slab_count++] = (SlabFP){
        .x0 = cx_col << FP_SHIFT, .y0 = (start_y + 24) << FP_SHIFT,
        .x1 = (cx_col + 6) << FP_SHIFT, .y1 = (start_y + 32) << FP_SHIFT,
      };
      slabs[slab_count++] = (SlabFP){
        .x0 = cx_col << FP_SHIFT, .y0 = (start_y + 52) << FP_SHIFT,
        .x1 = (cx_col + 6) << FP_SHIFT, .y1 = (start_y + 60) << FP_SHIFT,
      };
    }
    add_digit_slabs(m_tens, start_x + dw * 2 + igap + cgap, start_y, dw, dh, slabs, &slab_count);
    add_digit_slabs(m_ones, start_x + dw * 3 + igap * 2 + cgap, start_y, dw, dh, slabs, &slab_count);
    ext_dx_fp = -(5 << FP_SHIFT);
    ext_dy_fp = -(5 << FP_SHIFT);
    height_px = 16;
    date_y_px = 212;
  } else {
    // Stacked Brutalist Slabs (exact 45 deg cabinet extrusion)
    int32_t dw = 58;
    int32_t dh = 66;
    int32_t hgap = 14, vgap = 16;
    int32_t row_w = dw * 2 + hgap;
    int32_t left_x = DIAL_CX_PX - row_w / 2;
    int32_t total_h = dh * 2 + vgap;
    int32_t top_y = DIAL_CY_PX - total_h / 2 + 4;
    if (show_h_tens) {
      add_digit_slabs(h_tens, left_x, top_y, dw, dh, slabs, &slab_count);
    }
    add_digit_slabs(h_ones, left_x + dw + hgap, top_y, dw, dh, slabs, &slab_count);
    add_digit_slabs(m_tens, left_x, top_y + dh + vgap, dw, dh, slabs, &slab_count);
    add_digit_slabs(m_ones, left_x + dw + hgap, top_y + dh + vgap, dw, dh, slabs, &slab_count);
    ext_dx_fp = -(6 << FP_SHIFT);
    ext_dy_fp = -(6 << FP_SHIFT);
    height_px = 14;
    date_y_px = 228;
  }

  // Sort back-to-front so nearer/lower monoliths occlude rear walls cleanly
  sort_slabs_back_to_front(slabs, slab_count, ext_dx_fp);

  // Compute swept shadow vector (-lx, -ly) * height * cot(alt)
  int32_t sdx_fp = 0, sdy_fp = 0;
  if (pal.has_shadow) {
    int32_t sin_a = clamp_i32(pal.sin_alt_65k, 0, 65536);
    int64_t rem = (int64_t)65536 * 65536 - (int64_t)sin_a * sin_a;
    if (rem < 0) rem = 0;
    // isqrt(rem) via >> 8 so value fits uint32_t (max 4096^2 << 8 = 2^32 - 1)
    uint32_t cos_q12 = isqrt_u32((uint32_t)(rem >> 8)); // scaled 65536 / 16 = 4096
    int32_t cos_a = (int32_t)(cos_q12 << 4);
    int32_t safe_sin = max_i32(sin_a, 10500);
    int32_t scale_pct = 100;
    int32_t max_len = 80 << FP_SHIFT;
    if (g_settings.shadow_scale == SHADOW_SCALE_TALL) {
      scale_pct = 160;
      max_len = 110 << FP_SHIFT;
    } else if (g_settings.shadow_scale == SHADOW_SCALE_DRAMATIC) {
      scale_pct = 240;
      max_len = 135 << FP_SHIFT;
    }
    int32_t scaled_h_fp = ((height_px << FP_SHIFT) * scale_pct) / 100;
    int32_t len_fp = (int32_t)(((int64_t)scaled_h_fp * cos_a) / safe_sin);
    int32_t min_len = (sstyle == SHADOW_STYLE_FLAT) ? (5 << FP_SHIFT) : (4 << FP_SHIFT);
    len_fp = clamp_i32(len_fp, min_len, max_len);

    // Flatten slightly for crisp graphic flat-drop mode
    if (sstyle == SHADOW_STYLE_FLAT) {
      len_fp = clamp_i32((len_fp * 55) / 100, 5 << FP_SHIFT, (max_len * 45) / 100);
    }

    int32_t horiz_len = (int32_t)(isqrt_u32((uint32_t)(((int64_t)pal.lx_65k * pal.lx_65k +
                                                        (int64_t)pal.ly_65k * pal.ly_65k) >> 8)) << 4);
    if (horiz_len > 256) {
      sdx_fp = (int32_t)(((int64_t)(-pal.lx_65k) * len_fp) / horiz_len);
      sdy_fp = (int32_t)(((int64_t)(-pal.ly_65k) * len_fp) / horiz_len);
    } else {
      sdx_fp = 0;
      sdy_fp = -min_len;
    }

    // Pass 1 (optional penumbra): capped 3-ring IGN gradient (25% -> 50% -> 75%)
    // so giant shadows never grow a huge flat apron or directional dither bands.
    if (sstyle == SHADOW_STYLE_PENUMBRA) {
      int32_t step_fp = clamp_i32(len_fp / 10, 12, 40);     // 0.75..2.5 px per ring (max 7.5 px total)
      int32_t pad_step_fp = clamp_i32(len_fp / 14, 10, 28); // 0.625..1.75 px pad per ring (max 5.25 px)
      int32_t ux_fp = 0, uy_fp = -step_fp;
      if (horiz_len > 256) {
        ux_fp = (int32_t)(((int64_t)(-pal.lx_65k) * step_fp) / horiz_len);
        uy_fp = (int32_t)(((int64_t)(-pal.ly_65k) * step_fp) / horiz_len);
      }
      static const uint8_t k_thresh[3] = { 4, 8, 12 }; // 25%, 50%, 75% (outer -> inner)
      for (int r = 3; r >= 1; r--) {
        int32_t pdx = sdx_fp + ux_fp * r;
        int32_t pdy = sdy_fp + uy_fp * r;
        int32_t pad = pad_step_fp * r;
        uint8_t th = k_thresh[3 - r];
        for (int i = 0; i < slab_count; i++) {
          fill_swept_shadow(fb, fb_bounds, is_8bit, slabs[i], pdx, pdy, pad,
                            pal.bg, pal.shadow, th);
        }
      }
    }

    // Pass 2: crisp seamless core umbra (100%, non-stacking so overlapping prisms stay uniform!)
    for (int i = 0; i < slab_count; i++) {
      fill_swept_shadow(fb, fb_bounds, is_8bit, slabs[i], sdx_fp, sdy_fp, 0,
                        pal.bg, pal.shadow, 16);
    }
  }

  // Pass 3: Monolith slabs (all side walls BEFORE all top faces so rear walls
  // never slice across neighboring top faces!)
  if (sstyle == SHADOW_STYLE_FLAT) {
    for (int i = 0; i < slab_count; i++) {
      draw_slab_flat(fb, fb_bounds, is_8bit, slabs[i], pal.top);
    }
  } else {
    // True Swept Extruded Volume: all solid walls first, then wall shadows,
    // then low-contrast edges, then all top faces (prevents coplanar AA seam blends).
    uint8_t cm[MAX_SLABS];
    for (int i = 0; i < slab_count; i++) {
      cm[i] = coplanar_mask(slabs, slab_count, i);
      draw_slab_walls(fb, fb_bounds, is_8bit, slabs, i, cm[i], ext_dx_fp, ext_dy_fp, &pal);
    }
    if (g_settings.wall_shadows && pal.has_shadow && ext_dy_fp == ext_dx_fp &&
        !gcolor_equal(pal.wall_lit, pal.wall_shad)) {
      for (int i = 0; i < slab_count; i++) {
        apply_slab_wall_shadows(fb, fb_bounds, is_8bit, slabs, slab_count, i, ext_dx_fp, ext_dy_fp,
                                sdx_fp, sdy_fp, &pal);
      }
    }
    for (int i = 0; i < slab_count; i++) {
      draw_slab_wall_edges(fb, fb_bounds, is_8bit, slabs, slab_count, i, cm[i], ext_dx_fp, ext_dy_fp, &pal);
    }
    for (int i = 0; i < slab_count; i++) {
      draw_slab_top(fb, fb_bounds, is_8bit, slabs[i], ext_dx_fp, ext_dy_fp, pal.top);
    }
  }

  // Pass 4: Compass letters (above shadows so thin strokes never clip), azimuth dot & date
  draw_compass_letters(fb, fb_bounds, is_8bit, &pal);
  draw_body_dot(fb, fb_bounds, is_8bit, &pal);

  if (g_settings.date_display != DATE_DISPLAY_NONE) {
    char date_buf[24];
    format_date(tm_local, g_settings.date_display, date_buf, sizeof(date_buf));
    if (date_buf[0] != '\0') {
      int32_t dy = (g_settings.rim_ticks_style == RIM_TICKS_CARDINAL &&
                    dstyle != DIGIT_STYLE_SINGLE_ROW) ? 226 : date_y_px;
      fb_draw_vector_text(fb, fb_bounds, is_8bit, date_buf, DIAL_CX_PX, dy, 5, 16, pal.text);
    }
  }

  graphics_release_frame_buffer(ctx, fb);
}
