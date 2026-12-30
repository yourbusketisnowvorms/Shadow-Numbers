# Shadow Numbers

An original shadow-forward architectural Pebble watchface targeting **gabbro** (Pebble Round 2, 260×260 64-color circular display).

**RePebble App Store:** https://apps.rePebble.com/92e68c459a504cadb72bca77

## Showcase

| Default (Cobalt & Red) | Single-Row (Travertine) | Soft Penumbra (Concrete) | Terracotta Courtyard | Observatory Slate |
| :---: | :---: | :---: | :---: | :---: |
| ![Default](screenshots/gabbro_01_default.gif) | ![Single-Row Travertine](screenshots/gabbro_02_single_row_travertine.gif) | ![Penumbra Concrete](screenshots/gabbro_03_penumbra_concrete.gif) | ![Terracotta Soft](screenshots/gabbro_04_terracotta_soft.gif) | ![Slate Dramatic](screenshots/gabbro_05_slate_dramatic.gif) |

| Flat Drop (Cobalt & Red) | Low-Sun Dimming (Concrete) | Moving Shadow (Travertine) | Jade & Gold (Custom) | Noir & Coral (Custom) |
| :---: | :---: | :---: | :---: | :---: |
| ![Flat Cobalt](screenshots/gabbro_06_flat_cobalt.gif) | ![Low-Sun Concrete](screenshots/gabbro_07_low_sun_concrete.gif) | ![Moving Travertine](screenshots/gabbro_08_moving_travertine.gif) | ![Jade & Gold](screenshots/gabbro_09_jade_gold_soft.gif) | ![Noir & Coral](screenshots/gabbro_10_noir_coral_skyline.gif) |

## Features

- **Digit Styles:** **Stacked Slabs** (`HH` / `MM` — default) or **Single-Row Skyline** (tall `HH:MM` with floating monolith colon cubes).
- **Shadow Styles & Depth:** **Flat Drop Shadow**, **Extruded (Crisp Shadow)** (default — lit/shaded side walls flipping dynamically with light azimuth and seamless swept `h × cot(alt)` shadows), or **Extruded (Soft Shadow)** (capped 3-ring Interleaved Gradient Noise penumbra `25% → 50% → 75% → 100%`, free of directional Bayer banding), with Standard (`1.0×`), Tall (`1.6×` — default), or Dramatic (`2.4×`) shadow length.
- **Shadows on Side Walls:** Exact 3D cabinet-projected occlusion where neighboring digits shade each other's lit East/South walls while top faces stay bright (on by default; auto-hidden in Flat Drop and Off lighting modes).
- **100% Vector Rendering:** Pure-integer 1/16-px anti-aliasing with zero bundled fonts — geometric slab digits, swept cast shadows, non-stacking shadow passes, compass markers, and compact date glyphs (`0–9`, `A–Y`, `/`).
- **Sun & Moon Lighting:** Compact pure-integer Meeus Sun + topocentric Moon ENU solver (`solar.c/.h`) with moon-phase night brightness, lunar eclipse darkening, and observer-local solar eclipse darkening. Choose **Full day–night + moonlight & eclipses** (default), **Low-sun dimming only**, **Moving shadow & wall flip only**, or **Off** (static studio light; skips ephemeris math).
- **Clock & Rim:** Compass & rim ticks — None (default), Minimal (12 notches), Cardinal `N/E/S/W` + minor ticks, or Marked (12 + 60 dots) — optional Sun / Moon direction dot on the bezel, 12-hour/24-hour format with leading zero toggle, and 9 date readout formats along the bottom rim.
- **Colors:** 5 one-tap 64-color presets (**Cobalt & Red** default, **Brutalist Concrete**, **Travertine / Plaster**, **Terracotta Courtyard**, and **Observatory Slate**) plus 6 independent 64-color pickers with automatic contrast guards across all dimming steps.
- **Updates & Battery:** `MINUTE_UNIT` ticks only, per-minute RAM sky cache (zero flash wear), and 6-hour phone location caching with `0.01°` drift threshold.
- **Live Preview:** Built-in ES5 Clay preview rendered in real time with 24-hour time scrubber, Play/Pause sweep, and quick-jump buttons (`Dawn`, `Noon`, `Low Sun`, `Night`).

## Building & Running

Activate the Pebble virtualenv first:

```sh
source <path-to-pebble-venv>/bin/activate
pebble build
pebble doctor
pebble install --emulator gabbro
```

To install on a paired phone:

```sh
pebble install --phone <ip>
```

## Project Layout

```
src/c/app_state.h         Shared constants, types, settings struct, and integer math helpers
src/c/shadow_numbers.c    Window lifecycle and MINUTE_UNIT tick scheduling
src/c/shadow_render.c/.h  Monolith slab, swept shadow, wall self-shadow, penumbra, and lighting renderer
src/c/raster.c/.h         Pure-integer 1/16-px AA polygon, non-stacking cast shadow, and IGN penumbra renderer
src/c/settings.c/.h       Schema-versioned persistent settings and AppMessage inbox handler
src/c/solar.c/.h          Pure-integer Sun + Moon ephemeris, lunar phase, and eclipse calculations
src/pkjs/index.js         PebbleKit JS entry point, Clay integration, and location throttling
src/pkjs/config.js        Clay settings schema
src/pkjs/custom-clay.js   Dynamic visibility rules and live ES5 HTML5 canvas preview
package.json              Project metadata, UUID, platforms, permissions, and messageKeys
wscript                   Build rules
```
