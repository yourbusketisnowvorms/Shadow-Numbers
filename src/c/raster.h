#pragma once

#include <pebble.h>
#include <stdint.h>

// Hue-preserving 2-bit-per-channel dimming for Pebble's 64-color palette.
GColor8 dim_gcolor(GColor8 c, int steps, bool keep_hue);

// Antialiased filled convex polygon (n in [3..12]) in 1/16-px fixed-point coordinates.
// Pure integer math (zero float/double). Single-pass edge evaluation eliminates both
// internal triangle-fan seams and corner-expansion spikes.
void fb_fill_convex_poly_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                            const int32_t *xs_fp, const int32_t *ys_fp, int n,
                            GColor8 color);

// Cast a non-stacking monolith shadow over the dial: leaves pixels already equal to
// `shadow_color` unchanged so overlapping prism shadows never double-darken.
// `dither_thresh` controls Interleaved Gradient Noise density in [1..16]:
//   4 = 25%, 8 = 50%, 12 = 75%, 16 = 100% solid umbra.
void fb_fill_cast_shadow_poly_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                                 const int32_t *xs_fp, const int32_t *ys_fp, int n,
                                 GColor8 bg_color, GColor8 shadow_color, uint8_t dither_thresh);

// Antialiased line segment (round caps) in 1/16-px fixed-point coordinates.
void fb_draw_line_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                     int32_t x0_fp, int32_t y0_fp,
                     int32_t x1_fp, int32_t y1_fp,
                     int32_t stroke_w_fp, GColor8 color);

// Antialiased solid disc in 1/16-px coordinates.
void fb_fill_circle_aa(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                       int32_t cx_fp, int32_t cy_fp,
                       int32_t r_fp, GColor8 color);

// Compact pure-integer vector text (digits 0-9, uppercase A-Y date letters, ':', '/', ' ').
void fb_draw_vector_text(GBitmap *fb, GRect fb_bounds, bool is_8bit,
                         const char *text, int32_t cx_px, int32_t cy_px,
                         int32_t half_h_px, int32_t stroke_w_fp, GColor8 color);
