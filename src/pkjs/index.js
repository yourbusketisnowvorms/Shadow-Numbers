var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var customClay = require('./custom-clay');
var messageKeys = require('message_keys');

// Ported from sibling project 24_hour_hand/src/pkjs/index.js
var LOCATION_STORAGE_KEY = 'cached_location';
var SOLAR_LIGHT_OFF = 0;
var LOCATION_MAX_AGE_MS = 6 * 60 * 60 * 1000; // 6 hours
var LOCATION_MIN_DELTA_E4 = 100;              // 0.01 deg (~1 km)

var clay = new Clay(clayConfig, customClay, {
  autoHandleEvents: false,
  userData: {
    location: getCachedLocation()
  }
});

function getCachedLocation() {
  try {
    var raw = localStorage.getItem(LOCATION_STORAGE_KEY);
    if (!raw) {
      return null;
    }
    var parsed = JSON.parse(raw);
    if (parsed && typeof parsed.lat === 'number' && typeof parsed.lon === 'number') {
      return {
        lat: parsed.lat,
        lon: parsed.lon,
        ts: (typeof parsed.ts === 'number') ? parsed.ts : 0
      };
    }
  } catch (e) {
    console.log('Failed to read cached location: ' + e);
  }
  return null;
}

function saveCachedLocation(lat, lon) {
  var loc = { lat: lat, lon: lon, ts: Date.now() };
  try {
    localStorage.setItem(LOCATION_STORAGE_KEY, JSON.stringify(loc));
  } catch (e) {
    console.log('Failed to cache location: ' + e);
  }
  return loc;
}

function isLocationCacheFresh(loc) {
  if (!loc || !loc.ts) {
    return false;
  }
  var age = Date.now() - loc.ts;
  return age >= 0 && age < LOCATION_MAX_AGE_MS;
}

function hasLocationChanged(prevLoc, nextLoc) {
  if (!prevLoc) {
    return true;
  }
  var prevLatE4 = Math.round(prevLoc.lat * 10000);
  var prevLonE4 = Math.round(prevLoc.lon * 10000);
  var nextLatE4 = Math.round(nextLoc.lat * 10000);
  var nextLonE4 = Math.round(nextLoc.lon * 10000);
  return Math.abs(nextLatE4 - prevLatE4) >= LOCATION_MIN_DELTA_E4 ||
         Math.abs(nextLonE4 - prevLonE4) >= LOCATION_MIN_DELTA_E4;
}

function sendLocationToWatch(loc) {
  if (!loc) {
    return;
  }
  var dict = {};
  dict[messageKeys.LocationLat] = Math.round(loc.lat * 10000);
  dict[messageKeys.LocationLon] = Math.round(loc.lon * 10000);
  Pebble.sendAppMessage(
    dict,
    function() {
      console.log('Sent location to watch');
    },
    function(err) {
      console.log('Failed to send location: ' + JSON.stringify(err));
    }
  );
}

function fetchLocationAndSend(forceSend) {
  if (!navigator.geolocation || !navigator.geolocation.getCurrentPosition) {
    console.log('Geolocation unavailable');
    return;
  }
  var prevLoc = getCachedLocation();
  navigator.geolocation.getCurrentPosition(
    function(pos) {
      var loc = saveCachedLocation(pos.coords.latitude, pos.coords.longitude);
      if (forceSend || hasLocationChanged(prevLoc, loc)) {
        sendLocationToWatch(loc);
      } else {
        console.log('Location unchanged (<0.01 deg); skipping sendAppMessage');
      }
    },
    function(err) {
      console.log('Geolocation error: ' + (err && err.message ? err.message : JSON.stringify(err)));
    },
    { timeout: 15000, maximumAge: LOCATION_MAX_AGE_MS }
  );
}

function isSolarEnabledInStorage() {
  try {
    var raw = localStorage.getItem('clay-settings');
    if (!raw) {
      return true; // Default is SOLAR_LIGHT_FULL
    }
    var saved = JSON.parse(raw);
    if (saved && saved.SolarLightingMode !== undefined) {
      return parseInt(saved.SolarLightingMode, 10) !== SOLAR_LIGHT_OFF;
    }
    return true;
  } catch (e) {
    return true;
  }
}

Pebble.addEventListener('ready', function() {
  if (isSolarEnabledInStorage() && !isLocationCacheFresh(getCachedLocation())) {
    fetchLocationAndSend(false);
  }
});

Pebble.addEventListener('showConfiguration', function() {
  clay.meta.userData = {
    location: getCachedLocation()
  };
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    return;
  }

  var dict = clay.getSettings(e.response);
  var solarEnabled = parseInt(dict[messageKeys.SolarLightingMode], 10) !== SOLAR_LIGHT_OFF;
  var cached = solarEnabled ? getCachedLocation() : null;
  if (solarEnabled && cached) {
    dict[messageKeys.LocationLat] = Math.round(cached.lat * 10000);
    dict[messageKeys.LocationLon] = Math.round(cached.lon * 10000);
  }

  Pebble.sendAppMessage(
    dict,
    function() {
      console.log('Sent config data to watch');
      if (solarEnabled && !isLocationCacheFresh(cached)) {
        fetchLocationAndSend(false);
      }
    },
    function(err) {
      console.log('Failed to send config data: ' + JSON.stringify(err));
      if (solarEnabled && !isLocationCacheFresh(cached)) {
        fetchLocationAndSend(true);
      }
    }
  );
});
