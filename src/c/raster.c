#include "app_state.h"
#include "raster.h"

GColor8 dim_gcolor(GColor8 c, int steps, bool keep_hue) {
  if (steps <= 0) return c;
  int r = max_i32(0, (int32_t)c.r - steps);
  int g = max_i32(0, (int32_t)c.g - steps);
  int b = max_i32(0, (int32_t)c.b - steps);
  if (keep_hue && (r + g + b) == 0 && (c.r + c.g + c.b) > 0) {
    uint8_t mx = max_i32(max_i32(c.r, c.g), c.b);
    if (c.r == mx) r = 1;
    if (c.g == mx) g = 1;
    if (c.b == mx) b = 1;
  }
  return (GColor8){ .a = 3, .r = (uint8_t)r, .g = (uint8_t)g, .b = (uint8_t)b };
}

static inline GColor8 blend_gcolor8(GColor8 dst, GColor8 src, int32_t cov) {
  return (GColor8){
    .a = 3,
    .r = (uint8_t)((dst.r * (16 - cov) + src.r * cov + 8) >> 4),
    .g = (uint8_t)((dst.g * (16 - cov) + src.g * cov + 8) >> 4),
    .b = (uint8_t)((dst.b * (16 - cov) + src.b * cov + 8) >> 4),
  };
}

static inline void put_pixel_aa(GBitmapDataRowInfo row_info, int32_t x,
                                GColor8 src, int32_t cov, bool is_8bit) {
  if (cov <= 0) return;
  if (is_8bit) {
    if (cov >= 16) {
      row_info.data[x] = src.argb;
    } else {
      GColor8 dst = { .argb = row_info.data[x] };
      row_info.data[x] = blend_gcolor8(dst, src, cov).argb;
    }
  } else if (cov >= 8) {
    uint8_t mask = (uint8_t)(1 << (x & 7));
    if (src.r + src.g + src.b >= 5) {
      row_info.data[x >> 3] |= mask;
    } else {
      row_info.data[x >> 3] &= (uint8_t)(~mask);
    }
  }
}

static inline int32_t cov_from_dist(int32_t d, int32_t outer_r, int32_t aa_span, bool span_is_16) {
  return span_is_16 ? clamp_i32(outer_r - d, 0, 16)
                    : clamp_i32(((outer_r - d) * 16 + aa_span / 2) / aa_span, 0, 16);
}

static inline int32_t cov_from_dist_sq(int32_t dsq, int32_t inner_sq, int32_t outer_sq,
                                       int32_t outer_r, int32_t aa_span, bool span_is_16) {
  if (dsq >= outer_sq) return 0;
  if (dsq <= inner_sq) return 16;
  return cov_from_dist((int32_t)isqrt_u32((uint32_t)dsq), outer_r, aa_span, span_is_16);
}

typedef struct {
  int32_t a, b, c;
  int32_t half_band; // 8 * len (0.5 px feather on each side)
  uint32_t inv_len_q16;
} EdgeEq;

static void init_edge(EdgeEq *e, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t sign) {
  int32_t a = (y0 - y1) * sign;
  int32_t b = (x1 - x0) * sign;
  int32_t c = -(a * x0 + b * y0);
  int32_t len = (int32_t)isqrt_u32((uint32_t)(a * a + b * b));
  if (len < 1) len = 1;
  e->a = a;
  e->b = b;
  e->c = c;
  e->half_band = 8 * len;
  e->inv_len_q16 = (1U << 16) / (uint32_t)len;
}

static inline int32_t floor_div_pos(int32_t num, int32_t den) {
  int32_t q = num / den;
  return (num % den < 0) ? (q - 1) : q;
}

static inline int32_t ceil_div_pos(int32_t num, int32_t den) {
  int32_t q = num / den;
  return (num % den > 0) ? (q + 1) : q;
}

// Jimenez Interleaved Gradient Noise (pure integer 16-bit, zero float, zero table).
// Eliminates both horizontal zebra stripes (th=4) and 45-degree railroad tracks (th=8)
// caused by standard 4x4 Bayer matrices on axis-aligned and diagonal shadow edges.
static inline uint8_t dither_rank16(int32_t x, int32_t y) {
  uint32_t h = (uint32_t)(x * 4398 + y * 383) & 0xFFFFU;
  return (uint8_t)(((h * 53U) & 0xFFFFU) >> 12);
}

// dither_thresh == 0 selects solid fill; 1..16 selects non-stacking cast shadow with IGN dither.
static inline uint8_t shade_pixel_argb(uint8_t dst_argb, int32_t x, int32_t y,
                                       GColor8 bg, GColor8 color, uint8_t dither_thresh) {
  if (dither_thresh < 16 && dither_rank16(x, y) >= dither_thresh) {
    return dst_argb;
  }
  GColor8 dst = { .argb = dst_argb };
  if (dst.argb == color.argb || dst.argb == bg.argb) {
    return color.argb;
  }
  return dim_gcolor(dst, 1, true).argb;
}

static void eval_poly_aa_pixel(GBitmapDataRowInfo row_info, int32_t x, int32_t y,
                               const EdgeEq *edges, const int32_t *vals, int active,
                               GColor8 bg, GColor8 color, bool is_8bit, uint8_t dither_thresh) {
  int32_t cov = 16;
  for (int e = 0; e < active; e++) {
    int32_t v = vals[e];
    int32_t hb = edges[e].half_band;
    if (v <= -hb) return;
    if (v < hb) {
      int32_t ce = (int32_t)((((uint32_t)(v + hb) * edges[e].inv_len_q16) + 32768U) >> 16);
      if (ce < cov) cov = ce;
    }
  }
  if (cov <= 0) return;
  if (dither_thresh > 0 && is_8bit) {
    GColor8 dst = { .argb = row_info.data[x] };
    if (dither_thresh < 16) {
      if (cov >= 8) {
        row_info.data[x] = shade_pixel_argb(dst.argb, x, y, bg, color, dither_thresh);
      }
    } else {
      GColor8 tgt = { .argb = shade_pixel_argb(dst.argb, x, y, bg, color, 16) };
      row_info.data[x] = (cov >= 16) ? tgt.argb : blend_gcolor8(dst, tgt, cov).argb;
    }
  } else {
    put_pixel_aa(row_info, x, color, cov, is_8bit);
  }
}

static void fill_poly_aa_span(GBitmapDataRowInfo row_info, int32_t x_from, int32_t x_to, int32_t y,
                              int32_t *v_cur_x, const EdgeEq *edges, int32_t *vals,
                              const int32_t *steps, int active,
                              GColor8 bg, GColor8 color, bool is_8bit, uint8_t dither_thresh) {
  if (x_from > x_to) return;
  int32_t dx = x_from - *v_cur_x;
  if (dx != 0) {
    for (int e = 0; e < active; e++) vals[e] += dx * steps[e];
  }
  for (int32_t x = x_from; x <= x_to; x++) {
    eval_poly_aa_pixel(row_info, x, y, edges, vals, active, bg, color, is_8bit, dither_thresh);
    for (int e = 0; e < active; e++) vals[e] += steps[e];
  }
  *v_cur_x = x_to + 1;
}

static void rasterize_convex_poly_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                                     const int32_t *xs_fp, const int32_t *ys_fp, int n,
                                     GColor8 bg, GColor8 color, uint8_t dither_thresh) {
  if (n < 3 || n > 12) return;

  int64_t area2 = 0;
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    area2 += (int64_t)xs_fp[i] * ys_fp[j] - (int64_t)ys_fp[i] * xs_fp[j];
  }
  if (area2 == 0) return;
  int32_t sign = (area2 > 0) ? 1 : -1;

  EdgeEq edges[12];
  int active = 0;
  int32_t bmin_x = xs_fp[0], bmax_x = xs_fp[0];
  int32_t bmin_y = ys_fp[0], bmax_y = ys_fp[0];

  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    int32_t x0 = xs_fp[i], y0 = ys_fp[i];
    int32_t x1 = xs_fp[j], y1 = ys_fp[j];
    if (x0 < bmin_x) bmin_x = x0;
    if (x0 > bmax_x) bmax_x = x0;
    if (y0 < bmin_y) bmin_y = y0;
    if (y0 > bmax_y) bmax_y = y0;
    if (x1 == x0 && y1 == y0) continue;
    init_edge(&edges[active++], x0, y0, x1, y1, sign);
  }
  if (active < 3) return;

  int32_t min_x = max_i32(0, (bmin_x - 16) >> FP_SHIFT);
  int32_t max_x = min_i32(fb_bounds.size.w - 1, (bmax_x + 31) >> FP_SHIFT);
  int32_t min_y = max_i32(0, (bmin_y - 16) >> FP_SHIFT);
  int32_t max_y = min_i32(fb_bounds.size.h - 1, (bmax_y + 31) >> FP_SHIFT);
  if (min_x > max_x || min_y > max_y) return;

  int32_t vals[12];
  int32_t steps[12];
  for (int e = 0; e < active; e++) {
    steps[e] = edges[e].a << FP_SHIFT;
  }

  for (int32_t y = min_y; y <= max_y; y++) {
    GBitmapDataRowInfo row_info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    int32_t rx0 = max_i32(min_x, (int32_t)row_info.min_x);
    int32_t rx1 = min_i32(max_x, (int32_t)row_info.max_x);
    if (rx0 > rx1) continue;

    int32_t py = (y << FP_SHIFT) + 8;
    int32_t px0 = (rx0 << FP_SHIFT) + 8;
    int32_t span_lo = rx0, span_hi = rx1;
    int32_t in_lo = rx0, in_hi = rx1;
    bool row_empty = false;
    bool row_has_partial = false;

    for (int e = 0; e < active; e++) {
      int32_t v0 = edges[e].a * px0 + edges[e].b * py + edges[e].c;
      int32_t hb = edges[e].half_band;
      int32_t st = steps[e];
      vals[e] = v0;
      if (st == 0) {
        if (v0 <= -hb) { row_empty = true; break; }
        if (v0 < hb) row_has_partial = true;
      } else if (st > 0) {
        int32_t elo = rx0 + ceil_div_pos(-hb - v0 + 1, st);
        int32_t ehi = rx0 + ceil_div_pos( hb - v0,     st);
        if (elo > span_lo) span_lo = elo;
        if (ehi > in_lo)   in_lo   = ehi;
      } else {
        int32_t ast = -st;
        int32_t ehi = rx0 + floor_div_pos(v0 + hb - 1, ast);
        int32_t elo = rx0 + floor_div_pos(v0 - hb,     ast);
        if (ehi < span_hi) span_hi = ehi;
        if (elo < in_hi)   in_hi   = elo;
      }
    }
    if (row_empty || span_lo > span_hi) continue;

    int32_t v_cur_x = rx0;
    if (is_8bit && !row_has_partial && in_lo <= in_hi) {
      fill_poly_aa_span(row_info, span_lo, min_i32(span_hi, in_lo - 1), y,
                        &v_cur_x, edges, vals, steps, active, bg, color, true, dither_thresh);
      if (dither_thresh > 0) {
        for (int32_t x = in_lo; x <= in_hi; x++) {
          row_info.data[x] = shade_pixel_argb(row_info.data[x], x, y, bg, color, dither_thresh);
        }
      } else {
        memset(row_info.data + in_lo, color.argb, (size_t)(in_hi - in_lo + 1));
      }
      fill_poly_aa_span(row_info, max_i32(span_lo, in_hi + 1), span_hi, y,
                        &v_cur_x, edges, vals, steps, active, bg, color, true, dither_thresh);
    } else {
      fill_poly_aa_span(row_info, span_lo, span_hi, y,
                        &v_cur_x, edges, vals, steps, active, bg, color, is_8bit, dither_thresh);
    }
  }
}

void fb_fill_convex_poly_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                            const int32_t *xs_fp, const int32_t *ys_fp, int n,
                            GColor8 color) {
  rasterize_convex_poly_aa(fb, fb_bounds, is_8bit, xs_fp, ys_fp, n, GColorBlack, color, 0);
}

void fb_fill_cast_shadow_poly_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                                 const int32_t *xs_fp, const int32_t *ys_fp, int n,
                                 GColor8 bg_color, GColor8 shadow_color, uint8_t dither_thresh) {
  if (dither_thresh == 0) return;
  rasterize_convex_poly_aa(fb, fb_bounds, is_8bit, xs_fp, ys_fp, n, bg_color, shadow_color, dither_thresh);
}

void fb_draw_line_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                     int32_t x0_fp, int32_t y0_fp,
                     int32_t x1_fp, int32_t y1_fp,
                     int32_t stroke_w_fp, GColor8 color) {
  int32_t dx = x1_fp - x0_fp;
  int32_t dy = y1_fp - y0_fp;
  int32_t len_sq = dx * dx + dy * dy;
  int32_t len = (len_sq > 0) ? (int32_t)isqrt_u32((uint32_t)len_sq) : 0;
  uint32_t inv_len_q16 = (len > 0) ? (uint32_t)((1U << 16) / (uint32_t)len) : 0;

  int32_t half_w = stroke_w_fp / 2;
  int32_t inner_r = max_i32(0, half_w - 8);
  int32_t outer_r = half_w + 8;
  int32_t inner_sq = inner_r * inner_r;
  int32_t outer_sq = outer_r * outer_r;
  int32_t inner_limit = inner_r * len;
  int32_t outer_limit = outer_r * len;
  int32_t aa_span = max_i32(1, outer_r - inner_r);
  const bool span_is_16 = (aa_span == 16);

  int32_t min_x = max_i32(0, (min_i32(x0_fp, x1_fp) - outer_r) >> FP_SHIFT);
  int32_t max_x = min_i32(fb_bounds.size.w - 1, (max_i32(x0_fp, x1_fp) + outer_r + 15) >> FP_SHIFT);
  int32_t min_y = max_i32(0, (min_i32(y0_fp, y1_fp) - outer_r) >> FP_SHIFT);
  int32_t max_y = min_i32(fb_bounds.size.h - 1, (max_i32(y0_fp, y1_fp) + outer_r + 15) >> FP_SHIFT);
  if (min_x > max_x || min_y > max_y) return;

  const int32_t dot_step = dx << FP_SHIFT;
  const int32_t perp_step = dy << FP_SHIFT;
  const int32_t y_top = (y0_fp <= y1_fp) ? y0_fp : y1_fp;
  const int32_t y_bot = (y0_fp <= y1_fp) ? y1_fp : y0_fp;
  const int32_t abs_dy = (dy < 0) ? -dy : dy;

  for (int32_t y = min_y; y <= max_y; y++) {
    GBitmapDataRowInfo row_info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    int32_t rx0 = max_i32(min_x, (int32_t)row_info.min_x);
    int32_t rx1 = min_i32(max_x, (int32_t)row_info.max_x);
    int32_t py = (y << FP_SHIFT) + 8;

    // Exact conservative capsule x-span on scanline `py`: every point within `outer_r`
    // of segment AB has its closest point Q in y ∈ [max(y_top, py-r), min(y_bot, py+r)].
    if (abs_dy > 0) {
      int32_t qy0 = max_i32(y_top, py - outer_r);
      int32_t qy1 = min_i32(y_bot, py + outer_r);
      int32_t qx0 = x0_fp + (((qy0 - y0_fp) * dx) / dy);
      int32_t qx1 = x0_fp + (((qy1 - y0_fp) * dx) / dy);
      int32_t lo_x = min_i32(qx0, qx1) - outer_r - 1;
      int32_t hi_x = max_i32(qx0, qx1) + outer_r + 1;
      rx0 = max_i32(rx0, lo_x >> FP_SHIFT);
      rx1 = min_i32(rx1, (hi_x + 15) >> FP_SHIFT);
    }
    if (rx0 > rx1) continue;

    int32_t rel_y0 = py - y0_fp;
    int32_t rel_x0 = ((rx0 << FP_SHIFT) + 8) - x0_fp;
    int32_t dot = rel_x0 * dx + rel_y0 * dy;
    int32_t perp_s = rel_x0 * dy - rel_y0 * dx;

    for (int32_t x = rx0; x <= rx1; x++) {
      int32_t cov;
      if (len <= 0 || dot <= 0) {
        cov = cov_from_dist_sq(rel_x0 * rel_x0 + rel_y0 * rel_y0,
                               inner_sq, outer_sq, outer_r, aa_span, span_is_16);
      } else if (dot >= len_sq) {
        int32_t rx = rel_x0 - dx;
        int32_t ry = rel_y0 - dy;
        cov = cov_from_dist_sq(rx * rx + ry * ry,
                               inner_sq, outer_sq, outer_r, aa_span, span_is_16);
      } else {
        int32_t perp = (perp_s < 0) ? -perp_s : perp_s;
        if (perp < outer_limit) {
          cov = (perp <= inner_limit)
            ? 16
            : cov_from_dist((int32_t)((((uint32_t)perp * inv_len_q16) + 32768U) >> 16),
                            outer_r, aa_span, span_is_16);
        } else {
          cov = 0;
        }
      }

      if (cov > 0) {
        put_pixel_aa(row_info, x, color, cov, is_8bit);
      }
      rel_x0 += FP_ONE;
      dot += dot_step;
      perp_s += perp_step;
    }
  }
}

void fb_fill_circle_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                       int32_t cx_fp, int32_t cy_fp,
                       int32_t r_fp, GColor8 color) {
  int32_t inner_r = max_i32(0, r_fp - 8);
  int32_t outer_r = r_fp + 8;
  int32_t inner_sq = inner_r * inner_r;
  int32_t outer_sq = outer_r * outer_r;
  int32_t aa_span = max_i32(1, outer_r - inner_r);
  const bool span_is_16 = (aa_span == 16);

  int32_t min_x = max_i32(0, (cx_fp - outer_r) >> FP_SHIFT);
  int32_t max_x = min_i32(fb_bounds.size.w - 1, (cx_fp + outer_r + 15) >> FP_SHIFT);
  int32_t min_y = max_i32(0, (cy_fp - outer_r) >> FP_SHIFT);
  int32_t max_y = min_i32(fb_bounds.size.h - 1, (cy_fp + outer_r + 15) >> FP_SHIFT);
  if (min_x > max_x || min_y > max_y) return;

  for (int32_t y = min_y; y <= max_y; y++) {
    GBitmapDataRowInfo row_info = gbitmap_get_data_row_info(fb, (uint16_t)y);
    int32_t rx0 = max_i32(min_x, (int32_t)row_info.min_x);
    int32_t rx1 = min_i32(max_x, (int32_t)row_info.max_x);
    int32_t dy = ((y << FP_SHIFT) + 8) - cy_fp;
    int32_t dy_sq = dy * dy;

    for (int32_t x = rx0; x <= rx1; x++) {
      int32_t dx = ((x << FP_SHIFT) + 8) - cx_fp;
      int32_t cov = cov_from_dist_sq(dx * dx + dy_sq,
                                     inner_sq, outer_sq, outer_r, aa_span, span_is_16);
      if (cov > 0) {
        put_pixel_aa(row_info, x, color, cov, is_8bit);
      }
    }
  }
}

typedef struct {
  int8_t x0, y0, x1, y1;
} VecStroke;

static const VecStroke k_v0[] = {
  {-3,-8, 3,-8}, { 3,-8, 5,-5}, { 5,-5, 5, 5}, { 5, 5, 3, 8},
  { 3, 8,-3, 8}, {-3, 8,-5, 5}, {-5, 5,-5,-5}, {-5,-5,-3,-8}, {127,0,0,0}
};
static const VecStroke k_v1[] = {
  {-3,-5, 1,-8}, { 1,-8, 1, 8}, {-3, 8, 4, 8}, {127,0,0,0}
};
static const VecStroke k_v2[] = {
  {-5,-5,-2,-8}, {-2,-8, 2,-8}, { 2,-8, 5,-5}, { 5,-5, 5,-2},
  { 5,-2,-5, 8}, {-5, 8, 5, 8}, {127,0,0,0}
};
static const VecStroke k_v3[] = {
  {-5,-6,-2,-8}, {-2,-8, 2,-8}, { 2,-8, 5,-5}, { 5,-5, 5,-2},
  { 5,-2, 2, 0}, {-1, 0, 2, 0}, { 2, 0, 5, 2}, { 5, 2, 5, 5},
  { 5, 5, 2, 8}, { 2, 8,-2, 8}, {-2, 8,-5, 6}, {127,0,0,0}
};
static const VecStroke k_v4[] = {
  { 3, 8, 3,-8}, { 3,-8,-5, 3}, {-5, 3, 5, 3}, {127,0,0,0}
};
static const VecStroke k_v5[] = {
  { 5,-8,-4,-8}, {-4,-8,-4, 0}, {-4, 0, 2, 0}, { 2, 0, 5, 2},
  { 5, 2, 5, 5}, { 5, 5, 2, 8}, { 2, 8,-2, 8}, {-2, 8,-5, 6}, {127,0,0,0}
};
static const VecStroke k_v6[] = {
  { 4,-7, 1,-8}, { 1,-8,-2,-8}, {-2,-8,-5,-4}, {-5,-4,-5, 5},
  {-5, 5,-2, 8}, {-2, 8, 2, 8}, { 2, 8, 5, 5}, { 5, 5, 5, 2},
  { 5, 2, 2, 0}, { 2, 0,-5, 0}, {127,0,0,0}
};
static const VecStroke k_v7[] = {
  {-5,-8, 5,-8}, { 5,-8,-1, 8}, {127,0,0,0}
};
static const VecStroke k_v8[] = {
  {-2,-8, 2,-8}, { 2,-8, 5,-5}, { 5,-5, 5,-2}, { 5,-2, 2, 0},
  { 2, 0,-2, 0}, {-2, 0,-5,-2}, {-5,-2,-5,-5}, {-5,-5,-2,-8},
  {-2, 0,-5, 2}, {-5, 2,-5, 5}, {-5, 5,-2, 8}, {-2, 8, 2, 8},
  { 2, 8, 5, 5}, { 5, 5, 5, 2}, { 5, 2, 2, 0}, {127,0,0,0}
};
static const VecStroke k_v9[] = {
  {-4, 7,-1, 8}, {-1, 8, 2, 8}, { 2, 8, 5, 4}, { 5, 4, 5,-5},
  { 5,-5, 2,-8}, { 2,-8,-2,-8}, {-2,-8,-5,-5}, {-5,-5,-5,-2},
  {-5,-2,-2, 0}, {-2, 0, 5, 0}, {127,0,0,0}
};
static const VecStroke *const k_vdigits[10] = {
  k_v0, k_v1, k_v2, k_v3, k_v4, k_v5, k_v6, k_v7, k_v8, k_v9
};

// Compact uppercase strokes for JAN..DEC, SUN..SAT, and '/' (reusing k_v0 for 'O').
static const VecStroke k_lA[] = { {-5,8, 0,-8}, {0,-8, 5,8}, {-3,2, 3,2}, {127,0,0,0} };
static const VecStroke k_lB[] = {
  {-4,8,-4,-8}, {-4,-8,3,-8}, {3,-8,4,-4}, {4,-4,2,0},
  {-4,0,3,0}, {3,0,5,4}, {5,4,3,8}, {3,8,-4,8}, {127,0,0,0}
};
static const VecStroke k_lC[] = {
  {5,-5,2,-8}, {2,-8,-2,-8}, {-2,-8,-5,-5}, {-5,-5,-5,5},
  {-5,5,-2,8}, {-2,8,2,8}, {2,8,5,5}, {127,0,0,0}
};
static const VecStroke k_lD[] = {
  {-4,8,-4,-8}, {-4,-8,1,-8}, {1,-8,5,-4}, {5,-4,5,4}, {5,4,1,8}, {1,8,-4,8}, {127,0,0,0}
};
static const VecStroke k_lE[] = { {4,-8,-4,-8}, {-4,-8,-4,8}, {-4,8,4,8}, {-4,0,2,0}, {127,0,0,0} };
static const VecStroke k_lF[] = { {4,-8,-4,-8}, {-4,-8,-4,8}, {-4,0,2,0}, {127,0,0,0} };
static const VecStroke k_lG[] = {
  {5,-5,2,-8}, {2,-8,-2,-8}, {-2,-8,-5,-5}, {-5,-5,-5,5},
  {-5,5,-2,8}, {-2,8,3,8}, {3,8,5,5}, {5,5,5,1}, {5,1,1,1}, {127,0,0,0}
};
static const VecStroke k_lH[] = { {-4,-8,-4,8}, {4,-8,4,8}, {-4,0,4,0}, {127,0,0,0} };
static const VecStroke k_lI[] = { {0,-8,0,8}, {-3,-8,3,-8}, {-3,8,3,8}, {127,0,0,0} };
static const VecStroke k_lJ[] = { {4,-8,4,5}, {4,5,1,8}, {1,8,-2,8}, {-2,8,-4,5}, {127,0,0,0} };
static const VecStroke k_lL[] = { {-4,-8,-4,8}, {-4,8,4,8}, {127,0,0,0} };
static const VecStroke k_lM[] = { {-5,8,-5,-8}, {-5,-8,0,1}, {0,1,5,-8}, {5,-8,5,8}, {127,0,0,0} };
static const VecStroke k_lN[] = { {-4,8,-4,-8}, {-4,-8,4,8}, {4,8,4,-8}, {127,0,0,0} };
static const VecStroke k_lP[] = {
  {-4,8,-4,-8}, {-4,-8,2,-8}, {2,-8,5,-5}, {5,-5,5,-2}, {5,-2,2,1}, {2,1,-4,1}, {127,0,0,0}
};
static const VecStroke k_lR[] = {
  {-4,8,-4,-8}, {-4,-8,2,-8}, {2,-8,5,-5}, {5,-5,5,-2}, {5,-2,2,1}, {2,1,-4,1}, {1,1,5,8}, {127,0,0,0}
};
static const VecStroke k_lS[] = {
  {4,-6,1,-8}, {1,-8,-2,-8}, {-2,-8,-5,-5}, {-5,-5,-5,-2},
  {-5,-2,5,2}, {5,2,5,5}, {5,5,2,8}, {2,8,-2,8}, {-2,8,-5,6}, {127,0,0,0}
};
static const VecStroke k_lT[] = { {-5,-8,5,-8}, {0,-8,0,8}, {127,0,0,0} };
static const VecStroke k_lU[] = {
  {-4,-8,-4,5}, {-4,5,-1,8}, {-1,8,1,8}, {1,8,4,5}, {4,5,4,-8}, {127,0,0,0}
};
static const VecStroke k_lV[] = { {-5,-8,0,8}, {0,8,5,-8}, {127,0,0,0} };
static const VecStroke k_lW[] = { {-5,-8,-3,8}, {-3,8,0,-1}, {0,-1,3,8}, {3,8,5,-8}, {127,0,0,0} };
static const VecStroke k_lY[] = { {-5,-8,0,0}, {5,-8,0,0}, {0,0,0,8}, {127,0,0,0} };
static const VecStroke k_pSlash[] = { {-4,7,4,-7}, {127,0,0,0} };

static const VecStroke *glyph_strokes(char ch) {
  if (ch >= '0' && ch <= '9') return k_vdigits[ch - '0'];
  switch (ch) {
    case 'A': return k_lA; case 'B': return k_lB; case 'C': return k_lC;
    case 'D': return k_lD; case 'E': return k_lE; case 'F': return k_lF;
    case 'G': return k_lG; case 'H': return k_lH; case 'I': return k_lI;
    case 'J': return k_lJ; case 'L': return k_lL; case 'M': return k_lM;
    case 'N': return k_lN; case 'O': return k_v0; case 'P': return k_lP;
    case 'R': return k_lR; case 'S': return k_lS; case 'T': return k_lT;
    case 'U': return k_lU; case 'V': return k_lV; case 'W': return k_lW;
    case 'Y': return k_lY; case '/': return k_pSlash;
    default:  return NULL;
  }
}

static int32_t glyph_advance_fp(char ch, int32_t half_h_px) {
  int32_t unit = (half_h_px * FP_ONE) / 8;
  if (ch == ':') return unit * 5;
  if (ch == ' ') return unit * 7;
  if (ch == 'I') return unit * 9;
  if (ch == '/') return unit * 10;
  return unit * 13;
}

void fb_draw_vector_text(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                         const char *text, int32_t cx_px, int32_t cy_px,
                         int32_t half_h_px, int32_t stroke_w_fp, GColor8 color) {
  int32_t unit = (half_h_px * FP_ONE) / 8;
  int32_t total_w = 0;
  for (const char *p = text; *p; p++) {
    total_w += glyph_advance_fp(*p, half_h_px);
  }
  int32_t cur_x = (cx_px << FP_SHIFT) - total_w / 2;
  int32_t base_y = cy_px << FP_SHIFT;

  for (const char *p = text; *p; p++) {
    char ch = *p;
    int32_t adv = glyph_advance_fp(ch, half_h_px);
    int32_t gx = cur_x + adv / 2;
    const VecStroke *st = glyph_strokes(ch);
    if (st) {
      for (int i = 0; st[i].x0 != 127; i++) {
        fb_draw_line_aa(fb, fb_bounds, is_8bit,
                        gx + st[i].x0 * unit, base_y + st[i].y0 * unit,
                        gx + st[i].x1 * unit, base_y + st[i].y1 * unit,
                        stroke_w_fp, color);
      }
    } else if (ch == ':') {
      int32_t r_dot = max_i32(stroke_w_fp * 3 / 4, 12);
      fb_fill_circle_aa(fb, fb_bounds, is_8bit, gx, base_y - 3 * unit, r_dot, color);
      fb_fill_circle_aa(fb, fb_bounds, is_8bit, gx, base_y + 3 * unit, r_dot, color);
    }
    cur_x += adv;
  }
}
