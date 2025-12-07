#include <pebble.h>

// Hand dimensions
#define HOUR_HAND_LENGTH 45
#define MINUTE_HAND_LENGTH 70
#define HAND_WIDTH 7

// Colors
#define BACKGROUND_COLOR GColorBlack
#define FOREGROUND_COLOR GColorWhite

static Window *s_main_window;
static Layer *s_clock_layer;

// Draw the watchface
void draw_watchface(Layer *layer, GContext *ctx) {
  // Get layer bounds for dynamic sizing
  GRect bounds = layer_get_bounds(layer);
  int center_x = bounds.size.w / 2;
  int center_y = bounds.size.h / 2;
  
  // Get current time
  time_t temp = time(NULL);
  struct tm *tick_time = localtime(&temp);
  
  // Clear the background
  graphics_context_set_fill_color(ctx, BACKGROUND_COLOR);
  graphics_fill_rect(ctx, GRect(0, 0, bounds.size.w, bounds.size.h), 0, GCornerNone);
  
  // Draw center dot
  graphics_context_set_fill_color(ctx, FOREGROUND_COLOR);
  graphics_fill_circle(ctx, GPoint(center_x, center_y), 3);
  
  // Calculate hand angles
  // Hour hand: 30 degrees per hour + 0.5 degrees per minute
  int hour_angle = (tick_time->tm_hour % 12) * 30 + tick_time->tm_min / 2;
  // Minute hand: 6 degrees per minute
  int minute_angle = tick_time->tm_min * 6;
  
  // Draw hour hand
  graphics_context_set_stroke_color(ctx, FOREGROUND_COLOR);
  graphics_context_set_stroke_width(ctx, HAND_WIDTH);
  int32_t hour_angle_rad = TRIG_MAX_ANGLE * hour_angle / 360;
  int hour_x_end = center_x + (sin_lookup(hour_angle_rad) * HOUR_HAND_LENGTH / TRIG_MAX_RATIO);
  int hour_y_end = center_y - (cos_lookup(hour_angle_rad) * HOUR_HAND_LENGTH / TRIG_MAX_RATIO);
  graphics_draw_line(ctx, GPoint(center_x, center_y), GPoint(hour_x_end, hour_y_end));
  
  // Draw minute hand
  int32_t minute_angle_rad = TRIG_MAX_ANGLE * minute_angle / 360;
  int minute_x_end = center_x + (sin_lookup(minute_angle_rad) * MINUTE_HAND_LENGTH / TRIG_MAX_RATIO);
  int minute_y_end = center_y - (cos_lookup(minute_angle_rad) * MINUTE_HAND_LENGTH / TRIG_MAX_RATIO);
  graphics_draw_line(ctx, GPoint(center_x, center_y), GPoint(minute_x_end, minute_y_end));
}

// Handle minute tick - mark layer dirty to trigger redraw
static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  layer_mark_dirty(s_clock_layer);
}

// Main window load handler
static void main_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);
  
  // Create clock layer
  s_clock_layer = layer_create(bounds);
  layer_set_update_proc(s_clock_layer, draw_watchface);
  layer_add_child(window_layer, s_clock_layer);
}

// Main window unload handler
static void main_window_unload(Window *window) {
  layer_destroy(s_clock_layer);
}

// Initialize the app
static void init(void) {
  // Create main window
  s_main_window = window_create();
  window_set_background_color(s_main_window, BACKGROUND_COLOR);
  window_set_window_handlers(s_main_window, (WindowHandlers) {
    .load = main_window_load,
    .unload = main_window_unload,
  });
  
  // Show the window
  window_stack_push(s_main_window, true);
  
  // Subscribe to time updates
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

// Deinitialize the app
static void deinit(void) {
  tick_timer_service_unsubscribe();
  window_destroy(s_main_window);
}

// Main entry point
int main(void) {
  init();
  app_event_loop();
  deinit();
}

