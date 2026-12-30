#include "app_state.h"
#include "solar.h"

// Pure-integer compact Meeus ephemeris for Sun + Moon ENU position, lunar phase,
// and both solar (topocentric parallax) and lunar eclipses. Zero float/double.
// Both the hourly UTC offset and per-minute SkyState are cached in RAM.

static int16_t s_tz_year = -1;
static int16_t s_tz_yday = -1;
static int16_t s_tz_hour = -1;
static int16_t s_tz_offset_min = 0;

static bool s_sky_valid = false;
static int16_t s_sky_year = -1;
static int16_t s_sky_yday = -1;
static int16_t s_sky_hour = -1;
static int16_t s_sky_min = -1;
static uint8_t s_sky_has_loc = 0;
static int32_t s_sky_lat_e4 = 0;
static int32_t s_sky_lon_e4 = 0;
static SkyState s_sky_cached;

static bool is_leap_year(int year) {
  return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static int get_utc_offset_min(const struct tm *tm_local) {
  if (tm_local->tm_year == s_tz_year &&
      tm_local->tm_yday == s_tz_yday &&
      tm_local->tm_hour == s_tz_hour) {
    return s_tz_offset_min;
  }
  int diff = 0;
  if (clock_is_timezone_set()) {
    time_t now = time(NULL);
    struct tm *local_p = localtime(&now);
    if (local_p) {
      struct tm ltm = *local_p;
      struct tm *utc_p = gmtime(&now);
      if (utc_p) {
        struct tm utm = *utc_p;
        diff = (ltm.tm_hour - utm.tm_hour) * 60 + (ltm.tm_min - utm.tm_min);
        if (ltm.tm_yday != utm.tm_yday) {
          bool local_ahead = (ltm.tm_year > utm.tm_year) ||
                             (ltm.tm_year == utm.tm_year && ltm.tm_yday > utm.tm_yday);
          diff += local_ahead ? 1440 : -1440;
        }
      }
    }
  }
  s_tz_year = (int16_t)tm_local->tm_year;
  s_tz_yday = (int16_t)tm_local->tm_yday;
  s_tz_hour = (int16_t)tm_local->tm_hour;
  s_tz_offset_min = (int16_t)diff;
  return diff;
}

static int64_t days_since_j2000_e4(int year, int yday, int utc_min) {
  int64_t d = 0;
  if (year >= 2000) {
    for (int y = 2000; y < year; y++) d += is_leap_year(y) ? 366 : 365;
  } else {
    for (int y = year; y < 2000; y++) d -= is_leap_year(y) ? 366 : 365;
  }
  d += (yday - 1);
  return d * 10000 + ((int64_t)(utc_min - 720) * 10000) / 1440;
}

// Evaluate linear angle c0 + rate * d (in Pebble angle units, 65536 = 360 deg).
// rate_e4 = round(deg_per_day * 65536 * 10000 / 360).
static inline int32_t lin_ang(int32_t a0, int64_t rate_e4, int64_t d_e4) {
  return (a0 + (int32_t)((rate_e4 * d_e4) / 100000000)) & 0xFFFF;
}

// Convert ecliptic spherical coords (lam, bet) to local ENU unit vector (scaled by 65536).
static void ec_to_enu(int32_t lam, int32_t bet, int32_t clst, int32_t slst,
                      int32_t sin_lat, int32_t cos_lat,
                      int32_t *out_e, int32_t *out_n, int32_t *out_u) {
  // Obliquity of the ecliptic: 23.439 deg = 4267 in Pebble angle units.
  const int32_t ce = cos_lookup(4267);
  const int32_t se = sin_lookup(4267);
  int32_t cb = cos_lookup(bet), sb = sin_lookup(bet);
  int32_t clm = cos_lookup(lam), slm = sin_lookup(lam);

  int32_t x_ec = (int32_t)(((int64_t)cb * clm) >> 16);
  int32_t y_ec = (int32_t)(((int64_t)cb * slm) >> 16);
  int32_t z_ec = sb;

  int32_t x_eq = x_ec;
  int32_t y_eq = (int32_t)(((int64_t)y_ec * ce - (int64_t)z_ec * se) >> 16);
  int32_t z_eq = (int32_t)(((int64_t)y_ec * se + (int64_t)z_ec * ce) >> 16);

  int32_t cd_ch = (int32_t)(((int64_t)x_eq * clst + (int64_t)y_eq * slst) >> 16);
  int32_t cd_sh = (int32_t)(((int64_t)x_eq * slst - (int64_t)y_eq * clst) >> 16);

  *out_e = -cd_sh;
  *out_n = (int32_t)(((int64_t)z_eq * cos_lat - (int64_t)sin_lat * cd_ch) >> 16);
  *out_u = (int32_t)(((int64_t)sin_lat * z_eq + (int64_t)cos_lat * cd_ch) >> 16);
}

void compute_sky_state(const struct tm *tm_local, SkyState *out) {
  if (!tm_local || !out) {
    return;
  }
  if (s_sky_valid &&
      tm_local->tm_year == s_sky_year &&
      tm_local->tm_yday == s_sky_yday &&
      tm_local->tm_hour == s_sky_hour &&
      tm_local->tm_min  == s_sky_min &&
      g_settings.has_location == s_sky_has_loc &&
      g_settings.lat_e4 == s_sky_lat_e4 &&
      g_settings.lon_e4 == s_sky_lon_e4) {
    *out = s_sky_cached;
    return;
  }

  int offset_min = get_utc_offset_min(tm_local);
  int32_t lat_e4 = g_settings.has_location ? g_settings.lat_e4 : 0;
  int32_t lon_e4 = g_settings.has_location ? g_settings.lon_e4 : (offset_min * 10000) / 4;

  int full_year = tm_local->tm_year + 1900;
  int days_in_year = is_leap_year(full_year) ? 366 : 365;
  int yday = tm_local->tm_yday + 1;
  int utc_min = tm_local->tm_hour * 60 + tm_local->tm_min - offset_min;
  if (utc_min < 0) {
    utc_min += 1440;
    yday -= 1;
    if (yday < 1) {
      full_year -= 1;
      yday = is_leap_year(full_year) ? 366 : 365;
    }
  } else if (utc_min >= 1440) {
    utc_min -= 1440;
    yday += 1;
    if (yday > days_in_year) {
      full_year += 1;
      yday = 1;
    }
  }

  int64_t d_e4 = days_since_j2000_e4(full_year, yday, utc_min);

  // Mean lunar & solar elements (Meeus Ch. 47) in Pebble angle units.
  int32_t Lp = lin_ang(39743, 23986996, d_e4); // 218.3165 + 13.17639648 * d
  int32_t Mp = lin_ang(24569, 23784196, d_e4); // 134.9634 + 13.06499295 * d
  int32_t D  = lin_ang(54222, 22192674, d_e4); // 297.8502 + 12.19074912 * d
  int32_t F  = lin_ang(16979, 24083396, d_e4); //  93.2721 + 13.22935024 * d
  int32_t Ls = lin_ang(51058,  1794324, d_e4); // 280.4665 +  0.98564736 * d
  int32_t Ms = lin_ang(65086,  1794238, d_e4); // 357.5291 +  0.98560028 * d

  // Geocentric ecliptic longitude & latitude (leading perturbations, ~0.1 deg accuracy).
  int32_t lam_m = (Lp + ((1145 * sin_lookup(Mp)) >> 16)
                      + ((232 * sin_lookup(2 * D - Mp)) >> 16)
                      + ((120 * sin_lookup(2 * D)) >> 16)
                      + ((39 * sin_lookup(2 * Mp)) >> 16)
                      - ((34 * sin_lookup(Ms)) >> 16)
                      - ((21 * sin_lookup(2 * F)) >> 16)) & 0xFFFF;
  int32_t bet_m = (((934 * sin_lookup(F)) >> 16)
                   + ((51 * sin_lookup(Mp + F)) >> 16)
                   - ((51 * sin_lookup(Mp - F)) >> 16)
                   - ((31 * sin_lookup(2 * D - F)) >> 16));
  int32_t lam_s = (Ls + ((349 * sin_lookup(Ms)) >> 16)
                      + ((4 * sin_lookup(2 * Ms)) >> 16)) & 0xFFFF;

  // Moon distance in Earth radii * 100 (mean 60.27).
  int32_t r_er_e2 = 6027 - ((330 * cos_lookup(Mp)) >> 16) - ((67 * cos_lookup(2 * D - Mp)) >> 16);

  // Local sidereal time (split 360 + 0.985647366 deg/day to avoid overflow).
  int64_t frac_d = ((d_e4 % 10000) + 10000) % 10000;
  int32_t frac_ang = (int32_t)((frac_d * TRIG_MAX_ANGLE) / 10000);
  int32_t gmst = (51057 + frac_ang + (int32_t)(((int64_t)1794324 * d_e4) / 100000000)) & 0xFFFF;
  int32_t lon_ang = (int32_t)(((int64_t)lon_e4 * TRIG_MAX_ANGLE) / 3600000);
  int32_t lst = (gmst + lon_ang) & 0xFFFF;
  int32_t clst = cos_lookup(lst), slst = sin_lookup(lst);

  int32_t lat_ang = (int32_t)(((int64_t)lat_e4 * TRIG_MAX_ANGLE) / 3600000);
  int32_t sin_lat = sin_lookup(lat_ang), cos_lat = cos_lookup(lat_ang);

  int32_t se, sn, su, me, mn, mu;
  ec_to_enu(lam_s, 0, clst, slst, sin_lat, cos_lat, &se, &sn, &su);
  ec_to_enu(lam_m, bet_m, clst, slst, sin_lat, cos_lat, &me, &mn, &mu);

  // Topocentric parallax correction for the Moon (observer at (0, 0, +1) Earth radius).
  int32_t mte = (me * r_er_e2) / 100;
  int32_t mtn = (mn * r_er_e2) / 100;
  int32_t mtu = (mu * r_er_e2) / 100 - TRIG_MAX_RATIO;
  uint32_t m_len = isqrt_u32((uint32_t)(((int64_t)mte * mte + (int64_t)mtn * mtn + (int64_t)mtu * mtu) >> 14));
  if (m_len > 0) {
    // m_len is scaled by 65536 / 128 = 512; re-normalize to 65536.
    int32_t den = (int32_t)m_len;
    mte = (int32_t)(((int64_t)mte * 512) / den);
    mtn = (int32_t)(((int64_t)mtn * 512) / den);
    mtu = (int32_t)(((int64_t)mtu * 512) / den);
  }

  // Geocentric phase illumination [0..1024].
  int32_t dot_geo = (int32_t)(((int64_t)me * se + (int64_t)mn * sn + (int64_t)mu * su) >> 16);
  int32_t illum = clamp_i32((TRIG_MAX_RATIO - dot_geo) >> 7, 0, 1024);

  // Lunar eclipse check: chord distance from anti-solar point (1 deg ~= 1144 units).
  // Total umbra: <= 0.45 deg (515), partial: 0.45..1.35 deg (515..1544).
  if (dot_geo < -64000) {
    int64_t dx = (int64_t)me + se, dy = (int64_t)mn + sn, dz = (int64_t)mu + su;
    int64_t d2 = dx * dx + dy * dy + dz * dz;
    if (d2 < (int64_t)1544 * 1544) {
      int32_t chord = (int32_t)isqrt_u32((uint32_t)d2);
      if (chord <= 515) {
        illum = 0;
      } else {
        illum = (illum * (chord - 515)) / (1544 - 515);
      }
    }
  }

  // Solar eclipse check (observer-local topocentric chord distance to Sun).
  // Deep/total: <= 0.55 deg (629), partial: 0.55..1.00 deg (629..1144).
  uint8_t solar_eclipse = 0;
  if (su > 0 && dot_geo > 64000) {
    int64_t dx = (int64_t)mte - se, dy = (int64_t)mtn - sn, dz = (int64_t)mtu - su;
    int64_t d2 = dx * dx + dy * dy + dz * dz;
    if (d2 < (int64_t)629 * 629) {
      solar_eclipse = 2;
    } else if (d2 < (int64_t)1144 * 1144) {
      solar_eclipse = 1;
    }
  }

  out->sun_east_65k     = se;
  out->sun_north_65k    = sn;
  out->sun_sin_alt_65k  = su;
  out->moon_east_65k    = mte;
  out->moon_north_65k   = mtn;
  out->moon_sin_alt_65k = mtu;
  out->moon_illum_1024  = (int16_t)illum;
  out->solar_eclipse    = solar_eclipse;

  s_sky_valid = true;
  s_sky_year = (int16_t)tm_local->tm_year;
  s_sky_yday = (int16_t)tm_local->tm_yday;
  s_sky_hour = (int16_t)tm_local->tm_hour;
  s_sky_min  = (int16_t)tm_local->tm_min;
  s_sky_has_loc = g_settings.has_location;
  s_sky_lat_e4 = g_settings.lat_e4;
  s_sky_lon_e4 = g_settings.lon_e4;
  s_sky_cached = *out;
}
