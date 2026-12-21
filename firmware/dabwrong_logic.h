// DabWrong decision logic: which state the banger is in, when to alert, the dunk alarm,
// the demo mode's simulated banger and what the LEDs and screen show for each state.
//
// The firmware's lambdas call these functions, and tests/ runs them on a computer
// (tests/run.sh, and the Firmware build check on GitHub). Nothing here touches the
// hardware, ESPHome or Home Assistant, so a change to the logic can be tested
// before anyone flashes it.
//
// Keep this file next to dabwrong.yaml: ESPHome copies it into the build from
// the esphome: includes: list.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace dabwrong {

// ---------- States ----------
// The zone global in dabwrong.yaml holds one of these.
enum Zone : int {
  ZONE_UNKNOWN = -1,  // no reading yet since boot (or demo mode just turned off)
  ZONE_IDLE = 0,      // below the idle point
  ZONE_BELOW = 1,     // above idle, below the ready window
  ZONE_READY = 2,     // inside the ready window
  ZONE_TOO_HOT = 3,   // above the ready window
};

// Index of the "Alert when" select's options, in order.
enum AlertWhen : int {
  ALERT_COOLING_DOWN = 0,
  ALERT_HEATING_UP = 1,
  ALERT_BOTH = 2,
};

// What the State text sensor shows for each zone.
inline const char *zone_name(int zone) {
  switch (zone) {
    case ZONE_BELOW: return "Below target";
    case ZONE_READY: return "Ready";
    case ZONE_TOO_HOT: return "Too hot";
    default: return "Idle";
  }
}

// The zone for a reading with no hysteresis.
inline int classify(float t, float target, float tol, float idle_below) {
  if (t < idle_below) return ZONE_IDLE;
  if (t < target - tol) return ZONE_BELOW;
  if (t <= target + tol) return ZONE_READY;
  return ZONE_TOO_HOT;
}

// The zone for a reading given the zone it was in, so it doesn't flicker at a boundary:
// it stays Ready until the reading is more than h outside the window, and stays Idle
// until the reading is h above the idle point.
inline int next_zone(int prev, float t, float target, float tol, float idle_below, float h) {
  int z = classify(t, target, tol, idle_below);
  if (prev == ZONE_READY && t >= target - tol - h && t <= target + tol + h) z = ZONE_READY;
  if (prev == ZONE_IDLE && z == ZONE_BELOW && t < idle_below + h) z = ZONE_IDLE;
  return z;
}

// Whether moving from prev into z should sound the ready alert, for the "Alert when" setting.
// Coming down from Too hot counts as cooling, coming up from Idle or Below as heating.
// No alert for the first reading after boot (prev unknown).
inline bool ready_alert_due(int prev, int z, int alert_when) {
  if (z != ZONE_READY || prev == ZONE_READY || prev < 0) return false;
  const bool cooling = prev == ZONE_TOO_HOT;
  const bool heating = prev == ZONE_BELOW || prev == ZONE_IDLE;
  return (alert_when == ALERT_COOLING_DOWN && cooling) || (alert_when == ALERT_HEATING_UP && heating) ||
         alert_when == ALERT_BOTH;
}

// ---------- One reading ----------
struct Settings {
  float target;      // Target temperature
  float tolerance;   // Ready window (plus or minus)
  float idle_below;  // idle point
  float hysteresis;
  float dunk_temp;   // Dunk alarm temperature
  int alert_when;    // AlertWhen
  uint32_t ready_hold_ms = 0;  // Hold at target: time in the ready window before it counts as Ready (0 = at once)
};

// The device's memory between readings (the zone and session_hot globals).
struct Memory {
  int zone = ZONE_UNKNOWN;
  bool session_hot = false;  // the banger reached the ready window: the dunk alarm is armed
  bool in_window = false;    // the reading is in the ready window (no hysteresis)
  uint32_t window_since = 0; // the time it went in, for Hold at target
};

// What a reading asks the firmware to do.
struct Outcome {
  bool dunk = false;         // the banger cooled below the dunk temperature: sound the dunk alarm (if it's on)
  bool changed = false;      // the zone changed: publish zone_name(mem.zone)
  bool stop_flash = false;   // left Ready: stop the ready flash
  bool ready_alert = false;  // arrived in Ready the way "Alert when" asks for
};

// Runs one reading through the logic and updates mem. A reading that isn't a number
// (sensor missing or not answering) changes nothing.
//
// The dunk alarm arms once the reading reaches the bottom of the ready window, fires
// once when it then drops below the dunk temperature, and disarms. It disarms even
// when the Dunk alarm switch is off, so turning it on mid-cool-down doesn't fire late.
//
// With a hold time (Settings::ready_hold_ms), it only moves into Ready once the reading
// has stayed in the ready window that long, so a quick pass through doesn't count: until
// then it stays in the zone it came from. now_ms is the time of the reading (millis()).
inline Outcome evaluate(Memory &mem, float t, const Settings &s, uint32_t now_ms = 0) {
  Outcome out;
  if (std::isnan(t)) return out;

  if (t >= s.target - s.tolerance) mem.session_hot = true;
  if (mem.session_hot && t < s.dunk_temp) {
    mem.session_hot = false;
    out.dunk = true;
  }

  const bool in_window = classify(t, s.target, s.tolerance, s.idle_below) == ZONE_READY;
  if (in_window && !mem.in_window) mem.window_since = now_ms;
  mem.in_window = in_window;

  const int prev = mem.zone;
  int z = next_zone(prev, t, s.target, s.tolerance, s.idle_below, s.hysteresis);
  if (z == ZONE_READY && prev != ZONE_READY && s.ready_hold_ms > 0 &&
      (!in_window || now_ms - mem.window_since < s.ready_hold_ms))
    z = prev;   // still settling
  if (z == prev) return out;
  mem.zone = z;
  out.changed = true;
  out.stop_flash = z != ZONE_READY;
  out.ready_alert = ready_alert_due(prev, z, s.alert_when);
  return out;
}

// ---------- Sensor maths ----------
// The sensor runs at emissivity 1.0. This corrects a reading in software for the
// Emissivity setting, using the sensor head's own temperature, so the setting can be
// changed live. Returns the reading unchanged when there's nothing to correct with.
inline float correct_emissivity(float x, float e, float ambient) {
  if (std::isnan(e) || e <= 0.1f || e >= 0.999f || std::isnan(ambient)) return x;
  const float tm = x + 273.15f;
  const float ta = ambient + 273.15f;
  const float t4 = (powf(tm, 4) - (1.0f - e) * powf(ta, 4)) / e;
  if (t4 > 0) return powf(t4, 0.25f) - 273.15f;
  return x;
}

// ---------- Sensor limit ----------
// Some MLX90614 boards can't read the hottest bangers. The medical-accuracy "D" versions
// (GY-906-DCI and other ...-DCI boards) have a high-gain amplifier that runs out of range,
// and the reading then sticks at one value (about 280 °C on one GY-906-DCI) however hot
// it gets. A real banger never holds that still, so a reading that's hot and doesn't move
// by more than LIMIT_STILL_C for LIMIT_STILL_READS readings in a row counts as the
// sensor's limit: the true temperature is that or more.
inline constexpr float LIMIT_FLOOR_C = 270;    // the ADC flat-lines near 280 °C raw at any gain
inline constexpr float LIMIT_STILL_C = 0.015f; // under one 0.02 °C step: only a flat-lined reading
inline constexpr int LIMIT_STILL_READS = 8;    // 2 seconds at 4 readings a second

// Feed it each raw reading, with the last reading and the count of still readings kept
// between calls (two globals in the firmware); true while the sensor is stuck at its limit.
inline bool track_sensor_limit(float &last, int &still, float raw) {
  if (std::isnan(raw) || raw < LIMIT_FLOOR_C) {
    last = raw;
    still = 0;
    return false;
  }
  if (!std::isnan(last) && fabsf(raw - last) <= LIMIT_STILL_C) {
    if (still < LIMIT_STILL_READS) still++;
  } else {
    still = 0;
  }
  last = raw;
  return still >= LIMIT_STILL_READS;
}

// ---------- Demo mode ----------
// A simulated banger, stepped every dt seconds: heat-up past the window to the peak,
// a few seconds at the peak, cool to the target, hold in the ready window for 20 s,
// cool to room temperature, rest 10 s, then again.
enum DemoPhase : int {
  DEMO_HEAT = 0,
  DEMO_PEAK = 1,
  DEMO_COOL_TO_TARGET = 2,
  DEMO_HOLD = 3,
  DEMO_COOL_DOWN = 4,
  DEMO_REST = 5,
};

struct Demo {
  float t;            // the simulated surface temperature
  int phase;          // DemoPhase
  uint32_t phase_ms;  // millis() when the phase started
};

inline Demo demo_start(float room, uint32_t now) { return Demo{room, DEMO_HEAT, now}; }

inline void demo_step(Demo &d, uint32_t now, float dt, float room, float target, float tol, float overshoot) {
  const float peak = target + tol + overshoot;
  const float in_phase = (now - d.phase_ms) / 1000.0f;  // unsigned maths, so millis() wrapping is fine
  float t = d.t;
  int p = d.phase;
  auto next = [&](int phase) {
    p = phase;
    d.phase_ms = now;
  };
  switch (p) {
    case DEMO_HEAT:  // torch on: a fast rise toward a little past the peak
      t += (peak + 40.0f - t) * (1.0f - expf(-dt / 10.0f));
      if (t >= peak) { t = peak; next(DEMO_PEAK); }
      break;
    case DEMO_PEAK:  // torch off: a moment at the peak
      if (in_phase >= 4.0f) next(DEMO_COOL_TO_TARGET);
      break;
    case DEMO_COOL_TO_TARGET:
      t = room + (t - room) * expf(-dt / 35.0f);
      if (t <= target) { t = target; next(DEMO_HOLD); }
      break;
    case DEMO_HOLD:  // holding in the ready window, with a little wobble
      t = target + std::min(1.5f, tol * 0.5f) * sinf(in_phase * 0.8f);
      if (in_phase >= 20.0f) next(DEMO_COOL_DOWN);
      break;
    case DEMO_COOL_DOWN:  // cooling down to room temperature
      t = room + (t - room) * expf(-dt / 35.0f);
      if (t <= room + 12.0f) next(DEMO_REST);
      break;
    default:  // resting, then the next cycle
      t = room + (t - room) * expf(-dt / 5.0f);
      if (in_phase >= 10.0f) { t = room; next(DEMO_HEAT); }
      break;
  }
  d.t = t;
  d.phase = p;
}

// ---------- Atom Matrix LED grid ----------
// How many of the 25 LEDs the bar lights below or above the ready window, and whether
// the too-hot bar is amber ("nearly there") rather than red.
struct Bar {
  int lit;     // 1 to 25
  bool amber;  // too hot, but within nearly_band of the window
};

inline Bar led_bar(int zone, float t, float target, float tol, float idle_below, float nearly_band,
                   float hot_span) {
  float f;
  bool amber = false;
  if (zone == ZONE_BELOW) {
    // Below target: fills as it heats toward the window
    const float hi = target - tol;
    f = (t - idle_below) / std::max(hi - idle_below, 1.0f);
  } else {
    // Too hot: empties as it cools; amber when nearly there
    const float over = t - (target + tol);
    f = over / hot_span;
    amber = over <= nearly_band;
  }
  int lit = (int) ceilf(f * 25.0f);
  if (lit < 1) lit = 1;
  if (lit > 25) lit = 25;
  return Bar{lit, amber};
}

// ---------- Button profiles ----------
// Three target temperatures you pick with the button on the device. A single click moves
// to the next profile, shows it and makes its temperature the Target temperature.
inline constexpr int PROFILE_COUNT = 3;

// The profile after p, back to the first after the last. Anything out of range, such as
// -1 for nothing picked yet, starts at the first.
inline int next_profile(int p) { return (p >= 0 && p < PROFILE_COUNT - 1) ? p + 1 : 0; }

// The profile on show: the one picked, or the first if none has been.
inline int profile_to_start(int p) { return (p >= 0 && p < PROFILE_COUNT) ? p : 0; }

// The temperature of profile p, given the three profile settings.
inline float profile_temp(int p, float low, float medium, float high) {
  switch (profile_to_start(p)) {
    case 1: return medium;
    case 2: return high;
    default: return low;
  }
}

// Its name, for the log and the Home Assistant event, and in capitals for the AtomS3 screen.
inline const char *profile_name(int p) {
  switch (profile_to_start(p)) {
    case 1: return "Medium";
    case 2: return "High";
    default: return "Low";
  }
}
inline const char *profile_label(int p) {
  switch (profile_to_start(p)) {
    case 1: return "MEDIUM";
    case 2: return "HIGH";
    default: return "LOW";
  }
}

// The LEDs of the Atom Matrix grid that show profile p: one, two or three dots across the
// middle row, as a bit mask (bit i is LED i, top-left first, row by row).
inline uint32_t profile_dots(int p) {
  switch (profile_to_start(p)) {
    case 1: return (1u << 11) | (1u << 13);
    case 2: return (1u << 10) | (1u << 12) | (1u << 14);
    default: return 1u << 12;
  }
}

// ---------- Scrolling numbers on the Atom Matrix grid ----------
// When you pick a profile, its temperature scrolls across the 5 x 5 grid from right to
// left in 3 x 5 digits, one blank column between digits, then the profile's dots show.

// One digit as 5 rows of 3 bits, top row first; bit 2 is the left column.
inline uint8_t digit_row(int digit, int row) {
  static const uint8_t font[10][5] = {
      {7, 5, 5, 5, 7},  // 0
      {2, 6, 2, 2, 7},  // 1
      {7, 1, 7, 4, 7},  // 2
      {7, 1, 7, 1, 7},  // 3
      {5, 5, 7, 1, 1},  // 4
      {7, 4, 7, 1, 7},  // 5
      {7, 4, 7, 5, 7},  // 6
      {7, 1, 1, 1, 1},  // 7
      {7, 5, 7, 5, 7},  // 8
      {7, 5, 7, 1, 7},  // 9
  };
  if (digit < 0 || digit > 9 || row < 0 || row > 4) return 0;
  return font[digit][row];
}

// How many digits a whole number has (0 to 9999; a negative number counts as 0).
inline int digit_count(int value) {
  if (value < 10) return 1;
  if (value < 100) return 2;
  if (value < 1000) return 3;
  return 4;
}

// The digit at position i (0 = first, as you read it) of value.
inline int digit_at(int value, int i) {
  if (value < 0) value = 0;
  if (value > 9999) value = 9999;
  int d = value;
  for (int k = digit_count(value) - 1 - i; k > 0; k--) d /= 10;
  return d % 10;
}

// How many columns wide the number is: 3 per digit, 1 blank between digits.
inline int scroll_width(int value) { return digit_count(value) * 4 - 1; }

// How many frames the scroll takes, from the first column coming in at the right edge
// to the last one leaving at the left.
inline int scroll_frames(int value) { return scroll_width(value) + 4; }

// The frame a scroll starts on: the first digit already in full at the left edge, so a
// click shows the number at once instead of a blank grid while it slides in.
constexpr int SCROLL_FIRST_FRAME = 4;

// How many frames are left to show from SCROLL_FIRST_FRAME until the number has gone.
inline int scroll_shown_frames(int value) { return scroll_frames(value) - SCROLL_FIRST_FRAME; }

// The grid for one frame of the scroll, as a bit mask (bit i is LED i, top-left first,
// row by row). Frame 0 shows the number's first column at the right edge; each frame
// moves it one column left. Before frame 0 and from scroll_frames() on, the grid is blank.
inline uint32_t scroll_frame(int value, int frame) {
  if (value < 0) value = 0;
  if (value > 9999) value = 9999;
  const int width = scroll_width(value);
  uint32_t mask = 0;
  for (int x = 0; x < 5; x++) {
    const int col = x + frame - 4;  // which column of the number is at grid column x
    if (col < 0 || col >= width || col % 4 == 3) continue;
    const int digit = digit_at(value, col / 4);
    const int bit = 2 - col % 4;
    for (int row = 0; row < 5; row++)
      if (digit_row(digit, row) & (1 << bit)) mask |= 1u << (row * 5 + x);
  }
  return mask;
}

// A single click only silences while the ready flash or the dunk flash is going, so the
// press you make to stop an alert never changes the profile as well.
inline bool click_silences(bool ready_flash, bool dunk_flash) { return ready_flash || dunk_flash; }

// Each profile's colour on the grid and the AtomS3 screen: Low green, Medium orange, High red.
struct Rgb {
  uint8_t r, g, b;
};
inline Rgb profile_rgb(int p) {
  switch (profile_to_start(p)) {
    case 1: return {255, 110, 0};
    case 2: return {255, 0, 0};
    default: return {0, 255, 0};
  }
}

// ---------- Editing a profile on the device ----------
// A long press opens edit mode for the profile on show: a tap raises its temperature by
// PROFILE_STEP, a double tap lowers it, and another long press (or EDIT_TIMEOUT_MS with no
// press) finishes. The temperature stays inside the setting's range in Home Assistant.
inline constexpr float PROFILE_STEP = 5;
inline constexpr float PROFILE_MIN = 90;
inline constexpr float PROFILE_MAX = 370;
inline constexpr uint32_t EDIT_TIMEOUT_MS = 20000;

inline float adjust_profile_temp(float t, float delta) {
  if (std::isnan(t)) return NAN;
  const float v = t + delta;
  return v < PROFILE_MIN ? PROFILE_MIN : v > PROFILE_MAX ? PROFILE_MAX : v;
}

// While editing, the temperature shows over and over: the first digit holds still for
// EDIT_HOLD_FRAMES frames, then the rest scrolls past, then it starts again.
inline constexpr int EDIT_HOLD_FRAMES = 6;
inline int edit_scroll_frame(int value, uint32_t elapsed_ms, int ms_per_frame) {
  if (ms_per_frame <= 0) return SCROLL_FIRST_FRAME;
  const int period = EDIT_HOLD_FRAMES + scroll_shown_frames(value);
  const int f = (int) ((elapsed_ms / (uint32_t) ms_per_frame) % (uint32_t) period);
  return f < EDIT_HOLD_FRAMES ? SCROLL_FIRST_FRAME : SCROLL_FIRST_FRAME + f - EDIT_HOLD_FRAMES;
}

// ---------- AtomS3 screen ----------
// Smoothed rate of change in °C per second, updated once a second: + heating, - cooling.
inline float next_trend(float trend, float t, float last) {
  if (std::isnan(t) || std::isnan(last)) return 0;
  return 0.6f * trend + 0.4f * (t - last);
}

// Heating up through the ready window, on the way to the heat soak above it
inline bool passing_up(float trend, float trend_band) { return trend > trend_band; }

// ---------- Ready countdown ----------
// After the heat soak, while the banger cools toward the ready window, how many seconds
// until it gets there at the rate it's cooling now. NAN when it isn't above the window
// and cooling, or it's too far off to say (over 10 minutes).
inline constexpr float COUNTDOWN_MIN_RATE = 0.2f;   // °C per second: slower than this, no estimate
inline float seconds_to_ready(float t, float target, float tol, float trend) {
  if (std::isnan(t) || std::isnan(trend)) return NAN;
  const float above = t - (target + tol);
  if (above <= 0 || trend > -COUNTDOWN_MIN_RATE) return NAN;
  const float s = above / -trend;
  return s > 600 ? NAN : s;
}

// The countdown as shown: whole seconds under 10, then steps of 5, so it doesn't flicker
inline int countdown_shown(float seconds) {
  if (std::isnan(seconds)) return -1;
  if (seconds < 10) return std::max(1, (int) ceilf(seconds));
  return (int) (ceilf(seconds / 5.0f) * 5.0f);
}

enum Accent : int { ACCENT_MUTED, ACCENT_BLUE, ACCENT_GREEN, ACCENT_AMBER, ACCENT_RED };

struct ScreenState {
  const char *label;  // the words in the band across the top
  Accent accent;      // the band's colour
  bool dark_band;     // white text on the band (blue and red) rather than black
};

// The screen's state words. Below the window it reads HEATING, or TOO COOL when the
// banger is cooling down; above it, COOLING (or ALMOST within nearly_band of the window),
// or TOO HOT while it's still heating up.
// With "Alert when" on Cooling down, the banger passing through the ready window on its
// way up to the heat soak isn't ready yet, so it reads HEATING there until it stops rising.
inline ScreenState screen_state(int zone, float t, float target, float tol, float trend, float trend_band,
                                float nearly_band, int alert_when = ALERT_COOLING_DOWN) {
  if (std::isnan(t)) return {"NO READING", ACCENT_MUTED, false};
  if (zone <= ZONE_IDLE) return {"IDLE", ACCENT_MUTED, false};
  if (zone == ZONE_BELOW) return {trend < -trend_band ? "TOO COOL" : "HEATING", ACCENT_BLUE, true};
  if (zone == ZONE_READY) {
    if (alert_when == ALERT_COOLING_DOWN && passing_up(trend, trend_band)) return {"HEATING", ACCENT_BLUE, true};
    return {"READY", ACCENT_GREEN, false};
  }
  const float over = t - (target + tol);
  const bool rising = trend > trend_band;
  if (over <= nearly_band) return {rising ? "TOO HOT" : "ALMOST", ACCENT_AMBER, false};
  return {rising ? "TOO HOT" : "COOLING", ACCENT_RED, true};
}

// ---------- Heat soak coach ----------
// Heating a quartz banger well past the target and holding it there (the heat soak) warms
// the whole piece, not just the surface the sensor sees, so it then cools slowly and
// evenly to the target. The coach counts how long the reading has been over the soak
// line (the target plus Soak above target) during one heat-up, and once that reaches
// Soak time it says to stop the torch. The ready countdown then takes over as it cools.
// It steps once a second with the smoothed trend (next_trend).
enum SoakPhase : int {
  SOAK_IDLE = 0,     // cold, cooling off after a heat-up, or the coach is off
  SOAK_HEATING = 1,  // heating up, not over the soak line yet
  SOAK_SOAKING = 2,  // over the soak line, counting the soak time
  SOAK_STOP = 3,     // soaked long enough: stop the torch (the cue)
  SOAK_DONE = 4,     // torch off after the cue: cooling to the target
  SOAK_SHORT = 5,    // it reached the soak line, then cooled before the soak time was up
};

inline const char *soak_name(int phase) {
  switch (phase) {
    case SOAK_HEATING: return "Heating";
    case SOAK_SOAKING: return "Soaking";
    case SOAK_STOP: return "Stop torch";
    case SOAK_DONE: return "Soaked";
    case SOAK_SHORT: return "Short soak";
    default: return "Idle";
  }
}

struct SoakSettings {
  float target;      // Target temperature
  float tolerance;   // Ready window (plus or minus)
  float margin;      // Soak above target: the soak line is this far over the target
  uint32_t soak_ms;  // Soak time: time over the soak line before the cue (0 = as soon as it gets there)
  float idle_below;  // idle point: colder than this, the next heat-up starts afresh
  float trend_band;  // °C per second: moving faster than this counts as heating or cooling
  float ceiling;     // the soak line never goes above this, so a sensor near its limit can still reach it
};

struct SoakMemory {
  int phase = SOAK_IDLE;
  uint32_t soaked_ms = 0;  // time over the soak line in this heat-up
  bool last_over = false;  // the last step was over the line too
  bool reached = false;    // it got over the line at least once in this heat-up
  uint32_t stop_ms = 0;    // time showing the stop-torch cue
  uint32_t low_ms = 0;     // time below the ready window since the cue or since it started cooling
};

struct SoakOutcome {
  bool changed = false;   // the phase changed: publish soak_name(mem.phase)
  bool stop_cue = false;  // soaked long enough: sound and show the stop-torch cue
};

inline constexpr uint32_t SOAK_STOP_MAX_MS = 30000;  // the cue gives way after this even if it hasn't seen it cool
inline constexpr uint32_t SOAK_RESET_MS = 3000;      // this long below the ready window ends the heat-up

inline float soak_line(float target, float margin, float ceiling) { return std::min(target + margin, ceiling); }

// One step of dt_ms (a second in the firmware). at_limit: the sensor is stuck at its
// limit, so the banger is at least that hot. A second only counts towards the soak time
// when this step and the last were both over the line, so one stray reading (the torch's
// flame in view, say) doesn't. A reading that isn't a number changes nothing.
inline SoakOutcome soak_step(SoakMemory &m, float t, float trend, bool at_limit, const SoakSettings &s,
                             uint32_t dt_ms = 1000) {
  SoakOutcome out;
  if (std::isnan(t)) return out;
  const int prev = m.phase;
  auto restart = [&](int phase) {
    m.phase = phase;
    m.soaked_ms = 0;
    m.last_over = false;
    m.reached = false;
    m.stop_ms = 0;
    m.low_ms = 0;
  };

  if (t < s.idle_below) {
    restart(SOAK_IDLE);
  } else {
    const bool over = at_limit || t >= soak_line(s.target, s.margin, s.ceiling);
    const bool cooling = !std::isnan(trend) && trend < -s.trend_band;
    const bool heating = !std::isnan(trend) && trend > s.trend_band;
    const bool above_window = t > s.target + s.tolerance;
    if (m.phase == SOAK_IDLE && heating) m.phase = SOAK_HEATING;   // a heat-up starts

    if (m.phase == SOAK_HEATING || m.phase == SOAK_SOAKING || m.phase == SOAK_SHORT) {
      if (over && m.last_over) m.soaked_ms += dt_ms;
      m.last_over = over;
      if (over) m.reached = true;
      if (over && m.soaked_ms >= s.soak_ms) {
        m.phase = SOAK_STOP;
        m.stop_ms = 0;
        out.stop_cue = true;
      } else if (over) {
        m.phase = SOAK_SOAKING;
      } else if (cooling && above_window && m.reached) {
        m.phase = SOAK_SHORT;   // the torch came off early
      } else if (m.phase == SOAK_SHORT && heating) {
        m.phase = SOAK_HEATING; // torch back on to finish the soak
      } else if (m.phase == SOAK_SOAKING) {
        m.phase = SOAK_HEATING; // dipped under the line without cooling off
      }
    } else if (m.phase == SOAK_STOP) {
      m.stop_ms += dt_ms;
      if (cooling || m.stop_ms >= SOAK_STOP_MAX_MS) m.phase = SOAK_DONE;
    }

    // Once the cue has come (or it cooled early), the heat-up ends when it has been
    // below the ready window for a few seconds, and the next one starts afresh
    if (m.phase >= SOAK_STOP || prev >= SOAK_STOP) {
      if (t < s.target - s.tolerance) m.low_ms += dt_ms;
      else m.low_ms = 0;
      if (m.low_ms >= SOAK_RESET_MS) restart(SOAK_IDLE);
    }
  }
  out.changed = m.phase != prev;
  return out;
}

}  // namespace dabwrong
