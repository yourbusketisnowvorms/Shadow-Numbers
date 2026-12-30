module.exports = function(minified) {
  var clayConfig = this;
  var _ = minified._;
  var $ = minified.$;

  var PRESETS = {
    concrete: {
      BackgroundColor:  0xAAAAAA,
      ShadowColor:      0x555555,
      MonolithTopColor: 0xFFFFFF,
      WallLitColor:     0xAAAAAA,
      WallShadowColor:  0x000000,
      AccentColor:      0xFF5500
    },
    travertine: {
      BackgroundColor:  0xFFFFAA,
      ShadowColor:      0xAAAA55,
      MonolithTopColor: 0xFFFFFF,
      WallLitColor:     0xAAAA55,
      WallShadowColor:  0x555500,
      AccentColor:      0xAA5500
    },
    terracotta: {
      BackgroundColor:  0xFFFFAA,
      ShadowColor:      0xAAAA55,
      MonolithTopColor: 0xFFAA55,
      WallLitColor:     0xAA5555,
      WallShadowColor:  0x550000,
      AccentColor:      0x0055AA
    },
    slate: {
      BackgroundColor:  0x5555AA,
      ShadowColor:      0x000055,
      MonolithTopColor: 0xFFFFFF,
      WallLitColor:     0x55AAAA,
      WallShadowColor:  0x000000,
      AccentColor:      0xFFFF55
    },
    cobalt_red: {
      BackgroundColor:  0x0055AA,
      ShadowColor:      0x000055,
      MonolithTopColor: 0xFF0000,
      WallLitColor:     0xAA0000,
      WallShadowColor:  0x550000,
      AccentColor:      0xFFFFFF
    }
  };

  var COLOR_KEYS = [
    'BackgroundColor',
    'ShadowColor',
    'MonolithTopColor',
    'WallLitColor',
    'WallShadowColor',
    'AccentColor'
  ];

  var DIGITS = [
    [[0,0,1000,220],[0,220,260,780],[740,220,1000,780],[0,780,1000,1000]],
    [[180,0,390,220],[390,0,690,1000]],
    [[0,0,1000,220],[740,220,1000,390],[0,390,1000,610],[0,610,260,780],[0,780,1000,1000]],
    [[0,0,1000,220],[740,220,1000,390],[160,390,1000,610],[740,610,1000,780],[0,780,1000,1000]],
    [[0,0,260,390],[740,0,1000,390],[0,390,1000,610],[740,610,1000,1000]],
    [[0,0,1000,220],[0,220,260,390],[0,390,1000,610],[740,610,1000,780],[0,780,1000,1000]],
    [[0,0,1000,220],[0,220,260,390],[0,390,1000,610],[0,610,260,780],[740,610,1000,780],[0,780,1000,1000]],
    [[0,0,1000,220],[740,220,1000,1000]],
    [[0,0,1000,220],[0,220,260,390],[740,220,1000,390],[0,390,1000,610],[0,610,260,780],[740,610,1000,780],[0,780,1000,1000]],
    [[0,0,1000,220],[0,220,260,390],[740,220,1000,390],[0,390,1000,610],[740,610,1000,780],[0,780,1000,1000]]
  ];

  var VEC = {
    '0':[[-4,-8,4,-8],[4,-8,4,8],[4,8,-4,8],[-4,8,-4,-8]],
    '1':[[0,-8,0,8],[-2,-6,0,-8],[-3,8,3,8]],
    '2':[[-4,-6,-2,-8],[2,-8,4,-6],[4,-6,4,-2],[4,-2,-4,8],[-4,8,4,8],[-2,-8,2,-8]],
    '3':[[-4,-8,4,-8],[4,-8,4,8],[4,8,-4,8],[-2,0,4,0]],
    '4':[[-4,-8,-4,0],[-4,0,4,0],[4,-8,4,8]],
    '5':[[4,-8,-4,-8],[-4,-8,-4,0],[-4,0,4,0],[4,0,4,8],[4,8,-4,8]],
    '6':[[4,-8,-4,-8],[-4,-8,-4,8],[-4,8,4,8],[4,8,4,0],[4,0,-4,0]],
    '7':[[-4,-8,4,-8],[4,-8,-1,8]],
    '8':[[-4,-8,4,-8],[4,-8,4,8],[4,8,-4,8],[-4,8,-4,-8],[-4,0,4,0]],
    '9':[[-4,8,4,8],[4,8,4,-8],[4,-8,-4,-8],[-4,-8,-4,0],[-4,0,4,0]],
    'A':[[-5,8,0,-8],[0,-8,5,8],[-3,2,3,2]],
    'B':[[-4,8,-4,-8],[-4,-8,2,-8],[2,-8,4,-6],[4,-6,4,-2],[4,-2,2,0],[-4,0,2,0],[2,0,5,2],[5,2,5,6],[5,6,2,8],[2,8,-4,8]],
    'C':[[5,-5,2,-8],[2,-8,-2,-8],[-2,-8,-5,-5],[-5,-5,-5,5],[-5,5,-2,8],[-2,8,2,8],[2,8,5,5]],
    'D':[[-4,8,-4,-8],[-4,-8,1,-8],[1,-8,5,-4],[5,-4,5,4],[5,4,1,8],[1,8,-4,8]],
    'E':[[4,-8,-4,-8],[-4,-8,-4,8],[-4,8,4,8],[-4,0,2,0]],
    'F':[[4,-8,-4,-8],[-4,-8,-4,8],[-4,0,2,0]],
    'G':[[5,-5,2,-8],[2,-8,-2,-8],[-2,-8,-5,-5],[-5,-5,-5,5],[-5,5,-2,8],[-2,8,3,8],[3,8,5,5],[5,5,5,1],[5,1,1,1]],
    'H':[[-4,-8,-4,8],[4,-8,4,8],[-4,0,4,0]],
    'I':[[0,-8,0,8],[-3,-8,3,-8],[-3,8,3,8]],
    'J':[[4,-8,4,5],[4,5,1,8],[1,8,-2,8],[-2,8,-4,5]],
    'L':[[-4,-8,-4,8],[-4,8,4,8]],
    'M':[[-5,8,-5,-8],[-5,-8,0,1],[0,1,5,-8],[5,-8,5,8]],
    'N':[[-4,8,-4,-8],[-4,-8,4,8],[4,8,4,-8]],
    'O':[[-4,-8,4,-8],[4,-8,4,8],[4,8,-4,8],[-4,8,-4,-8]],
    'P':[[-4,8,-4,-8],[-4,-8,2,-8],[2,-8,5,-5],[5,-5,5,-2],[5,-2,2,1],[2,1,-4,1]],
    'R':[[-4,8,-4,-8],[-4,-8,2,-8],[2,-8,5,-5],[5,-5,5,-2],[5,-2,2,1],[2,1,-4,1],[1,1,5,8]],
    'S':[[4,-6,1,-8],[1,-8,-2,-8],[-2,-8,-5,-5],[-5,-5,-5,-2],[-5,-2,5,2],[5,2,5,5],[5,5,2,8],[2,8,-2,8],[-2,8,-5,6]],
    'T':[[-5,-8,5,-8],[0,-8,0,8]],
    'U':[[-4,-8,-4,5],[-4,5,-1,8],[-1,8,1,8],[1,8,4,5],[4,5,4,-8]],
    'V':[[-5,-8,0,8],[0,8,5,-8]],
    'W':[[-5,-8,-3,8],[-3,8,0,-1],[0,-1,3,8],[3,8,5,-8]],
    'Y':[[-5,-8,0,0],[5,-8,0,0],[0,0,0,8]],
    '/':[[-4,7,4,-7]]
  };

  function clamp(v, lo, hi) { return v < lo ? lo : (v > hi ? hi : v); }
  function numToHex(n) {
    var s = (n & 0xFFFFFF).toString(16).toUpperCase();
    while (s.length < 6) s = '0' + s;
    return '#' + s;
  }
  function parseColor(val, fallback) {
    if (typeof val === 'number') return val & 0xFFFFFF;
    if (typeof val === 'string') {
      var clean = val.replace('#', '').replace(/^0x/i, '');
      var n = parseInt(clean, 16);
      if (!isNaN(n)) return n & 0xFFFFFF;
    }
    return fallback;
  }
  function quantizeChannel(c) {
    return clamp(Math.round(c / 85), 0, 3);
  }
  function rgbLevels(hex) {
    return [
      quantizeChannel((hex >> 16) & 0xFF),
      quantizeChannel((hex >> 8) & 0xFF),
      quantizeChannel(hex & 0xFF)
    ];
  }
  function levelsToHex(l) {
    return ((l[0] * 85) << 16) | ((l[1] * 85) << 8) | (l[2] * 85);
  }
  function dimHex(hex, steps, keepHue) {
    if (steps <= 0) return levelsToHex(rgbLevels(hex));
    var l = rgbLevels(hex);
    var r = Math.max(0, l[0] - steps);
    var g = Math.max(0, l[1] - steps);
    var b = Math.max(0, l[2] - steps);
    if (keepHue && (r + g + b) === 0 && (l[0] + l[1] + l[2]) > 0) {
      var mx = Math.max(l[0], Math.max(l[1], l[2]));
      if (l[0] === mx) r = 1;
      if (l[1] === mx) g = 1;
      if (l[2] === mx) b = 1;
    }
    return levelsToHex([r, g, b]);
  }
  function liftHex(hex, steps) {
    if (steps <= 0) return levelsToHex(rgbLevels(hex));
    var l = rgbLevels(hex);
    return levelsToHex([Math.min(3, l[0] + steps), Math.min(3, l[1] + steps), Math.min(3, l[2] + steps)]);
  }
  function manhattan(a, b) {
    var la = rgbLevels(a), lb = rgbLevels(b);
    return Math.abs(la[0] - lb[0]) + Math.abs(la[1] - lb[1]) + Math.abs(la[2] - lb[2]);
  }
  function lumaSum(hex) {
    var l = rgbLevels(hex);
    return l[0] + l[1] + l[2];
  }

  function getItemVal(key, fallback) {
    var item = clayConfig.getItemByMessageKey(key);
    if (!item) return fallback;
    var v = item.get();
    return (v === undefined || v === null) ? fallback : v;
  }

  function isLeap(y) { return (y % 4 === 0 && y % 100 !== 0) || (y % 400 === 0); }
  function deg2rad(d) { return d * Math.PI / 180; }
  function normDeg(d) { var m = d % 360; return m < 0 ? m + 360 : m; }

  function ecToEnu(lamDeg, betDeg, lstDeg, latDeg) {
    var eps = deg2rad(23.439);
    var lb = deg2rad(lamDeg), bb = deg2rad(betDeg);
    var xEc = Math.cos(bb) * Math.cos(lb);
    var yEc = Math.cos(bb) * Math.sin(lb);
    var zEc = Math.sin(bb);
    var xEq = xEc;
    var yEq = yEc * Math.cos(eps) - zEc * Math.sin(eps);
    var zEq = yEc * Math.sin(eps) + zEc * Math.cos(eps);
    var lr = deg2rad(lstDeg), pr = deg2rad(latDeg);
    var cdCh = xEq * Math.cos(lr) + yEq * Math.sin(lr);
    var cdSh = xEq * Math.sin(lr) - yEq * Math.cos(lr);
    return {
      e: -cdSh,
      n: zEq * Math.cos(pr) - Math.sin(pr) * cdCh,
      u: Math.sin(pr) * zEq + Math.cos(pr) * cdCh
    };
  }

  function computeSky(dateObj, minutesOfDay) {
    var loc = (clayConfig.meta && clayConfig.meta.userData && clayConfig.meta.userData.location) || null;
    var lat = (loc && typeof loc.lat === 'number') ? loc.lat : 40.71;
    var lon = (loc && typeof loc.lon === 'number') ? loc.lon : -74.01;
    var offMin = -dateObj.getTimezoneOffset();
    var yr = dateObj.getFullYear();
    var yday = Math.round((Date.UTC(yr, dateObj.getMonth(), dateObj.getDate()) - Date.UTC(yr, 0, 1)) / 86400000) + 1;
    var utcMin = minutesOfDay - offMin;
    while (utcMin < 0) {
      utcMin += 1440;
      yday -= 1;
      if (yday < 1) {
        yr -= 1;
        yday = isLeap(yr) ? 366 : 365;
      }
    }
    while (utcMin >= 1440) {
      utcMin -= 1440;
      yday += 1;
      var daysInYear = isLeap(yr) ? 366 : 365;
      if (yday > daysInYear) {
        yr += 1;
        yday = 1;
      }
    }

    var d = 0;
    var y;
    if (yr >= 2000) {
      for (y = 2000; y < yr; y++) d += isLeap(y) ? 366 : 365;
    } else {
      for (y = yr; y < 2000; y++) d -= isLeap(y) ? 366 : 365;
    }
    d += (yday - 1) + (utcMin - 720) / 1440.0;

    var Lp = normDeg(218.3165 + 13.17639648 * d);
    var Mp = normDeg(134.9634 + 13.06499295 * d);
    var D  = normDeg(297.8502 + 12.19074912 * d);
    var F  = normDeg(93.2721 + 13.22935024 * d);
    var Ls = normDeg(280.4665 + 0.98564736 * d);
    var Ms = normDeg(357.5291 + 0.98560028 * d);

    var lamM = normDeg(Lp + 6.289 * Math.sin(deg2rad(Mp))
                          + 1.274 * Math.sin(deg2rad(2 * D - Mp))
                          + 0.658 * Math.sin(deg2rad(2 * D))
                          + 0.214 * Math.sin(deg2rad(2 * Mp))
                          - 0.186 * Math.sin(deg2rad(Ms))
                          - 0.114 * Math.sin(deg2rad(2 * F)));
    var betM = 5.128 * Math.sin(deg2rad(F))
             + 0.281 * Math.sin(deg2rad(Mp + F))
             - 0.278 * Math.sin(deg2rad(Mp - F))
             - 0.173 * Math.sin(deg2rad(2 * D - F));
    var lamS = normDeg(Ls + 1.915 * Math.sin(deg2rad(Ms))
                          + 0.020 * Math.sin(deg2rad(2 * Ms)));
    var rEr = 60.27 - 3.30 * Math.cos(deg2rad(Mp)) - 0.67 * Math.cos(deg2rad(2 * D - Mp));
    var gmst = normDeg(280.46061837 + 360.98564736629 * d);
    var lst = normDeg(gmst + lon);

    var sun = ecToEnu(lamS, 0, lst, lat);
    var moon = ecToEnu(lamM, betM, lst, lat);

    var mte = moon.e * rEr, mtn = moon.n * rEr, mtu = moon.u * rEr - 1.0;
    var mLen = Math.sqrt(mte * mte + mtn * mtn + mtu * mtu) || 1;
    mte /= mLen; mtn /= mLen; mtu /= mLen;

    var dotGeo = moon.e * sun.e + moon.n * sun.n + moon.u * sun.u;
    var illum = clamp(Math.round((1.0 - dotGeo) * 512), 0, 1024);

    if (dotGeo < -0.976) {
      var dx = moon.e + sun.e, dy = moon.n + sun.n, dz = moon.u + sun.u;
      var chord = Math.sqrt(dx * dx + dy * dy + dz * dz) * 57.2958;
      if (chord <= 0.45) illum = 0;
      else if (chord < 1.35) illum = Math.round(illum * (chord - 0.45) / 0.90);
    }
    var eclipse = 0;
    if (sun.u > 0 && dotGeo > 0.976) {
      var sdx = mte - sun.e, sdy = mtn - sun.n, sdz = mtu - sun.u;
      var schord = Math.sqrt(sdx * sdx + sdy * sdy + sdz * sdz) * 57.2958;
      if (schord < 0.55) eclipse = 2;
      else if (schord < 1.00) eclipse = 1;
    }
    return {
      sunE: sun.e, sunN: sun.n, sunU: sun.u,
      moonE: mte, moonN: mtn, moonU: mtu,
      moonIllum: illum,
      solarEclipse: eclipse
    };
  }

  function resolvePalette(sky) {
    var mode = parseInt(getItemVal('SolarLightingMode', 3), 10);
    var p = {
      bg:       levelsToHex(rgbLevels(parseColor(getItemVal('BackgroundColor', 0x0055AA), 0x0055AA))),
      shadow:   levelsToHex(rgbLevels(parseColor(getItemVal('ShadowColor', 0x000055), 0x000055))),
      top:      levelsToHex(rgbLevels(parseColor(getItemVal('MonolithTopColor', 0xFF0000), 0xFF0000))),
      wallLit:  levelsToHex(rgbLevels(parseColor(getItemVal('WallLitColor', 0xAA0000), 0xAA0000))),
      wallShad: levelsToHex(rgbLevels(parseColor(getItemVal('WallShadowColor', 0x550000), 0x550000))),
      accent:   levelsToHex(rgbLevels(parseColor(getItemVal('AccentColor', 0xFFFFFF), 0xFFFFFF))),
      hasShadow: true,
      showDot: false,
      isMoon: false,
      lx: -0.7071, ly: -0.7071, sinAlt: 0.549,
      skyLabel: 'Studio Light'
    };

    if (mode !== 0 && sky) {
      if (sky.sunU >= 0) {
        p.lx = sky.sunE; p.ly = -sky.sunN; p.sinAlt = sky.sunU;
        p.showDot = true; p.isMoon = false;
        var sdeg = Math.round(Math.asin(clamp(sky.sunU, -1, 1)) * 180 / Math.PI);
        p.skyLabel = (sky.solarEclipse === 2 ? 'Total Solar Eclipse' :
                     (sky.solarEclipse === 1 ? 'Partial Solar Eclipse' :
                     'Sun ' + sdeg + '\u00B0 alt'));
      } else if (sky.moonU > 0 && sky.moonIllum >= 120) {
        p.lx = sky.moonE; p.ly = -sky.moonN; p.sinAlt = sky.moonU;
        p.showDot = true; p.isMoon = true;
        p.skyLabel = 'Moonlight ' + Math.round(sky.moonIllum * 100 / 1024) + '%';
      } else {
        p.lx = -0.5; p.ly = -0.7071; p.sinAlt = 0.7071;
        p.showDot = false; p.isMoon = true;
        p.skyLabel = 'Moonless Night';
      }
    }

    if (mode === 2 && sky) {
      if (sky.solarEclipse === 2) {
        p.shadow = dimHex(p.shadow, 1, true);
        p.wallLit = dimHex(p.wallLit, 1, true);
        p.wallShad = dimHex(p.wallShad, 1, true);
      } else if (sky.sunU < 0) {
        p.wallLit = dimHex(p.wallLit, 1, true);
        p.shadow = 0x5555AA;
      } else if (sky.sunU < 0.275) {
        p.wallLit = dimHex(p.wallLit, 1, true);
      }
    } else if (mode === 3 && sky) {
      if (sky.sunU >= 0) {
        if (sky.solarEclipse === 2) {
          p.bg = 0x000055; p.shadow = 0x000000; p.top = 0xAAAAFF;
          p.wallLit = 0x5555AA; p.wallShad = 0x000000; p.accent = 0xFFAA55;
        } else if (sky.solarEclipse === 1 || sky.sunU < 0.122) {
          p.bg = dimHex(p.bg, 1, true);
          p.shadow = dimHex(p.shadow, 1, false);
          p.wallLit = dimHex(p.wallLit, 1, true);
          p.wallShad = dimHex(p.wallShad, 1, false);
        }
      } else if (sky.moonU > 0 && sky.moonIllum >= 120) {
        if (sky.moonIllum >= 640) {
          p.bg = 0x5555AA; p.shadow = 0x000055;
          p.top = (sky.moonIllum >= 840) ? 0xFFFFFF : 0xAAAAFF;
          p.wallLit = 0x5555AA; p.wallShad = 0x000000; p.accent = 0xFFFFAA;
        } else {
          p.bg = 0x000055; p.shadow = 0x000000; p.top = 0xAAAAFF;
          p.wallLit = 0x5555AA; p.wallShad = 0x000000; p.accent = 0x55AAAA;
        }
      } else {
        p.bg = 0x000000; p.shadow = 0x000000; p.hasShadow = false;
        p.top = 0x5555AA; p.wallLit = 0x000055; p.wallShad = 0x000000; p.accent = 0x55AAAA;
      }
    }

    if (p.hasShadow && p.shadow === p.bg) {
      var st = dimHex(p.bg, 1, false);
      if (st !== p.bg) p.shadow = st;
      else p.hasShadow = false;
    }
    if (p.top === p.bg) {
      p.top = (lumaSum(p.bg) >= 5) ? dimHex(p.bg, 1, false) : liftHex(p.bg, 1);
    }

    var bgLight = lumaSum(p.bg) >= 5;
    var bgLv = rgbLevels(p.bg);
    var bgCool = (bgLv[2] > bgLv[0]) || (lumaSum(p.bg) === 0);
    if (bgLight) {
      p.edge = dimHex(p.bg, 1, true);
    } else if (bgCool) {
      p.edge = 0x5555AA;
    } else {
      p.edge = liftHex(p.bg, 1);
    }
    if (p.edge === p.top || p.edge === p.bg) {
      p.edge = bgLight ? 0x555555 : (bgCool ? 0xAAAAFF : 0xAAAAAA);
    }
    p.tick = bgLight ? 0x555555 : (bgCool ? 0xAAAAFF : 0xAAAAAA);
    if (manhattan(p.tick, p.bg) < 2 || (p.hasShadow && p.tick === p.shadow)) {
      p.tick = bgLight ? 0x000000 : 0xFFFFFF;
    }
    p.text = bgLight ? 0x000000 : 0xFFFFFF;
    if (mode === 3 && sky && sky.sunU < 0 && (sky.moonU <= 0 || sky.moonIllum < 640)) {
      p.text = 0xAAAAFF;
    }
    if (p.isMoon) {
      p.dotColor = bgLight ? 0x000055 : 0xFFFFFF;
    } else {
      p.dotColor = p.accent;
      if (manhattan(p.dotColor, p.bg) < 2) p.dotColor = bgLight ? 0xAA0000 : 0xFFFF55;
    }
    return p;
  }

  // Pure-integer Interleaved Gradient Noise mirroring C dither_rank16() bit-for-bit.
  function ditherRank16(x, y) {
    var h = (x * 4398 + y * 383) & 0xFFFF;
    return ((h * 53) & 0xFFFF) >>> 12;
  }

  var penumbraPatternCache = {};
  var penumbraCacheHex = null;

  function getPenumbraPattern(ctx, hex, thresh) {
    if (penumbraCacheHex !== hex) {
      penumbraPatternCache = {};
      penumbraCacheHex = hex;
    }
    var key = thresh;
    if (!penumbraPatternCache[key]) {
      var pc = document.createElement('canvas');
      pc.width = 260; pc.height = 260;
      var pctx = pc.getContext('2d');
      var img = pctx.createImageData(260, 260);
      var data = img.data;
      var cr = (hex >> 16) & 255;
      var cg = (hex >> 8) & 255;
      var cb = hex & 255;
      for (var y = 0; y < 260; y++) {
        for (var x = 0; x < 260; x++) {
          if (ditherRank16(x, y) < thresh) {
            var idx = (y * 260 + x) * 4;
            data[idx] = cr;
            data[idx + 1] = cg;
            data[idx + 2] = cb;
            data[idx + 3] = 255;
          }
        }
      }
      pctx.putImageData(img, 0, 0);
      penumbraPatternCache[key] = ctx.createPattern(pc, 'no-repeat');
    }
    return penumbraPatternCache[key];
  }

  function drawPoly(ctx, pts, fill) {
    ctx.beginPath();
    ctx.moveTo(pts[0][0], pts[0][1]);
    for (var i = 1; i < pts.length; i++) ctx.lineTo(pts[i][0], pts[i][1]);
    ctx.closePath();
    ctx.fillStyle = fill;
    ctx.fill();
  }

  function drawLine(ctx, x0, y0, x1, y1, w, col) {
    ctx.beginPath();
    ctx.moveTo(x0, y0);
    ctx.lineTo(x1, y1);
    ctx.strokeStyle = numToHex(col);
    ctx.lineWidth = w;
    ctx.lineCap = 'round';
    ctx.stroke();
  }

  function drawVectorText(ctx, text, cx, cy, halfH, strokeW, col) {
    var unit = halfH / 8;
    var totalW = 0;
    var i, ch;
    for (i = 0; i < text.length; i++) {
      ch = text.charAt(i);
      totalW += (ch === ' ' ? 7 : (ch === 'I' ? 9 : (ch === '/' ? 10 : 13))) * unit;
    }
    var curX = cx - totalW / 2;
    for (i = 0; i < text.length; i++) {
      ch = text.charAt(i);
      var adv = (ch === ' ' ? 7 : (ch === 'I' ? 9 : (ch === '/' ? 10 : 13))) * unit;
      var gx = curX + adv / 2;
      var st = VEC[ch];
      if (st) {
        for (var j = 0; j < st.length; j++) {
          drawLine(ctx, gx + st[j][0] * unit, cy + st[j][1] * unit,
                        gx + st[j][2] * unit, cy + st[j][3] * unit, strokeW, col);
        }
      }
      curX += adv;
    }
  }

  function addDigitSlabs(digit, x, y, w, h, out) {
    var def = DIGITS[digit];
    if (!def) return;
    for (var i = 0; i < def.length; i++) {
      var s = def[i];
      out.push({
        x0: Math.round(x + (s[0] * w) / 1000),
        y0: Math.round(y + (s[1] * h) / 1000),
        x1: Math.round(x + (s[2] * w) / 1000),
        y1: Math.round(y + (s[3] * h) / 1000)
      });
    }
  }

  function sweptPoly(s, sdx, sdy, pad) {
    var x0 = s.x0, y0 = s.y0, x1 = s.x1, y1 = s.y1;
    var tx0 = x0 + sdx - pad, ty0 = y0 + sdy - pad;
    var tx1 = x1 + sdx + pad, ty1 = y1 + sdy + pad;
    if ((sdx === 0 && sdy === 0) ||
        (Math.abs(sdy) <= 1 && Math.abs(sdx) >= 2) ||
        (Math.abs(sdx) <= 1 && Math.abs(sdy) >= 2)) {
      return [[Math.min(x0, tx0), Math.min(y0, ty0)], [Math.max(x1, tx1), Math.min(y0, ty0)],
              [Math.max(x1, tx1), Math.max(y1, ty1)], [Math.min(x0, tx0), Math.max(y1, ty1)]];
    }
    if (sdx >= 0 && sdy >= 0) return [[x0,y0],[x1,y0],[tx1,ty0],[tx1,ty1],[tx0,ty1],[x0,y1]];
    if (sdx >= 0 && sdy < 0)  return [[x0,y1],[x0,y0],[tx0,ty0],[tx1,ty0],[tx1,ty1],[x1,y1]];
    if (sdx < 0 && sdy >= 0)  return [[x1,y0],[x1,y1],[tx1,ty1],[tx0,ty1],[tx0,ty0],[x0,y0]];
    return [[x1,y1],[x0,y1],[tx0,ty1],[tx0,ty0],[tx1,ty0],[x1,y0]];
  }

  function coplanarMask(all, idx) {
    var s = all[idx];
    var mask = 0;
    for (var j = 0; j < all.length; j++) {
      if (j === idx) continue;
      var sameY1 = Math.abs(all[j].y1 - s.y1) <= 1;
      var sameX1 = Math.abs(all[j].x1 - s.x1) <= 1;
      if (sameY1 && Math.abs(all[j].x1 - s.x0) <= 1) mask |= 1;
      if (sameY1 && Math.abs(all[j].x0 - s.x1) <= 1) mask |= 2;
      if (sameX1 && Math.abs(all[j].y1 - s.y0) <= 1) mask |= 4;
      if (sameX1 && Math.abs(all[j].y0 - s.y1) <= 1) mask |= 8;
    }
    return mask;
  }

  function isBuriedEast(all, idx, xw, yb) {
    for (var k = 0; k < all.length; k++) {
      if (k === idx) continue;
      if (all[k].x0 <= xw && all[k].x1 > xw && all[k].y0 <= yb && yb < all[k].y1) return true;
    }
    return false;
  }

  function isBuriedSouth(all, idx, yw, xb) {
    for (var k = 0; k < all.length; k++) {
      if (k === idx) continue;
      if (all[k].y0 <= yw && all[k].y1 > yw && all[k].x0 <= xb && xb < all[k].x1) return true;
    }
    return false;
  }

  function drawWallShadowEast(ctx, all, idx, dlen, sdx, sdy, shadHex) {
    if (sdx >= 0 || dlen <= 0) return;
    var a = all[idx];
    var negSdx = -sdx;
    ctx.fillStyle = numToHex(shadHex);
    for (var c = 0; c < dlen; c++) {
      var px = a.x1 - 1 - c;
      var sMax = (dlen - c - 0.5) / dlen;
      if (sMax <= 0) continue;
      for (var j = 0; j < all.length; j++) {
        if (j === idx) continue;
        var b = all[j];
        if (b.x1 <= a.x1) continue;
        var s0 = (b.x0 <= a.x1) ? 0 : (b.x0 - a.x1) / negSdx;
        if (s0 >= sMax) continue;
        var s1 = Math.min(sMax, (b.x1 - a.x1) / negSdx);
        if (s0 >= s1) continue;
        var dy0 = s0 * sdy, dy1 = s1 * sdy;
        var ylo = b.y0 + Math.min(dy0, dy1);
        var yhi = b.y1 + Math.max(dy0, dy1);
        if (ylo >= a.y1 || yhi <= a.y0) continue;
        var ybLo = Math.max(a.y0, Math.floor(ylo));
        var ybHi = Math.min(a.y1, Math.ceil(yhi));
        for (var yb = ybLo; yb < ybHi; yb++) {
          if (!isBuriedEast(all, idx, a.x1, yb)) ctx.fillRect(px, yb - c, 1, 1);
        }
      }
    }
  }

  function drawWallShadowSouth(ctx, all, idx, dlen, sdx, sdy, shadHex) {
    if (sdy >= 0 || dlen <= 0) return;
    var a = all[idx];
    var negSdy = -sdy;
    ctx.fillStyle = numToHex(shadHex);
    for (var r = 0; r < dlen; r++) {
      var py = a.y1 - 1 - r;
      var sMax = (dlen - r - 0.5) / dlen;
      if (sMax <= 0) continue;
      for (var j = 0; j < all.length; j++) {
        if (j === idx) continue;
        var b = all[j];
        if (b.y1 <= a.y1) continue;
        var s0 = (b.y0 <= a.y1) ? 0 : (b.y0 - a.y1) / negSdy;
        if (s0 >= sMax) continue;
        var s1 = Math.min(sMax, (b.y1 - a.y1) / negSdy);
        if (s0 >= s1) continue;
        var dx0 = s0 * sdx, dx1 = s1 * sdx;
        var xlo = b.x0 + Math.min(dx0, dx1);
        var xhi = b.x1 + Math.max(dx0, dx1);
        if (xlo >= a.x1 || xhi <= a.x0) continue;
        var xbLo = Math.max(a.x0, Math.floor(xlo));
        var xbHi = Math.min(a.x1, Math.ceil(xhi));
        for (var xb = xbLo; xb < xbHi; xb++) {
          if (!isBuriedSouth(all, idx, a.y1, xb)) ctx.fillRect(xb - r, py, 1, 1);
        }
      }
    }
  }

  function drawSlabWalls(ctx, all, idx, cm, extDx, extDy, pal) {
    var base = all[idx];
    var tx0 = base.x0 + extDx, ty0 = base.y0 + extDy;
    var tx1 = base.x1 + extDx, ty1 = base.y1 + extDy;
    var joinLeft  = (cm & 1) !== 0;
    var joinBelow = (cm & 8) !== 0;

    if (extDy < 0) {
      var litS = pal.ly > 0;
      var wcS = litS ? pal.wallLit : pal.wallShad;
      var sx0 = joinLeft ? (base.x0 - 2) : base.x0;
      var stx0 = joinLeft ? (tx0 - 2) : tx0;
      drawPoly(ctx, [[sx0,base.y1],[base.x1,base.y1],[tx1,ty1],[stx0,ty1]], numToHex(wcS));
    }
    if (extDx < 0) {
      var litE = pal.lx > 0;
      var wcE = litE ? pal.wallLit : pal.wallShad;
      var ey1 = joinBelow ? (base.y1 + 2) : base.y1;
      var ety1 = joinBelow ? (ty1 + 2) : ty1;
      drawPoly(ctx, [[base.x1,base.y0],[base.x1,ey1],[tx1,ety1],[tx1,ty0]], numToHex(wcE));
    }
  }

  function applySlabWallShadows(ctx, all, idx, extDx, extDy, sdx, sdy, pal) {
    if (!getItemVal('WallShadows', true) || !pal.hasShadow || extDy !== extDx || pal.wallLit === pal.wallShad) {
      return;
    }
    var dlen = -extDx;
    if (extDy < 0 && pal.ly > 0) drawWallShadowSouth(ctx, all, idx, dlen, sdx, sdy, pal.wallShad);
    if (extDx < 0 && pal.lx > 0) drawWallShadowEast(ctx, all, idx, dlen, sdx, sdy, pal.wallShad);
  }

  function drawSlabWallEdges(ctx, all, idx, cm, extDx, extDy, pal) {
    var base = all[idx];
    var tx0 = base.x0 + extDx, ty0 = base.y0 + extDy;
    var tx1 = base.x1 + extDx, ty1 = base.y1 + extDy;
    var joinLeft  = (cm & 1) !== 0;
    var joinAbove = (cm & 4) !== 0;
    var joinBelow = (cm & 8) !== 0;

    if (extDy < 0) {
      var wcS = (pal.ly > 0) ? pal.wallLit : pal.wallShad;
      if (wcS === pal.bg || (pal.hasShadow && wcS === pal.shadow)) {
        ctx.fillStyle = numToHex(pal.edge);
        for (var x = base.x0; x < base.x1; x++) {
          if (!isBuriedSouth(all, idx, base.y1, x)) ctx.fillRect(x, base.y1 - 1, 1, 1);
        }
        if (!joinLeft) {
          drawLine(ctx, base.x0 + 0.5, base.y1 - 0.5, tx0 + 0.5, ty1, 1.0, pal.edge);
        }
      }
    }
    if (extDx < 0) {
      var wcE = (pal.lx > 0) ? pal.wallLit : pal.wallShad;
      if (wcE === pal.bg || (pal.hasShadow && wcE === pal.shadow)) {
        ctx.fillStyle = numToHex(pal.edge);
        for (var y = base.y0; y < base.y1; y++) {
          if (!isBuriedEast(all, idx, base.x1, y)) ctx.fillRect(base.x1 - 1, y, 1, 1);
        }
        if (!joinAbove) {
          drawLine(ctx, base.x1 - 0.5, base.y0 + 0.5, tx1 + 0.5, ty0 + 1.0, 1.0, pal.edge);
        }
        if (!joinBelow) {
          drawLine(ctx, base.x1 - 0.5, base.y1 - 0.5, tx1, ty1 - 0.5, 1.0, pal.edge);
        }
      }
    }
  }

  function drawSlabTop(ctx, base, extDx, extDy, topCol) {
    var tx0 = base.x0 + extDx, ty0 = base.y0 + extDy;
    var tx1 = base.x1 + extDx, ty1 = base.y1 + extDy;
    drawPoly(ctx, [[tx0,ty0],[tx1,ty0],[tx1,ty1],[tx0,ty1]], numToHex(topCol));
  }

  function formatDateStr(d, fmt) {
    var dows = ['SUN','MON','TUE','WED','THU','FRI','SAT'];
    var mons = ['JAN','FEB','MAR','APR','MAY','JUN','JUL','AUG','SEP','OCT','NOV','DEC'];
    switch (fmt) {
      case 1: return '' + d.getDate();
      case 2: return dows[d.getDay()] + ' ' + d.getDate();
      case 3: return mons[d.getMonth()] + ' ' + d.getDate();
      case 4: return (d.getMonth() + 1) + '/' + d.getDate();
      case 5: return d.getDate() + '/' + (d.getMonth() + 1);
      case 6: return dows[d.getDay()] + ' ' + mons[d.getMonth()] + ' ' + d.getDate();
      case 7: return dows[d.getDay()];
      case 8: return mons[d.getMonth()];
      default: return '';
    }
  }

  function renderPreview(minutesOfDay) {
    var canvas = document.getElementById('watchface-preview');
    if (!canvas || !canvas.getContext) return;
    var ctx = canvas.getContext('2d');
    var now = new Date();
    var sky = (parseInt(getItemVal('SolarLightingMode', 3), 10) !== 0) ? computeSky(now, minutesOfDay) : null;
    var pal = resolvePalette(sky);

    var skyLabel = document.getElementById('preview-sky-label');
    if (skyLabel) skyLabel.textContent = pal.skyLabel;
    var timeLabel = document.getElementById('preview-time-label');
    var hr = Math.floor(minutesOfDay / 60) % 24;
    var mn = minutesOfDay % 60;
    var timeMode = parseInt(getItemVal('TimeMode', 0), 10);
    var dispH = hr;
    if (timeMode === 0) {
      dispH = hr % 12;
      if (dispH === 0) dispH = 12;
    }
    if (timeLabel) {
      var mnStr = (mn < 10 ? '0' : '') + mn;
      if (timeMode === 0) {
        timeLabel.textContent = dispH + ':' + mnStr + (hr < 12 ? 'a' : 'p');
      } else {
        timeLabel.textContent = (hr < 10 ? '0' : '') + hr + ':' + mnStr;
      }
    }

    ctx.save();
    ctx.beginPath();
    ctx.arc(130, 130, 130, 0, Math.PI * 2);
    ctx.clip();

    ctx.fillStyle = numToHex(pal.bg);
    ctx.fillRect(0, 0, 260, 260);
    canvas.style.background = numToHex(pal.bg);

    // Rim ticks
    var rimStyle = parseInt(getItemVal('RimTicksStyle', 0), 10);
    var i, ang, dx, dy;
    if (rimStyle === 3) {
      ctx.fillStyle = numToHex(pal.tick);
      for (i = 0; i < 60; i++) {
        if (i % 5 === 0) continue;
        ang = (i / 60) * Math.PI * 2;
        ctx.beginPath();
        ctx.arc(130 + 123 * Math.sin(ang), 130 - 123 * Math.cos(ang), 0.9, 0, Math.PI * 2);
        ctx.fill();
      }
    }
    if (rimStyle !== 0) {
      for (i = 0; i < 12; i++) {
        var isCard = (i % 3 === 0);
        if (rimStyle === 2 && isCard) continue;
        ang = (i / 12) * Math.PI * 2;
        dx = Math.sin(ang); dy = -Math.cos(ang);
        var rIn = isCard ? 116 : 120;
        drawLine(ctx, 130 + rIn * dx, 130 + rIn * dy, 130 + 126 * dx, 130 + 126 * dy,
                 isCard ? 1.4 : 0.85, pal.tick);
      }
    }

    // Time digits
    var leadZero = !!getItemVal('LeadingZero', true);
    var dstyle = parseInt(getItemVal('DigitStyle', 0), 10);
    var sstyle = parseInt(getItemVal('ShadowStyle', 1), 10);

    var slabs = [];
    var extDx, extDy, heightPx, dateY;
    var showHTens = leadZero || (Math.floor(dispH / 10) > 0);
    if (dstyle === 1) {
      var dw = 38, dh = 84, ig = 8, cg = 20;
      var sx = 130 - (dw * 4 + ig * 2 + cg) / 2;
      var sy = 130 - dh / 2 + 6;
      if (showHTens) addDigitSlabs(Math.floor(dispH / 10), sx, sy, dw, dh, slabs);
      addDigitSlabs(dispH % 10, sx + dw + ig, sy, dw, dh, slabs);
      var colX = sx + dw * 2 + ig + cg / 2 - 3;
      slabs.push({ x0: colX, y0: sy + 24, x1: colX + 6, y1: sy + 32 });
      slabs.push({ x0: colX, y0: sy + 52, x1: colX + 6, y1: sy + 60 });
      addDigitSlabs(Math.floor(mn / 10), sx + dw * 2 + ig + cg, sy, dw, dh, slabs);
      addDigitSlabs(mn % 10, sx + dw * 3 + ig * 2 + cg, sy, dw, dh, slabs);
      extDx = -5; extDy = -5; heightPx = 16; dateY = 212;
    } else {
      var sw = 58;
      var sh = 66;
      var hg = 14, vg = 16;
      var lx = 130 - (sw * 2 + hg) / 2;
      var ty = 130 - (sh * 2 + vg) / 2 + 4;
      if (showHTens) addDigitSlabs(Math.floor(dispH / 10), lx, ty, sw, sh, slabs);
      addDigitSlabs(dispH % 10, lx + sw + hg, ty, sw, sh, slabs);
      addDigitSlabs(Math.floor(mn / 10), lx, ty + sh + vg, sw, sh, slabs);
      addDigitSlabs(mn % 10, lx + sw + hg, ty + sh + vg, sw, sh, slabs);
      extDx = -6;
      extDy = -6;
      heightPx = 14;
      dateY = 228;
    }

    slabs.sort(function(a, b) {
      if (a.y1 !== b.y1) return a.y1 - b.y1;
      return b.x1 - a.x1;
    });

    // Swept shadows
    var sdx = 0, sdy = 0;
    if (pal.hasShadow) {
      var sinA = clamp(pal.sinAlt, 0, 1);
      var cosA = Math.sqrt(Math.max(0, 1 - sinA * sinA));
      var safeSin = Math.max(sinA, 10500 / 65536);
      var sscale = parseInt(getItemVal('ShadowScale', 1), 10);
      var scaleMult = (sscale === 2) ? 2.4 : ((sscale === 1) ? 1.6 : 1.0);
      var maxLen = (sscale === 2) ? 135 : ((sscale === 1) ? 110 : 80);
      var minLen = (sstyle === 0) ? 5 : 4;
      var len = clamp((heightPx * scaleMult) * cosA / safeSin, minLen, maxLen);
      if (sstyle === 0) len = clamp(len * 0.55, 5, maxLen * 0.45);
      var hLen = Math.sqrt(pal.lx * pal.lx + pal.ly * pal.ly);
      if (hLen > 0.004) {
        sdx = (-pal.lx / hLen) * len;
        sdy = (-pal.ly / hLen) * len;
      } else {
        sdx = 0; sdy = -minLen;
      }

      if (sstyle === 2) {
        var stepPx = clamp(len / 10, 0.75, 2.5);
        var padStepPx = clamp(len / 14, 0.625, 1.75);
        var udx = 0, udy = -stepPx;
        if (hLen > 0.004) {
          udx = (-pal.lx / hLen) * stepPx;
          udy = (-pal.ly / hLen) * stepPx;
        }
        var threshs = [4, 8, 12]; // 25%, 50%, 75% outer -> inner
        for (var r = 3; r >= 1; r--) {
          var pat = getPenumbraPattern(ctx, pal.shadow, threshs[3 - r]);
          var pdx = sdx + udx * r;
          var pdy = sdy + udy * r;
          var pad = padStepPx * r;
          for (i = 0; i < slabs.length; i++) {
            drawPoly(ctx, sweptPoly(slabs[i], pdx, pdy, pad), pat);
          }
        }
      }
      for (i = 0; i < slabs.length; i++) {
        drawPoly(ctx, sweptPoly(slabs[i], sdx, sdy, 0), numToHex(pal.shadow));
      }
    }

    // Slabs
    if (sstyle === 0) {
      for (i = 0; i < slabs.length; i++) {
        var fs = slabs[i];
        drawPoly(ctx, [[fs.x0,fs.y0],[fs.x1,fs.y0],[fs.x1,fs.y1],[fs.x0,fs.y1]], numToHex(pal.top));
      }
    } else {
      var cms = [];
      for (i = 0; i < slabs.length; i++) {
        cms[i] = coplanarMask(slabs, i);
        drawSlabWalls(ctx, slabs, i, cms[i], extDx, extDy, pal);
      }
      if (getItemVal('WallShadows', true) && pal.hasShadow && extDy === extDx && pal.wallLit !== pal.wallShad) {
        for (i = 0; i < slabs.length; i++) {
          applySlabWallShadows(ctx, slabs, i, extDx, extDy, sdx, sdy, pal);
        }
      }
      for (i = 0; i < slabs.length; i++) {
        drawSlabWallEdges(ctx, slabs, i, cms[i], extDx, extDy, pal);
      }
      for (i = 0; i < slabs.length; i++) {
        drawSlabTop(ctx, slabs[i], extDx, extDy, pal.top);
      }
    }

    // Compass letters above shadows so thin strokes never clip
    if (rimStyle === 2) {
      drawVectorText(ctx, 'N', 130, 11, 5, 1.15, pal.accent);
      drawVectorText(ctx, 'E', 249, 130, 5, 1.15, pal.tick);
      drawVectorText(ctx, 'S', 130, 249, 5, 1.15, pal.tick);
      drawVectorText(ctx, 'W', 11, 130, 5, 1.15, pal.tick);
    }

    // Azimuth body dot
    if (getItemVal('ShowBodyDot', true) && pal.showDot) {
      var dl = Math.sqrt(pal.lx * pal.lx + pal.ly * pal.ly);
      if (dl > 0.03) {
        var dotR = (rimStyle === 2) ? 109 : 119;
        var bx = 130 + dotR * (pal.lx / dl);
        var by = 130 + dotR * (pal.ly / dl);
        ctx.beginPath(); ctx.arc(bx, by, 3.6, 0, Math.PI * 2);
        ctx.fillStyle = numToHex(pal.bg); ctx.fill();
        ctx.beginPath(); ctx.arc(bx, by, 2.75, 0, Math.PI * 2);
        ctx.fillStyle = numToHex(pal.dotColor); ctx.fill();
      }
    }

    // Date readout
    var dateFmt = parseInt(getItemVal('DateDisplay', 2), 10);
    if (dateFmt !== 0) {
      var ds = formatDateStr(now, dateFmt);
      var dyPos = (rimStyle === 2 && dstyle !== 1) ? 226 : dateY;
      drawVectorText(ctx, ds, 130, dyPos, 5, 1.1, pal.text);
    }

    ctx.restore();
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var presetItem = clayConfig.getItemById('palette-preset');
    var slider = document.getElementById('preview-time-slider');
    var playBtn = document.getElementById('preview-play-btn');
    var timerId = null;
    var suppressPresetSync = false;

    function currentMinutes() {
      return slider ? parseInt(slider.value, 10) : 625;
    }

    function refresh() {
      renderPreview(currentMinutes());
    }

    function updateVisibility() {
      var isFlat = parseInt(getItemVal('ShadowStyle', 1), 10) === 0;
      var solarOff = parseInt(getItemVal('SolarLightingMode', 3), 10) === 0;
      var wallShadows = clayConfig.getItemByMessageKey('WallShadows');
      var wallLit = clayConfig.getItemByMessageKey('WallLitColor');
      var wallShad = clayConfig.getItemByMessageKey('WallShadowColor');
      var wallLitHex = levelsToHex(rgbLevels(parseColor(getItemVal('WallLitColor', 0xAA0000), 0xAA0000)));
      var wallShadHex = levelsToHex(rgbLevels(parseColor(getItemVal('WallShadowColor', 0x550000), 0x550000)));
      var bodyDot = clayConfig.getItemByMessageKey('ShowBodyDot');
      if (wallShadows) { if (isFlat || solarOff || wallLitHex === wallShadHex) wallShadows.hide(); else wallShadows.show(); }
      if (wallLit) { if (isFlat || solarOff) wallLit.hide(); else wallLit.show(); }
      if (wallShad) { if (isFlat) wallShad.hide(); else wallShad.show(); }
      if (bodyDot) { if (solarOff) bodyDot.hide(); else bodyDot.show(); }
    }

    function detectPreset() {
      var key;
      for (key in PRESETS) {
        if (!PRESETS.hasOwnProperty(key)) continue;
        var pr = PRESETS[key];
        var match = true;
        for (var i = 0; i < COLOR_KEYS.length; i++) {
          var ck = COLOR_KEYS[i];
          var val = levelsToHex(rgbLevels(parseColor(getItemVal(ck, pr[ck]), pr[ck])));
          if (val !== pr[ck]) { match = false; break; }
        }
        if (match) return key;
      }
      return 'custom';
    }

    if (presetItem) {
      presetItem.on('change', function() {
        var name = presetItem.get();
        var pr = PRESETS[name];
        if (!pr) return;
        suppressPresetSync = true;
        for (var i = 0; i < COLOR_KEYS.length; i++) {
          var ck = COLOR_KEYS[i];
          var ci = clayConfig.getItemByMessageKey(ck);
          if (ci) ci.set(pr[ck]);
        }
        suppressPresetSync = false;
        updateVisibility();
        refresh();
      });
    }

    var allKeys = [
      'DigitStyle', 'ShadowStyle', 'ShadowScale', 'WallShadows', 'RimTicksStyle', 'ShowBodyDot',
      'SolarLightingMode', 'TimeMode', 'LeadingZero', 'DateDisplay'
    ].concat(COLOR_KEYS);

    for (var k = 0; k < allKeys.length; k++) {
      (function(mk) {
        var it = clayConfig.getItemByMessageKey(mk);
        if (!it) return;
        it.on('change', function() {
          if (!suppressPresetSync && COLOR_KEYS.indexOf(mk) !== -1 && presetItem) {
            suppressPresetSync = true;
            presetItem.set(detectPreset());
            suppressPresetSync = false;
          }
          if (mk === 'ShadowStyle' || mk === 'SolarLightingMode' ||
              mk === 'WallLitColor' || mk === 'WallShadowColor') {
            updateVisibility();
          }
          refresh();
        });
      })(allKeys[k]);
    }

    if (slider) {
      slider.addEventListener('input', refresh);
      slider.addEventListener('change', refresh);
    }

    var jumpBtns = document.querySelectorAll('.preview-jump-btn');
    for (var jb = 0; jb < jumpBtns.length; jb++) {
      (function(btn) {
        btn.addEventListener('click', function() {
          if (slider) {
            slider.value = btn.getAttribute('data-min');
            refresh();
          }
        });
      })(jumpBtns[jb]);
    }

    if (playBtn) {
      playBtn.addEventListener('click', function() {
        if (timerId !== null) {
          clearInterval(timerId);
          timerId = null;
          playBtn.textContent = 'Play';
        } else {
          playBtn.textContent = 'Pause';
          timerId = setInterval(function() {
            if (!slider) return;
            slider.value = (parseInt(slider.value, 10) + 10) % 1440;
            refresh();
          }, 90);
        }
      });
    }

    if (presetItem) {
      suppressPresetSync = true;
      presetItem.set(detectPreset());
      suppressPresetSync = false;
    }
    updateVisibility();
    refresh();
  });
};
