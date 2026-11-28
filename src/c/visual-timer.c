// Visual Timer: a countdown timer that shows the time left as a red wedge on a
// dial. The wedge shrinks as the time runs out.
//
// How it saves battery:
// - The app does not count. When a timer starts, it writes down the moment the
//   timer ends and works out the time left from that whenever it needs to.
// - It asks the watch to open the app at that moment (a "wakeup"), so the timer
//   still goes off after you leave the app. A closed app uses no battery.
// - While the app is open, the screen is redrawn once a minute, not once a
//   second.

#include <pebble.h>

// ---------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------

#define STEP_MINUTES 5        // one press of plus or minus
#define MIN_MINUTES 5         // shortest timer
#define MAX_MINUTES 120       // longest timer
#define DEFAULT_MINUTES 20    // the very first time the app is opened
#define SMALL_DIAL_MINUTES 60 // a full circle, for timers up to an hour
#define LARGE_DIAL_MINUTES 120  // a full circle, for longer timers

// Holding plus or minus repeats the press this often.
#define HOLD_REPEAT_MS 150

// The watch refuses a wakeup less than 30 seconds ahead.
#define WAKEUP_MIN_SECONDS 31
// The watch also refuses a wakeup within a minute of another app's wakeup.
// The timer then ends a minute later; this is how many times it may move.
#define WAKEUP_ATTEMPTS 4
#define NO_WAKEUP (-1)

// Room for one settings message from the phone, in bytes.
#define SETTINGS_INBOX_SIZE 64

// Three short buzzes when the time is up: on, off, on, off, on (milliseconds).
static const uint32_t TIME_UP_VIBRATION[] = {400, 200, 400, 200, 400};

// Where the timer is kept between launches. The numbers are only labels.
#define KEY_DURATION 1   // minutes last chosen
#define KEY_STATE 2      // set, running or paused
#define KEY_END_TIME 3   // running: the moment the timer ends
#define KEY_REMAINING 4  // paused: seconds left
#define KEY_WAKEUP_ID 5  // the watch's ticket number for the wakeup
#define KEY_NUMBERS_INSIDE 6  // setting: dial numbers inside the dial
#define KEY_WEDGE_COLOUR 7    // setting: colour of the wedge

// ---------------------------------------------------------------------------
// Layout (Pebble Time 2: 200 x 228, with the action bar on the right)
// ---------------------------------------------------------------------------

// The dial comes in two sizes. With its numbers outside it needs room around
// it; with the numbers inside it can fill the width.
#define SMALL_DIAL_RADIUS 60
#define SMALL_DIAL_CENTER_Y 82
#define LARGE_DIAL_RADIUS 76
#define LARGE_DIAL_CENTER_Y 81
#define HUB_RADIUS 6          // the black circle at the centre of the dial
#define TICK_SHORT 5          // length of a small tick mark
#define TICK_LONG 9           // length of every fifth tick mark
#define NUMBER_GAP 4          // space between the dial and numbers outside it
#define NUMBER_INSET 14       // numbers inside: distance from the dial's edge

// Gothic 18 Bold: digits are 11 pixels tall and start 7 pixels below the top
// of their text box.
#define NUMBER_BOX_HEIGHT 22
#define NUMBER_BOX_WIDTH 30
#define NUMBER_DIGIT_HEIGHT 11
#define NUMBER_DIGIT_TOP 7

#define CLOCK_BOX_TOP 162     // the time of day
#define CLOCK_BOX_HEIGHT 36
#define INFO_BOX_TOP 197      // "20m left · Ends 10:50"
#define INFO_BOX_HEIGHT 22
#define INFO_GAP 4            // space between the bold and the regular part

// ---------------------------------------------------------------------------
// The timer
// ---------------------------------------------------------------------------

typedef enum {
  STATE_SET,      // choosing the duration
  STATE_RUNNING,  // counting down
  STATE_PAUSED,   // stopped for a moment, time left is kept
  STATE_DONE      // time is up
} TimerState;

static TimerState s_state = STATE_SET;
static int s_duration_min = DEFAULT_MINUTES;
static time_t s_end_time;          // running or done: when the timer ends
static int32_t s_remaining_sec;    // paused: seconds left
static WakeupId s_wakeup_id = NO_WAKEUP;
static AppTimer *s_end_timer;      // goes off at the end while the app is open

// Settings, chosen on the phone.
static bool s_numbers_inside = false;
static GColor s_wedge_colour;

static Window *s_window;
static ActionBarLayer *s_action_bar;
static Layer *s_dial_layer;
static TextLayer *s_clock_layer;
static Layer *s_info_layer;
static GBitmap *s_icon_plus, *s_icon_minus, *s_icon_play, *s_icon_pause,
    *s_icon_stop, *s_icon_restart;

static char s_clock_text[8];
static char s_info_main[24];  // bold: "1h 15m left"
static char s_info_rest[24];  // regular: "· Ends 10:50"

static void prv_refresh(void);

// The dial shows one hour, or two hours for a timer longer than an hour.
static int prv_dial_minutes(void) {
  return s_duration_min > SMALL_DIAL_MINUTES ? LARGE_DIAL_MINUTES
                                             : SMALL_DIAL_MINUTES;
}

static int32_t prv_seconds_left(void) {
  switch (s_state) {
    case STATE_SET:
      return s_duration_min * SECONDS_PER_MINUTE;
    case STATE_RUNNING: {
      const int32_t left = s_end_time - time(NULL);
      return left > 0 ? left : 0;
    }
    case STATE_PAUSED:
      return s_remaining_sec;
    default:
      return 0;
  }
}

// Whole minutes left, as shown on the screen. While running they are counted
// in clock minutes, so the time of day plus the minutes left gives the end
// time. With 14 minutes and 50 seconds to go this says 14, like the minutes on
// a digital countdown.
static int prv_minutes_left(void) {
  switch (s_state) {
    case STATE_SET:
      return s_duration_min;
    case STATE_RUNNING: {
      const int minutes = s_end_time / SECONDS_PER_MINUTE -
                          time(NULL) / SECONDS_PER_MINUTE;
      return minutes > 0 ? minutes : 0;
    }
    case STATE_PAUSED:
      return (s_remaining_sec + SECONDS_PER_MINUTE - 1) / SECONDS_PER_MINUTE;
    default:
      return 0;
  }
}

static void prv_save(void) {
  // "Time is up" is not kept: the next launch starts at the setting screen.
  persist_write_int(KEY_STATE, s_state == STATE_DONE ? STATE_SET : s_state);
  persist_write_int(KEY_DURATION, s_duration_min);
  persist_write_int(KEY_END_TIME, s_end_time);
  persist_write_int(KEY_REMAINING, s_remaining_sec);
  persist_write_int(KEY_WAKEUP_ID, s_wakeup_id);
  persist_write_bool(KEY_NUMBERS_INSIDE, s_numbers_inside);
  persist_write_int(KEY_WEDGE_COLOUR, s_wedge_colour.argb);
}

static void prv_load(void) {
  s_wedge_colour = GColorRed;
  s_numbers_inside = persist_read_bool(KEY_NUMBERS_INSIDE);
  if (persist_exists(KEY_WEDGE_COLOUR)) {
    s_wedge_colour.argb = persist_read_int(KEY_WEDGE_COLOUR);
  }
  if (!persist_exists(KEY_DURATION)) {
    return;  // first launch: keep the defaults
  }
  s_duration_min = persist_read_int(KEY_DURATION);
  if (s_duration_min < MIN_MINUTES || s_duration_min > MAX_MINUTES) {
    s_duration_min = DEFAULT_MINUTES;
  }
  s_state = persist_read_int(KEY_STATE);
  s_end_time = persist_read_int(KEY_END_TIME);
  s_remaining_sec = persist_read_int(KEY_REMAINING);
  s_wakeup_id = persist_read_int(KEY_WAKEUP_ID);
}

// Drops both alarms: the one inside the app and the watch's wakeup.
static void prv_cancel_alarms(void) {
  if (s_end_timer) {
    app_timer_cancel(s_end_timer);
    s_end_timer = NULL;
  }
  if (s_wakeup_id >= 0) {
    wakeup_cancel(s_wakeup_id);
    s_wakeup_id = NO_WAKEUP;
  }
}

static void prv_finish(bool vibrate) {
  if (s_state != STATE_RUNNING) {
    return;
  }
  APP_LOG(APP_LOG_LEVEL_INFO, "Time is up, %d s after the end time",
          (int)(time(NULL) - s_end_time));
  prv_cancel_alarms();
  s_state = STATE_DONE;
  if (vibrate) {
    vibes_enqueue_custom_pattern((VibePattern){
        .durations = TIME_UP_VIBRATION,
        .num_segments = ARRAY_LENGTH(TIME_UP_VIBRATION),
    });
  }
  prv_save();
  prv_refresh();
}

static void prv_end_timer_callback(void *context) {
  s_end_timer = NULL;
  prv_finish(true);
}

// The watch calls this when the wakeup arrives while the app is open.
static void prv_wakeup_handler(WakeupId id, int32_t cookie) {
  prv_finish(true);
}

// The alarm for while the app is open. It is exact to the second.
static void prv_start_end_timer(void) {
  const int32_t left = prv_seconds_left();
  s_end_timer = app_timer_register(left * 1000, prv_end_timer_callback, NULL);
}

// Starts counting down from the given number of seconds.
static void prv_run_for(int32_t seconds) {
  prv_cancel_alarms();
  s_end_time = time(NULL) + seconds;

  // The alarm for after the app is closed: ask the watch to open the app at
  // the end time.
  if (seconds >= WAKEUP_MIN_SECONDS) {
    time_t wake_time = s_end_time;
    for (int attempt = 0; attempt < WAKEUP_ATTEMPTS; attempt++) {
      const WakeupId id = wakeup_schedule(wake_time, 0, true);
      if (id >= 0) {
        s_wakeup_id = id;
        s_end_time = wake_time;
        break;
      }
      if (id != E_RANGE) {
        break;  // refused for another reason; a later time will not help
      }
      wake_time += SECONDS_PER_MINUTE;  // another app's wakeup is in the way
    }
    if (s_wakeup_id < 0) {
      APP_LOG(APP_LOG_LEVEL_WARNING, "No wakeup: the alert needs the app open");
    }
  }

  s_state = STATE_RUNNING;
  prv_start_end_timer();
  prv_save();
  prv_refresh();
}

static void prv_pause(void) {
  s_remaining_sec = prv_seconds_left();
  prv_cancel_alarms();
  s_state = STATE_PAUSED;
  prv_save();
  prv_refresh();
}

// Back to the setting screen, at the duration that was chosen.
static void prv_stop(void) {
  prv_cancel_alarms();
  s_state = STATE_SET;
  prv_save();
  prv_refresh();
}

static void prv_change_duration(int by_minutes) {
  int minutes = s_duration_min + by_minutes;
  if (minutes < MIN_MINUTES) {
    minutes = MIN_MINUTES;
  }
  if (minutes > MAX_MINUTES) {
    minutes = MAX_MINUTES;
  }
  s_duration_min = minutes;
  prv_refresh();
}

// ---------------------------------------------------------------------------
// Buttons
// ---------------------------------------------------------------------------

// Top button: plus while setting, otherwise start the same duration again.
static void prv_up_click_handler(ClickRecognizerRef recognizer, void *context) {
  if (s_state == STATE_SET) {
    prv_change_duration(STEP_MINUTES);
  } else if (!click_recognizer_is_repeating(recognizer)) {
    prv_run_for(s_duration_min * SECONDS_PER_MINUTE);
  }
}

// Middle button: start, pause or carry on.
static void prv_select_click_handler(ClickRecognizerRef recognizer,
                                     void *context) {
  switch (s_state) {
    case STATE_SET:
      prv_run_for(s_duration_min * SECONDS_PER_MINUTE);
      break;
    case STATE_RUNNING:
      prv_pause();
      break;
    case STATE_PAUSED:
      prv_run_for(s_remaining_sec);
      break;
    default:
      break;
  }
}

// Bottom button: minus while setting, otherwise stop.
static void prv_down_click_handler(ClickRecognizerRef recognizer,
                                   void *context) {
  if (s_state == STATE_SET) {
    prv_change_duration(-STEP_MINUTES);
  } else if (!click_recognizer_is_repeating(recognizer)) {
    prv_stop();
  }
}

static void prv_click_config_provider(void *context) {
  // "Repeating" makes a held button count as many presses.
  window_single_repeating_click_subscribe(BUTTON_ID_UP, HOLD_REPEAT_MS,
                                          prv_up_click_handler);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
  window_single_repeating_click_subscribe(BUTTON_ID_DOWN, HOLD_REPEAT_MS,
                                          prv_down_click_handler);
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

// Writes a time of day such as "10:50", following the watch's 12 or 24 hour
// setting.
static void prv_format_clock(time_t when, char *buffer, size_t size) {
  const bool is_24h = clock_is_24h_style();
  strftime(buffer, size, is_24h ? "%H:%M" : "%I:%M", localtime(&when));
  if (!is_24h && buffer[0] == '0') {
    memmove(buffer, buffer + 1, strlen(buffer));  // "09:30" becomes "9:30"
  }
}

static void prv_draw_number(GContext *ctx, int number, GRect box,
                            GTextAlignment alignment) {
  char text[4];
  snprintf(text, sizeof(text), "%d", number);
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                     box, GTextOverflowModeTrailingEllipsis, alignment, NULL);
}

static void prv_dial_update_proc(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  const int center_x = bounds.size.w / 2;
  const int radius = s_numbers_inside ? LARGE_DIAL_RADIUS : SMALL_DIAL_RADIUS;
  const int center_y =
      s_numbers_inside ? LARGE_DIAL_CENTER_Y : SMALL_DIAL_CENTER_Y;
  const GRect dial = GRect(center_x - radius, center_y - radius,
                           2 * radius + 1, 2 * radius + 1);
  const int dial_minutes = prv_dial_minutes();

  // The wedge: from 12 o'clock, clockwise, as far as the minutes left. In the
  // last minute it shows the seconds left, as a thin sliver.
  const int minutes = prv_minutes_left();
  const int32_t seconds =
      minutes > 0 ? minutes * SECONDS_PER_MINUTE : prv_seconds_left();
  if (seconds > 0) {
    const int32_t wedge_end =
        TRIG_MAX_ANGLE * seconds / (dial_minutes * SECONDS_PER_MINUTE);
    graphics_context_set_fill_color(ctx, s_wedge_colour);
    graphics_fill_radial(ctx, dial, GOvalScaleModeFitCircle, radius, 0,
                         wedge_end);
  }

  // The hub: a black circle at the centre, over the point of the wedge.
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_fill_circle(ctx, GPoint(center_x, center_y), HUB_RADIUS);

  // Sixty tick marks around the edge; every fifth one is longer and thicker.
  graphics_context_set_stroke_color(ctx, GColorBlack);
  for (int tick = 0; tick < 60; tick++) {
    const bool is_long = tick % 5 == 0;
    const int32_t angle = TRIG_MAX_ANGLE * tick / 60;
    const GRect inner =
        grect_inset(dial, GEdgeInsets(is_long ? TICK_LONG : TICK_SHORT));
    graphics_context_set_stroke_width(ctx, is_long ? 3 : 1);
    graphics_draw_line(
        ctx, gpoint_from_polar(inner, GOvalScaleModeFitCircle, angle),
        gpoint_from_polar(dial, GOvalScaleModeFitCircle, angle));
  }

  // Four numbers: at the top, right, bottom and left of the dial. Outside,
  // they sit on white. Inside, the wedge passes under them.
  graphics_context_set_text_color(ctx, GColorBlack);
  const int top = center_y - radius;
  const int bottom = center_y + radius;
  const int left = center_x - radius;
  const int right = center_x + radius;
  // Where a text box must start for its digits to begin at a given height.
  const int middle_box_y = center_y - NUMBER_DIGIT_HEIGHT / 2 - NUMBER_DIGIT_TOP;
  const int centred_box_x = center_x - NUMBER_BOX_WIDTH / 2;
  if (s_numbers_inside) {
    prv_draw_number(ctx, dial_minutes,
                    GRect(centred_box_x, top + NUMBER_INSET - NUMBER_DIGIT_TOP,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentCenter);
    prv_draw_number(ctx, dial_minutes / 4,
                    GRect(right - NUMBER_INSET - NUMBER_BOX_WIDTH, middle_box_y,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentRight);
    prv_draw_number(ctx, dial_minutes / 2,
                    GRect(centred_box_x,
                          bottom - NUMBER_INSET - NUMBER_DIGIT_HEIGHT -
                              NUMBER_DIGIT_TOP,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentCenter);
    prv_draw_number(ctx, dial_minutes * 3 / 4,
                    GRect(left + NUMBER_INSET, middle_box_y, NUMBER_BOX_WIDTH,
                          NUMBER_BOX_HEIGHT),
                    GTextAlignmentLeft);
  } else {
    prv_draw_number(ctx, dial_minutes,
                    GRect(centred_box_x,
                          top - NUMBER_GAP - NUMBER_DIGIT_HEIGHT -
                              NUMBER_DIGIT_TOP,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentCenter);
    prv_draw_number(ctx, dial_minutes / 4,
                    GRect(right + NUMBER_GAP, middle_box_y, NUMBER_BOX_WIDTH,
                          NUMBER_BOX_HEIGHT),
                    GTextAlignmentLeft);
    prv_draw_number(ctx, dial_minutes / 2,
                    GRect(centred_box_x, bottom + NUMBER_GAP - NUMBER_DIGIT_TOP,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentCenter);
    prv_draw_number(ctx, dial_minutes * 3 / 4,
                    GRect(left - NUMBER_GAP - NUMBER_BOX_WIDTH, middle_box_y,
                          NUMBER_BOX_WIDTH, NUMBER_BOX_HEIGHT),
                    GTextAlignmentRight);
  }
}

// The icon beside each button, for the screen being shown.
static void prv_set_icons(GBitmap *top, GBitmap *middle, GBitmap *bottom) {
  const ButtonId buttons[] = {BUTTON_ID_UP, BUTTON_ID_SELECT, BUTTON_ID_DOWN};
  GBitmap *const icons[] = {top, middle, bottom};
  for (int i = 0; i < 3; i++) {
    if (icons[i]) {
      action_bar_layer_set_icon(s_action_bar, buttons[i], icons[i]);
    } else {
      action_bar_layer_clear_icon(s_action_bar, buttons[i]);
    }
  }
}

// Writes the time left: "20m left", "1h 15m left" or "2h left".
static void prv_format_time_left(int minutes, char *buffer, size_t size) {
  const int hours = minutes / 60;
  const int rest = minutes % 60;
  if (hours == 0) {
    snprintf(buffer, size, "%dm left", rest);
  } else if (rest == 0) {
    snprintf(buffer, size, "%dh left", hours);
  } else {
    snprintf(buffer, size, "%dh %dm left", hours, rest);
  }
}

// The line under the clock: the time left in bold, then the end time in
// regular weight. A text layer has one font only, so the two parts are drawn
// here, side by side and centred together.
static void prv_info_update_proc(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  const GFont bold = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
  const GFont regular = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  const int main_width =
      graphics_text_layout_get_content_size(s_info_main, bold, bounds,
                                            GTextOverflowModeTrailingEllipsis,
                                            GTextAlignmentLeft)
          .w;
  const int rest_width =
      graphics_text_layout_get_content_size(s_info_rest, regular, bounds,
                                            GTextOverflowModeTrailingEllipsis,
                                            GTextAlignmentLeft)
          .w;
  const int main_x = (bounds.size.w - main_width - INFO_GAP - rest_width) / 2;
  const int rest_x = main_x + main_width + INFO_GAP;

  graphics_context_set_text_color(ctx, GColorBlack);
  graphics_draw_text(ctx, s_info_main, bold,
                     GRect(main_x, 0, bounds.size.w - main_x, bounds.size.h),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft,
                     NULL);
  graphics_draw_text(ctx, s_info_rest, regular,
                     GRect(rest_x, 0, bounds.size.w - rest_x, bounds.size.h),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft,
                     NULL);
}

// Brings everything on the screen up to date.
static void prv_refresh(void) {
  if (!s_dial_layer) {
    return;  // the screen is not built yet
  }
  const time_t now = time(NULL);
  char when[8];

  prv_format_clock(now, s_clock_text, sizeof(s_clock_text));
  text_layer_set_text(s_clock_layer, s_clock_text);

  switch (s_state) {
    case STATE_SET:
      prv_format_time_left(s_duration_min, s_info_main, sizeof(s_info_main));
      prv_format_clock(now + s_duration_min * SECONDS_PER_MINUTE, when,
                       sizeof(when));
      snprintf(s_info_rest, sizeof(s_info_rest), "\u00b7 Ends %s", when);
      prv_set_icons(s_icon_plus, s_icon_play, s_icon_minus);
      break;
    case STATE_RUNNING: {
      const int minutes = prv_minutes_left();
      if (minutes > 0) {
        prv_format_time_left(minutes, s_info_main, sizeof(s_info_main));
      } else {
        snprintf(s_info_main, sizeof(s_info_main), "<1m left");
      }
      prv_format_clock(s_end_time, when, sizeof(when));
      snprintf(s_info_rest, sizeof(s_info_rest), "\u00b7 Ends %s", when);
      prv_set_icons(s_icon_restart, s_icon_pause, s_icon_stop);
      break;
    }
    case STATE_PAUSED:
      prv_format_time_left(prv_minutes_left(), s_info_main,
                           sizeof(s_info_main));
      snprintf(s_info_rest, sizeof(s_info_rest), "\u00b7 Paused");
      prv_set_icons(s_icon_restart, s_icon_play, s_icon_stop);
      break;
    case STATE_DONE:
      snprintf(s_info_main, sizeof(s_info_main), "Time's up");
      prv_format_clock(s_end_time, when, sizeof(when));
      snprintf(s_info_rest, sizeof(s_info_rest), "\u00b7 Ended %s", when);
      prv_set_icons(s_icon_restart, NULL, s_icon_stop);
      break;
  }

  layer_mark_dirty(s_info_layer);
  layer_mark_dirty(s_dial_layer);
}

// The phone sends the settings when Save is pressed on the settings page.
static void prv_inbox_received_handler(DictionaryIterator *iterator,
                                       void *context) {
  const Tuple *numbers = dict_find(iterator, MESSAGE_KEY_NUMBERS_INSIDE);
  if (numbers) {
    s_numbers_inside = numbers->value->int32 == 1;
  }
  const Tuple *colour = dict_find(iterator, MESSAGE_KEY_WEDGE_COLOR);
  if (colour) {
    s_wedge_colour = GColorFromHEX(colour->value->int32);
  }
  prv_save();
  prv_refresh();
}

// Once a minute, while the app is open.
static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  prv_refresh();
}

// ---------------------------------------------------------------------------
// Setting up and closing
// ---------------------------------------------------------------------------

static TextLayer *prv_create_text_layer(Layer *parent, GRect frame,
                                        const char *font_key) {
  TextLayer *layer = text_layer_create(frame);
  text_layer_set_font(layer, fonts_get_system_font(font_key));
  text_layer_set_text_alignment(layer, GTextAlignmentCenter);
  text_layer_set_text_color(layer, GColorBlack);
  text_layer_set_background_color(layer, GColorClear);
  layer_add_child(parent, text_layer_get_layer(layer));
  return layer;
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);
  const int content_width = bounds.size.w - ACTION_BAR_WIDTH;

  // Standard Pebble action bar: the black strip of icons beside the buttons.
  s_icon_plus = gbitmap_create_with_resource(RESOURCE_ID_ICON_PLUS);
  s_icon_minus = gbitmap_create_with_resource(RESOURCE_ID_ICON_MINUS);
  s_icon_play = gbitmap_create_with_resource(RESOURCE_ID_ICON_PLAY);
  s_icon_pause = gbitmap_create_with_resource(RESOURCE_ID_ICON_PAUSE);
  s_icon_stop = gbitmap_create_with_resource(RESOURCE_ID_ICON_STOP);
  s_icon_restart = gbitmap_create_with_resource(RESOURCE_ID_ICON_RESTART);
  s_action_bar = action_bar_layer_create();
  action_bar_layer_set_click_config_provider(s_action_bar,
                                             prv_click_config_provider);
  action_bar_layer_add_to_window(s_action_bar, window);

  // The dial and its numbers.
  s_dial_layer = layer_create(GRect(0, 0, content_width, CLOCK_BOX_TOP));
  layer_set_update_proc(s_dial_layer, prv_dial_update_proc);
  layer_add_child(window_layer, s_dial_layer);

  // The time of day, and under it the line with the time left and the end
  // time.
  s_clock_layer = prv_create_text_layer(
      window_layer, GRect(0, CLOCK_BOX_TOP, content_width, CLOCK_BOX_HEIGHT),
      FONT_KEY_LECO_32_BOLD_NUMBERS);
  s_info_layer = layer_create(
      GRect(0, INFO_BOX_TOP, content_width, INFO_BOX_HEIGHT));
  layer_set_update_proc(s_info_layer, prv_info_update_proc);
  layer_add_child(window_layer, s_info_layer);

  prv_refresh();
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_clock_layer);
  layer_destroy(s_info_layer);
  layer_destroy(s_dial_layer);
  s_dial_layer = NULL;
  action_bar_layer_destroy(s_action_bar);
  gbitmap_destroy(s_icon_plus);
  gbitmap_destroy(s_icon_minus);
  gbitmap_destroy(s_icon_play);
  gbitmap_destroy(s_icon_pause);
  gbitmap_destroy(s_icon_stop);
  gbitmap_destroy(s_icon_restart);
}

static void prv_init(void) {
  prv_load();

  // A timer was running when the app was last closed.
  if (s_state == STATE_RUNNING) {
    const bool opened_by_wakeup = launch_reason() == APP_LAUNCH_WAKEUP;
    if (opened_by_wakeup || s_end_time <= time(NULL)) {
      // Time is up. Buzz only if the watch opened the app for this.
      prv_finish(opened_by_wakeup);
    } else {
      prv_start_end_timer();
    }
  }
  wakeup_service_subscribe(prv_wakeup_handler);

  // Listen for settings from the phone. The messages are tiny.
  app_message_register_inbox_received(prv_inbox_received_handler);
  app_message_open(SETTINGS_INBOX_SIZE, APP_MESSAGE_OUTBOX_SIZE_MINIMUM);

  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
                                           .load = prv_window_load,
                                           .unload = prv_window_unload,
                                       });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, prv_tick_handler);
}

static void prv_deinit(void) {
  // The wakeup is left in place on purpose: it is what ends the timer after
  // the app is closed.
  tick_timer_service_unsubscribe();
  prv_save();
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
