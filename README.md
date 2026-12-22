# Tempest Weather — Pebble Watchapp

[![Buy Me a Coffee](https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png)](https://buymeacoffee.com/goofoo)

A Pebble watchapp that displays live data from your [WeatherFlow Tempest](https://weatherflow.com/tempest-weather-system/) weather station.

## What it shows

| Field | Details |
|---|---|
| Temperature | Current air temp in °F |
| Feels Like | Apparent temperature in °F |
| Wind | Speed (mph), gust, and compass direction |
| Humidity | Relative humidity % |
| UV Index | Current UV index |
| Pressure | Sea-level pressure in mb |
| Precipitation | Current rain rate in/hr |
| Lightning | Strikes in the last hour, distance to last strike (mi), and time of last strike — displayed in yellow on color watches |
| Updated | Timestamp of the last observation |

## Setup

### 1. Get your Tempest API token

1. Log in to [tempestwx.com](https://tempestwx.com)
2. Go to **Settings → Data Authorizations** (or visit [tempestwx.com/settings/tokens](https://tempestwx.com/settings/tokens))
3. Create a new personal-use token — copy it

### 2. Find your Station ID

1. On [tempestwx.com](https://tempestwx.com), open your station
2. The station ID is in the URL: `tempestwx.com/station/**12345**/grid`

### 3. Configure the app

Open `src/pkjs/index.js` and fill in your credentials:

```js
var CONFIG = {
  STATION_ID: '12345',          // ← your station ID (number)
  API_TOKEN:  'xxxxxxxx-...'    // ← your API token
};
```

### 4. Build and install

You need the [Pebble SDK](https://developer.rebble.io/developer.pebble.com/sdk/index.html) installed (or use [CloudPebble](https://cloudpebble.net)).

```bash
pebble build
pebble install --phone <YOUR_PHONE_IP>
```

Or sideload the `.pbw` from `build/` via the Pebble app.

## Supported watches

| Platform | Watch |
|---|---|
| aplite | Pebble (original), Pebble Steel |
| basalt | Pebble Time, Pebble Time Steel |
| chalk | Pebble Time Round |
| diorite | Pebble 2 |
| emery | Pebble Time 2 |

## How it works

- The **C watchapp** opens an AppMessage channel and sends a trigger to the phone when launched
- The **phone-side JavaScript** (`src/pkjs/index.js`) calls the [Tempest REST API](https://weatherflow.github.io/Tempest/api/swagger/) and packages the observation into an AppMessage dictionary
- The watch receives the dictionary and updates all the text layers

## API reference

Uses: `GET https://swd.weatherflow.com/swd/rest/observations/station/{station_id}?token={token}`

Full Tempest API docs: [weatherflow.github.io/Tempest/api/](https://weatherflow.github.io/Tempest/api/)

## License

MIT
