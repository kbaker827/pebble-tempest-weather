#include <pebble.h>

// AppMessage keys (must match package.json appKeys)
#define KEY_TEMP              0
#define KEY_FEELS_LIKE        1
#define KEY_HUMIDITY          2
#define KEY_WIND_SPEED        3
#define KEY_WIND_DIR          4
#define KEY_UV                5
#define KEY_PRESSURE          6
#define KEY_STATION_NAME      7
#define KEY_LAST_UPDATED      8
#define KEY_WIND_GUST         9
#define KEY_SOLAR_RADIATION   10
#define KEY_PRECIP_RATE       11
#define KEY_LIGHTNING_COUNT   12
#define KEY_LIGHTNING_DIST    13
#define KEY_LIGHTNING_LAST    14
#define KEY_ERROR             99

// Inbox sized for all fields; outbox just needs a trigger byte
#define INBOX_SIZE  640
#define OUTBOX_SIZE 64

static Window    *s_window;
static Layer     *s_header_layer;
static TextLayer *s_station_layer;
static TextLayer *s_temp_layer;
static TextLayer *s_feels_layer;
static TextLayer *s_wind_layer;
static TextLayer *s_humidity_layer;
static TextLayer *s_uv_pressure_layer;
static TextLayer *s_precip_layer;
static TextLayer *s_lightning_layer;
static TextLayer *s_updated_layer;

static char s_station_buf[48];
static char s_temp_buf[12];
static char s_feels_buf[22];
static char s_wind_buf[32];
static char s_humidity_buf[16];
static char s_uv_pressure_buf[22];
static char s_precip_buf[22];
static char s_lightning_buf[40];
static char s_updated_buf[28];

// ---- Header background ----
static void header_layer_update(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  graphics_context_set_fill_color(ctx, GColorDukeBlue);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);
}

// ---- Helpers ----
static const char *wind_dir_name(int deg) {
  if (deg < 0) return "---";
  const char *dirs[] = {
    "N","NNE","NE","ENE","E","ESE","SE","SSE",
    "S","SSW","SW","WSW","W","WNW","NW","NNW"
  };
  return dirs[(int)((deg + 11.25f) / 22.5f) % 16];
}

// ---- AppMessage callbacks ----
static void inbox_received(DictionaryIterator *iter, void *ctx) {
  Tuple *error_t = dict_find(iter, KEY_ERROR);
  if (error_t) {
    snprintf(s_updated_buf, sizeof(s_updated_buf), "Err: %s", error_t->value->cstring);
    text_layer_set_text(s_updated_layer, s_updated_buf);
    return;
  }

  Tuple *station_t  = dict_find(iter, KEY_STATION_NAME);
  Tuple *temp_t     = dict_find(iter, KEY_TEMP);
  Tuple *feels_t    = dict_find(iter, KEY_FEELS_LIKE);
  Tuple *hum_t      = dict_find(iter, KEY_HUMIDITY);
  Tuple *wind_t     = dict_find(iter, KEY_WIND_SPEED);
  Tuple *gust_t     = dict_find(iter, KEY_WIND_GUST);
  Tuple *dir_t      = dict_find(iter, KEY_WIND_DIR);
  Tuple *uv_t       = dict_find(iter, KEY_UV);
  Tuple *pres_t     = dict_find(iter, KEY_PRESSURE);
  Tuple *precip_t   = dict_find(iter, KEY_PRECIP_RATE);
  Tuple *ltng_cnt_t = dict_find(iter, KEY_LIGHTNING_COUNT);
  Tuple *ltng_dst_t = dict_find(iter, KEY_LIGHTNING_DIST);
  Tuple *ltng_lst_t = dict_find(iter, KEY_LIGHTNING_LAST);
  Tuple *updated_t  = dict_find(iter, KEY_LAST_UPDATED);

  if (station_t) {
    snprintf(s_station_buf, sizeof(s_station_buf), "%s", station_t->value->cstring);
    text_layer_set_text(s_station_layer, s_station_buf);
  }

  if (temp_t) {
    snprintf(s_temp_buf, sizeof(s_temp_buf), "%d°F", temp_t->value->int32);
    text_layer_set_text(s_temp_layer, s_temp_buf);
  }

  if (feels_t) {
    snprintf(s_feels_buf, sizeof(s_feels_buf), "Feels like %d°F", feels_t->value->int32);
    text_layer_set_text(s_feels_layer, s_feels_buf);
  }

  if (wind_t && dir_t) {
    int wgust = gust_t ? gust_t->value->int32 : 0;
    snprintf(s_wind_buf, sizeof(s_wind_buf), "Wind: %d mph %s (G%d)",
             wind_t->value->int32, wind_dir_name(dir_t->value->int32), wgust);
    text_layer_set_text(s_wind_layer, s_wind_buf);
  }

  if (hum_t) {
    snprintf(s_humidity_buf, sizeof(s_humidity_buf), "Humidity: %d%%", hum_t->value->int32);
    text_layer_set_text(s_humidity_layer, s_humidity_buf);
  }

  if (uv_t && pres_t) {
    snprintf(s_uv_pressure_buf, sizeof(s_uv_pressure_buf),
             "UV: %d  |  %d mb", uv_t->value->int32, pres_t->value->int32);
    text_layer_set_text(s_uv_pressure_layer, s_uv_pressure_buf);
  }

  if (precip_t) {
    int pr = precip_t->value->int32;
    snprintf(s_precip_buf, sizeof(s_precip_buf), "Rain: %d.%02d in/hr", pr / 100, pr % 100);
    text_layer_set_text(s_precip_layer, s_precip_buf);
  }

  // Lightning: show count/hr, distance, and time of last strike on one line
  if (ltng_cnt_t) {
    int count = ltng_cnt_t->value->int32;
    int dist  = ltng_dst_t ? ltng_dst_t->value->int32 : 0;
    const char *last = (ltng_lst_t && ltng_lst_t->value->cstring[0])
                       ? ltng_lst_t->value->cstring : "None";

    if (count > 0) {
      snprintf(s_lightning_buf, sizeof(s_lightning_buf),
               "Ltng: %d/hr  %dmi  %s", count, dist, last);
    } else {
      snprintf(s_lightning_buf, sizeof(s_lightning_buf), "Ltng: No recent strikes");
    }
    text_layer_set_text(s_lightning_layer, s_lightning_buf);
  }

  if (updated_t) {
    snprintf(s_updated_buf, sizeof(s_updated_buf), "Updated: %s", updated_t->value->cstring);
    text_layer_set_text(s_updated_layer, s_updated_buf);
  }
}

static void inbox_dropped(AppMessageResult reason, void *ctx) {
  text_layer_set_text(s_updated_layer, "Err: msg dropped");
}

static void outbox_failed(DictionaryIterator *iter, AppMessageResult reason, void *ctx) {
  text_layer_set_text(s_updated_layer, "Err: send failed");
}

// ---- Window setup ----
// Layout fits the 144×168 basalt screen exactly.
// Rows (px): header=22, temp=42, feels=14, wind=18, hum=14, uv_pres=14,
//            rain=14, lightning=14, updated=16  → total=168
static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  bool is_round = PBL_IF_ROUND_ELSE(true, false);
  int x_pad = is_round ? 18 : 4;
  int w     = bounds.size.w - (x_pad * 2);
  int y     = 0;

  // ── Blue header ──────────────────────────────────────────
  s_header_layer = layer_create(GRect(0, 0, bounds.size.w, 22));
  layer_set_update_proc(s_header_layer, header_layer_update);
  layer_add_child(root, s_header_layer);

  s_station_layer = text_layer_create(GRect(x_pad, 0, w, 22));
  text_layer_set_background_color(s_station_layer, GColorClear);
  text_layer_set_text_color(s_station_layer, GColorWhite);
  text_layer_set_font(s_station_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
  text_layer_set_text_alignment(s_station_layer, GTextAlignmentCenter);
  text_layer_set_text(s_station_layer, "Tempest Weather");
  layer_add_child(root, text_layer_get_layer(s_station_layer));
  y = 22;

  // ── Temperature (large) ───────────────────────────────────
  s_temp_layer = text_layer_create(GRect(x_pad, y, w, 42));
  text_layer_set_background_color(s_temp_layer, GColorClear);
  text_layer_set_text_color(s_temp_layer, GColorBlack);
  text_layer_set_font(s_temp_layer, fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD));
  text_layer_set_text_alignment(s_temp_layer, GTextAlignmentCenter);
  text_layer_set_text(s_temp_layer, "--°F");
  layer_add_child(root, text_layer_get_layer(s_temp_layer));
  y += 42;

  // ── Feels like ────────────────────────────────────────────
  s_feels_layer = text_layer_create(GRect(x_pad, y, w, 14));
  text_layer_set_background_color(s_feels_layer, GColorClear);
  text_layer_set_text_color(s_feels_layer, GColorDarkGray);
  text_layer_set_font(s_feels_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_feels_layer, GTextAlignmentCenter);
  text_layer_set_text(s_feels_layer, "");
  layer_add_child(root, text_layer_get_layer(s_feels_layer));
  y += 14;

  // ── Wind (GOTHIC_18 — most safety-critical field) ─────────
  s_wind_layer = text_layer_create(GRect(x_pad, y, w, 18));
  text_layer_set_background_color(s_wind_layer, GColorClear);
  text_layer_set_text_color(s_wind_layer, GColorBlack);
  text_layer_set_font(s_wind_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18));
  text_layer_set_text(s_wind_layer, "Wind: -- mph");
  layer_add_child(root, text_layer_get_layer(s_wind_layer));
  y += 18;

  // ── Humidity ──────────────────────────────────────────────
  s_humidity_layer = text_layer_create(GRect(x_pad, y, w, 14));
  text_layer_set_background_color(s_humidity_layer, GColorClear);
  text_layer_set_text_color(s_humidity_layer, GColorBlack);
  text_layer_set_font(s_humidity_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text(s_humidity_layer, "Humidity: --%");
  layer_add_child(root, text_layer_get_layer(s_humidity_layer));
  y += 14;

  // ── UV + Pressure ─────────────────────────────────────────
  s_uv_pressure_layer = text_layer_create(GRect(x_pad, y, w, 14));
  text_layer_set_background_color(s_uv_pressure_layer, GColorClear);
  text_layer_set_text_color(s_uv_pressure_layer, GColorBlack);
  text_layer_set_font(s_uv_pressure_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text(s_uv_pressure_layer, "UV: --  |  -- mb");
  layer_add_child(root, text_layer_get_layer(s_uv_pressure_layer));
  y += 14;

  // ── Precipitation ─────────────────────────────────────────
  s_precip_layer = text_layer_create(GRect(x_pad, y, w, 14));
  text_layer_set_background_color(s_precip_layer, GColorClear);
  text_layer_set_text_color(s_precip_layer, GColorBlack);
  text_layer_set_font(s_precip_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text(s_precip_layer, "Rain: 0.00 in/hr");
  layer_add_child(root, text_layer_get_layer(s_precip_layer));
  y += 14;

  // ── Lightning ─────────────────────────────────────────────
  s_lightning_layer = text_layer_create(GRect(x_pad, y, w, 14));
  text_layer_set_background_color(s_lightning_layer, GColorClear);
  // Yellow on color watches; black on aplite (1-bit display)
  text_layer_set_text_color(s_lightning_layer,
                            PBL_IF_COLOR_ELSE(GColorChromeYellow, GColorBlack));
  text_layer_set_font(s_lightning_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text(s_lightning_layer, "Ltng: --");
  layer_add_child(root, text_layer_get_layer(s_lightning_layer));
  y += 14;

  // ── Last updated / error (bottom) ────────────────────────
  s_updated_layer = text_layer_create(GRect(x_pad, bounds.size.h - 16, w, 16));
  text_layer_set_background_color(s_updated_layer, GColorClear);
  text_layer_set_text_color(s_updated_layer, GColorDarkGray);
  text_layer_set_font(s_updated_layer, fonts_get_system_font(FONT_KEY_GOTHIC_14));
  text_layer_set_text_alignment(s_updated_layer, GTextAlignmentCenter);
  text_layer_set_text(s_updated_layer, "Loading...");
  layer_add_child(root, text_layer_get_layer(s_updated_layer));
}

static void window_unload(Window *window) {
  text_layer_destroy(s_station_layer);
  text_layer_destroy(s_temp_layer);
  text_layer_destroy(s_feels_layer);
  text_layer_destroy(s_wind_layer);
  text_layer_destroy(s_humidity_layer);
  text_layer_destroy(s_uv_pressure_layer);
  text_layer_destroy(s_precip_layer);
  text_layer_destroy(s_lightning_layer);
  text_layer_destroy(s_updated_layer);
  layer_destroy(s_header_layer);
}

// ---- App lifecycle ----
static void request_weather(void) {
  DictionaryIterator *out;
  if (app_message_outbox_begin(&out) == APP_MSG_OK) {
    dict_write_uint8(out, 0, 1);
    app_message_outbox_send();
  }
}

static void init(void) {
  app_message_register_inbox_received(inbox_received);
  app_message_register_inbox_dropped(inbox_dropped);
  app_message_register_outbox_failed(outbox_failed);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);

  s_window = window_create();
  window_set_background_color(s_window, GColorWhite);
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  request_weather();
}

static void deinit(void) {
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
