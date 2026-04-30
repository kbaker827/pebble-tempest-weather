// Tempest Weather Station — Pebble Phone-side JS
// Configure your Tempest API token and station ID below.
// Get your token at: https://tempestwx.com/settings/tokens

var CONFIG = {
  STATION_ID: 'YOUR_STATION_ID',   // e.g. 12345
  API_TOKEN:  'YOUR_API_TOKEN'     // e.g. 'xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx'
};

var API_URL = 'https://swd.weatherflow.com/swd/rest/observations/station/' +
              CONFIG.STATION_ID + '?token=' + CONFIG.API_TOKEN;

// Celsius → Fahrenheit
function toF(c) {
  return Math.round(c * 9 / 5 + 32);
}

// m/s → mph
function toMph(ms) {
  return Math.round(ms * 2.237);
}

// hPa → mb (they are the same unit, just round it)
function toMb(hpa) {
  return Math.round(hpa);
}

// Format HH:MM from a Unix timestamp
function formatTime(ts) {
  var d = new Date(ts * 1000);
  var h = d.getHours();
  var m = d.getMinutes();
  var ampm = h >= 12 ? 'PM' : 'AM';
  h = h % 12 || 12;
  return h + ':' + (m < 10 ? '0' : '') + m + ' ' + ampm;
}

function fetchAndSend() {
  var xhr = new XMLHttpRequest();
  xhr.open('GET', API_URL, true);
  xhr.timeout = 15000;

  xhr.onload = function() {
    if (xhr.status !== 200) {
      Pebble.sendAppMessage({ '99': 'HTTP ' + xhr.status });
      return;
    }

    var data;
    try {
      data = JSON.parse(xhr.responseText);
    } catch (e) {
      Pebble.sendAppMessage({ '99': 'Parse error' });
      return;
    }

    if (!data.obs || data.obs.length === 0) {
      Pebble.sendAppMessage({ '99': 'No obs data' });
      return;
    }

    var obs = data.obs[0];

    // Tempest observation fields (named keys in REST API response)
    var stationName   = data.station_name   || 'Tempest Station';
    var tempC         = obs.air_temperature          || 0;
    var feelsC        = obs.feels_like               || tempC;
    var humidity      = Math.round(obs.relative_humidity || 0);
    var windMs        = obs.wind_avg                 || 0;
    var windGustMs    = obs.wind_gust                || 0;
    var windDir       = Math.round(obs.wind_direction || 0);
    var uvIndex       = Math.round(obs.uv            || 0);
    var pressureHpa   = obs.sea_level_pressure || obs.station_pressure || 0;
    var precipRateIn  = obs.precip            || 0;  // mm — convert below
    var timestamp     = obs.timestamp                || 0;

    // Lightning fields
    var lightningCount = obs.lightning_strike_count_last_1hr || 0;
    var lightningDistKm = obs.lightning_strike_last_distance || 0;
    var lightningEpoch  = obs.lightning_strike_last_epoch    || 0;

    // precip_rate comes in mm/min from some endpoints; REST obs uses mm total
    // We'll display it as-is scaled to in/hr (1 mm/hr = 0.03937 in/hr)
    var precipRateInHr = Math.round(precipRateIn * 0.03937 * 100); // hundredths of inch/hr

    // km → miles, rounded
    var lightningDistMi = Math.round(lightningDistKm * 0.621371);

    var lightningLastStr = (lightningEpoch > 0) ? formatTime(lightningEpoch) : 'None';

    var msg = {
      '0':  toF(tempC),
      '1':  toF(feelsC),
      '2':  humidity,
      '3':  toMph(windMs),
      '4':  windDir,
      '5':  uvIndex,
      '6':  toMb(pressureHpa),
      '7':  stationName.substring(0, 46),
      '8':  formatTime(timestamp),
      '9':  toMph(windGustMs),
      '10': 0,
      '11': precipRateInHr,
      '12': lightningCount,
      '13': lightningDistMi,
      '14': lightningLastStr
    };

    Pebble.sendAppMessage(msg, function() {
      console.log('Weather data sent successfully');
    }, function(e) {
      console.log('Failed to send weather: ' + JSON.stringify(e));
    });
  };

  xhr.onerror = function() {
    Pebble.sendAppMessage({ '99': 'Network error' });
  };

  xhr.ontimeout = function() {
    Pebble.sendAppMessage({ '99': 'Request timeout' });
  };

  xhr.send();
}

// ---- Pebble event handlers ----
Pebble.addEventListener('ready', function() {
  console.log('PebbleKit JS ready');
  fetchAndSend();
});

Pebble.addEventListener('appmessage', function(e) {
  console.log('Got message from watch, refreshing data');
  fetchAndSend();
});
