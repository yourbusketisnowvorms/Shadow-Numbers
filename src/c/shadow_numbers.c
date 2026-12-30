#include <pebble.h>
#include "app_state.h"
#include "settings.h"
#include "shadow_render.h"

static Window *s_main_window;
static Layer *s_canvas_layer;
static struct tm s_current_time;

void app_on_settings_saved(void) {
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  shadow_render_frame(ctx, bounds, &s_current_time);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  (void)units_changed;
  s_current_time = *tick_time;
  if (s_canvas_layer) {
    layer_mark_dirty(s_canvas_layer);
  }
}

static void main_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas_layer, canvas_update_proc);
  layer_add_child(root, s_canvas_layer);
}

static void main_window_unload(Window *window) {
  (void)window;
  layer_destroy(s_canvas_layer);
  s_canvas_layer = NULL;
}

static void init(void) {
  load_settings();
  time_t now = time(NULL);
  struct tm *tm_now = localtime(&now);
  if (tm_now) {
    s_current_time = *tm_now;
  }

  s_main_window = window_create();
  window_set_window_handlers(s_main_window, (WindowHandlers){
    .load = main_window_load,
    .unload = main_window_unload,
  });
  window_stack_push(s_main_window, false);

  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(512, 0);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_main_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
