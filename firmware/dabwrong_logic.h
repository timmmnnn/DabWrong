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
#include <string>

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
// Three target temperatures you pick with the button on the device, and a fourth,
// Household, that's a plain thermometer for things around the house. A single click moves
// to the next profile, shows it and makes its temperature the Target temperature
// (Household has no target: it leaves the Target temperature as it is).
inline constexpr int PROFILE_COUNT = 4;
inline constexpr int PROFILE_HOUSEHOLD = 3;

// Household: no target, no alerts, no heat soak coach or countdown, just the reading
inline bool is_household(int p) { return p == PROFILE_HOUSEHOLD; }

// The profile after p, back to the first after the last. Anything out of range, such as
// -1 for nothing picked yet, starts at the first.
inline int next_profile(int p) { return (p >= 0 && p < PROFILE_COUNT - 1) ? p + 1 : 0; }

// The profile on show: the one picked, or the first if none has been.
inline int profile_to_start(int p) { return (p >= 0 && p < PROFILE_COUNT) ? p : 0; }

// The temperature of profile p, given the three profile settings. Household has none (NAN).
inline float profile_temp(int p, float low, float medium, float high) {
  switch (profile_to_start(p)) {
    case 1: return medium;
    case 2: return high;
    case PROFILE_HOUSEHOLD: return NAN;
    default: return low;
  }
}

// Its name, for the log and the Home Assistant event, and in capitals for the AtomS3 screen.
inline const char *profile_name(int p) {
  switch (profile_to_start(p)) {
    case 1: return "Medium";
    case 2: return "High";
    case PROFILE_HOUSEHOLD: return "Household";
    default: return "Low";
  }
}
inline const char *profile_label(int p) {
  switch (profile_to_start(p)) {
    case 1: return "MEDIUM";
    case 2: return "HIGH";
    case PROFILE_HOUSEHOLD: return "HOUSEHOLD";
    default: return "LOW";
  }
}

// Its beep, by name in play_sound: one note, higher for each step (C6, G6, C7, G7).
inline const char *profile_beep(int p) {
  switch (profile_to_start(p)) {
    case 1: return "medium";
    case 2: return "high";
    case PROFILE_HOUSEHOLD: return "household";
    default: return "low";
  }
}
inline bool is_profile_beep(const std::string &sound) {
  return sound == "low" || sound == "medium" || sound == "high" || sound == "household";
}

// The LEDs of the Atom Matrix grid that show profile p: one, two or three dots across the
// middle row, or for Household the outline of a house, as a bit mask (bit i is LED i,
// top-left first, row by row).
inline uint32_t profile_dots(int p) {
  switch (profile_to_start(p)) {
    case 1: return (1u << 11) | (1u << 13);
    case 2: return (1u << 10) | (1u << 12) | (1u << 14);
    case PROFILE_HOUSEHOLD:
      return (1u << 2) | (1u << 6) | (1u << 8) | (1u << 10) | (1u << 14) | (1u << 15) | (1u << 19) |
             (1u << 20) | (1u << 21) | (1u << 22) | (1u << 23) | (1u << 24);
    default: return 1u << 12;
  }
}

// ---------- Household readings ----------
// The Emissivity setting is calibrated on a quartz banger, so with a DCI sensor whose gain
// was lowered it also carries the chip's lower signal (about 0.53 for quartz at half gain;
// see docs/dci-gain-change.md). An IR sensor's signal is in proportion to emissivity, so
// the Household reading keeps that factor and swaps quartz for the surface you point it at:
//   household emissivity = Emissivity x Household emissivity / QUARTZ_EMISSIVITY
// With a stock sensor calibrated on quartz this is just the Household emissivity. Most
// things in a house (skin, food, water, paint, wood, fabric, plastic) are 0.90 to 0.98,
// so 0.95 reads them as well as the quartz calibration reads a banger.
inline constexpr float QUARTZ_EMISSIVITY = 0.95f;

// Editing the Household emissivity on the device, the same way as a profile's temperature:
// a tap raises it by HOUSE_E_STEP, a double tap (or StickC button B) lowers it, inside the
// setting's range in Home Assistant. Kept to whole hundredths so taps never drift.
inline constexpr float HOUSE_E_STEP = 0.01f;
inline constexpr float HOUSE_E_MIN = 0.50f;
inline constexpr float HOUSE_E_MAX = 1.00f;
inline float adjust_household_emissivity(float e, float delta) {
  if (std::isnan(e)) return NAN;
  float v = roundf((e + (delta > 0 ? HOUSE_E_STEP : delta < 0 ? -HOUSE_E_STEP : 0.0f)) * 100.0f) / 100.0f;
  return v < HOUSE_E_MIN ? HOUSE_E_MIN : v > HOUSE_E_MAX ? HOUSE_E_MAX : v;
}
// The emissivity in hundredths, for the Atom Matrix grid's scrolling digits (0.95 -> 95)
inline int emissivity_hundredths(float e) { return std::isnan(e) ? 0 : (int) lroundf(e * 100.0f); }
inline float household_emissivity(float calibrated, float surface) {
  if (std::isnan(calibrated)) return surface;
  if (std::isnan(surface) || surface <= 0) return calibrated;
  const float e = calibrated * surface / QUARTZ_EMISSIVITY;
  return e > 1.0f ? 1.0f : e;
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

// Each profile's colour on the grid and the screens: Low green, Medium orange, High red,
// Household white.
struct Rgb {
  uint8_t r, g, b;
};
inline Rgb profile_rgb(int p) {
  switch (profile_to_start(p)) {
    case 1: return {255, 110, 0};
    case 2: return {255, 0, 0};
    case PROFILE_HOUSEHOLD: return {255, 255, 255};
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
// and cooling, or it's too far off to say (over 10 minutes). The straight-line estimate
// the screens used before the cooling curve below; kept for the tests and older builds.
inline constexpr float COUNTDOWN_MIN_RATE = 0.2f;   // °C per second: slower than this, no estimate
inline float seconds_to_ready(float t, float target, float tol, float trend) {
  if (std::isnan(t) || std::isnan(trend)) return NAN;
  const float above = t - (target + tol);
  if (above <= 0 || trend > -COUNTDOWN_MIN_RATE) return NAN;
  const float s = above / -trend;
  return s > 600 ? NAN : s;
}

// The countdown as shown: whole seconds up to a minute, then steps of 5, so it doesn't
// flicker while it's still far off
inline int countdown_shown(float seconds) {
  if (std::isnan(seconds)) return -1;
  if (seconds <= 60) return std::max(1, (int) ceilf(seconds));
  return (int) (ceilf(seconds / 5.0f) * 5.0f);
}

#ifndef DABWRONG_COOLING_CURVE
#define DABWRONG_COOLING_CURVE
// ---------- Ready countdown from the cooling curve ----------
// A hot banger cools toward the room along Newton's law: T(t) = room + (T0 - room) e^(-t/tau),
// so ln(T - room) falls in a straight line. Each second while it cools above the window,
// a least-squares line through ln(T - room) gives the cooling rate k = 1/tau now (recent
// seconds count most, so it follows the fast first drop after the torch and the slower
// cooling after). Until there are enough readings, and blended in after, it uses the
// banger's cooling time learned from earlier sessions. The time to the top of the window
// is then ln((T - room) / (top - room)) / k, plus the Hold at target.
// When a cooling stretch reaches the window, its whole-stretch cooling time is what it
// teaches (learn_cool_tau). All of it is a few dozen sums a second.
// Tested against real cooling curves in tests/.
inline constexpr float COOL_ROOM = 25;               // °C the banger cools toward
inline constexpr float COOL_HALF_LIFE_S = 6;         // live fit: a reading's weight halves every 6 s
inline constexpr float COOL_TAU_DEFAULT = 125;       // s: a quartz banger's cooling time before any learning
inline constexpr float COOL_TAU_MIN = 30;
inline constexpr float COOL_TAU_MAX = 600;
inline constexpr float COOL_JUMP = 12;               // °C off the curve in one reading: the sensor looked away
inline constexpr int COOL_JUMPS_RESTART = 5;         // that many in a row: it's somewhere new, start over
inline constexpr float COOL_REHEAT = 3;              // °C above the last reading: the torch is back on
inline constexpr float COOL_LEARN_MIN_S = 8;         // a stretch this long or longer teaches the cooling time
inline constexpr float COOL_MAX_S = 600;             // further off than this: no countdown
inline constexpr float COOL_START_RATE = 0.2f;       // °C per second: cooling at least this fast starts it

// A countdown that goes up by a second or two because of noise stays where it was
inline int countdown_steady(int shown_before, int shown_now) {
  if (shown_before > 0 && shown_now > shown_before && shown_now - shown_before <= 2) return shown_before;
  return shown_now;
}

// Decayed sums of x (seconds) and y = ln(T - room), for a weighted straight-line fit
struct CoolingFit {
  double s = 0, sx = 0, sy = 0, sxx = 0, sxy = 0, syy = 0;
};

inline void cool_fit_add(CoolingFit &f, double decay, double x, double y) {
  f.s = decay * f.s + 1;
  f.sx = decay * f.sx + x;
  f.sy = decay * f.sy + y;
  f.sxx = decay * f.sxx + x * x;
  f.sxy = decay * f.sxy + x * y;
  f.syy = decay * f.syy + y * y;
}

// The fitted cooling rate k (per second) and its variance; false with fewer than 3 readings
inline bool cool_fit_rate(const CoolingFit &f, float &k, float &var) {
  if (f.s < 2.5) return false;
  const double mx = f.sx / f.s, my = f.sy / f.s;
  const double cxx = f.sxx / f.s - mx * mx;
  if (cxx < 0.5) return false;
  const double cxy = f.sxy / f.s - mx * my;
  const double cyy = f.syy / f.s - my * my;
  const double b = cxy / cxx;
  // Spread of the readings round the line, never less than the sensor's own noise
  // (about 0.3% of the temperature above the room)
  const double r2 = std::max(cyy - b * cxy, 0.003 * 0.003);
  k = (float) -b;
  var = (float) (r2 / (cxx * f.s));
  return true;
}

// How sure the learned cooling time is: a rough guess before any session, closer after a few
inline float cool_prior_spread(int sessions) { return sessions >= 3 ? 0.2f : sessions >= 1 ? 0.3f : 0.35f; }

// The learned rate and the live fit, each counted by how sure it is
inline float cool_blend_rate(float tau_learned, int sessions, bool have_live, float k_live, float var_live) {
  const float tau = std::isnan(tau_learned) || tau_learned < COOL_TAU_MIN ? COOL_TAU_DEFAULT : tau_learned;
  const float k_prior = 1.0f / tau;
  if (!have_live || std::isnan(k_live) || !(var_live > 0)) return k_prior;
  const float sd = cool_prior_spread(sessions) * k_prior;
  const float w_prior = 1.0f / (sd * sd), w_live = 1.0f / var_live;
  const float k = (k_prior * w_prior + k_live * w_live) / (w_prior + w_live);
  return k > 0 ? k : k_prior;
}

// Seconds for a banger at t to cool to `to` at rate k; NAN when it's not above it
inline float cool_seconds(float t, float to, float k, float room = COOL_ROOM) {
  if (std::isnan(t) || std::isnan(to) || !(k > 0) || t <= to || to <= room + 1) return NAN;
  return logf((t - room) / (to - room)) / k;
}

// The new learned cooling time after a session taught `session_tau`: the first session
// replaces the starting guess, later ones move it part of the way
inline float learn_cool_tau(float tau_before, int sessions_before, float session_tau) {
  if (std::isnan(session_tau)) return tau_before;
  const float s = std::min(std::max(session_tau, COOL_TAU_MIN), COOL_TAU_MAX);
  if (std::isnan(tau_before) || sessions_before <= 0) return s;
  const float w = std::max(0.3f, 1.0f / (sessions_before + 1));
  return tau_before + w * (s - tau_before);
}

struct Countdown {
  bool cooling = false;     // counting down: cooling from above the window, or holding in it
  bool entered = false;     // reached the window, holding for Hold at target
  uint32_t start_ms = 0;    // when the cooling stretch started
  uint32_t entered_ms = 0;  // when it reached the window
  float last_t = NAN;       // the last reading the fit took, and when (s after start)
  float last_x = 0;
  int jumps = 0;            // readings in a row that were off the curve
  CoolingFit live;          // recent seconds count most
  CoolingFit whole;         // the whole stretch, to learn from
};

struct CountdownOut {
  float seconds = NAN;      // until the ready alert; NAN: no countdown
  bool learned = false;     // a stretch just reached the window: session_tau is what it taught
  float session_tau = NAN;
  float tau_now = NAN;      // the cooling time the countdown is using
};

// One step a second. t: the reading; trend: the smoothed °C per second (to see that it's
// cooling); hold_s: Hold at target; tau_learned and sessions: what earlier sessions taught.
inline CountdownOut countdown_step(Countdown &c, float reading, float trend, uint32_t now_ms, float target, float tol,
                                   float hold_s, float tau_learned, int sessions, float room = COOL_ROOM) {
  float t = reading;
  CountdownOut out;
  const float top = target + tol, bottom = target - tol;
  if (std::isnan(t) || std::isnan(target) || top <= room + 5) {
    c = Countdown{};
    return out;
  }
  if (!c.cooling) {
    if (t <= top || std::isnan(trend) || trend > -COOL_START_RATE) return out;
    c = Countdown{};
    c.cooling = true;
    c.start_ms = now_ms;
  }
  const float x = (now_ms - c.start_ms) / 1000.0f;   // unsigned maths, so millis() wrapping is fine
  const double decay = exp2(-1.0 / COOL_HALF_LIFE_S);

  float k_live = NAN, var_live = NAN;
  const bool have_live = cool_fit_rate(c.live, k_live, var_live);
  const float k_learned = cool_blend_rate(tau_learned, sessions, false, NAN, NAN);

  bool take = true;
  if (!std::isnan(c.last_t)) {
    if (t > c.last_t + COOL_REHEAT && t > top) {   // the torch is back on: wait for the next cool-down
      c = Countdown{};
      return out;
    }
    // Where the curve says it should be now; far off means the sensor looked away
    const float k_now = have_live && k_live > 0 ? k_live : k_learned;
    const float expect = room + (c.last_t - room) * expf(-k_now * (x - c.last_x));
    if (fabsf(t - expect) > COOL_JUMP) {
      take = false;
      t = expect;   // carry on from the curve, as if it were still looking at the banger
      if (++c.jumps >= COOL_JUMPS_RESTART) {     // it's somewhere new: start the fit again from here
        const bool was_entered = c.entered;
        t = reading;
        c = Countdown{};
        c.cooling = t > top || (was_entered && t >= bottom);
        c.start_ms = now_ms;
        if (!c.cooling) return out;
        take = true;
      }
    }
  }
  if (take && t > room + 5) {
    const float xx = (now_ms - c.start_ms) / 1000.0f;
    const double y = log((double) t - room);
    cool_fit_add(c.live, decay, xx, y);
    cool_fit_add(c.whole, 1.0, xx, y);
    c.last_t = t;
    c.last_x = xx;
    c.jumps = 0;
  }

  float k_fit = NAN, var_fit = NAN;
  const bool have_fit = cool_fit_rate(c.live, k_fit, var_fit);
  const float k = cool_blend_rate(tau_learned, sessions, have_fit && k_fit > 0, k_fit, var_fit);
  out.tau_now = 1.0f / k;

  if (t > top) {   // still above the window (again)
    c.entered = false;
    const float s = cool_seconds(t, top, k, room);
    if (!std::isnan(s) && s + hold_s <= COOL_MAX_S) out.seconds = s + hold_s;
    return out;
  }
  if (t < bottom) {  // below the window: the countdown is over either way
    c = Countdown{};
    return out;
  }
  // In the window: teach the stretch's cooling time once, then count down the hold
  if (!c.entered) {
    c.entered = true;
    c.entered_ms = now_ms;
    float k_whole = NAN, var_whole = NAN;
    if (x >= COOL_LEARN_MIN_S && cool_fit_rate(c.whole, k_whole, var_whole) && k_whole > 0) {
      out.learned = true;
      out.session_tau = std::min(std::max(1.0f / k_whole, COOL_TAU_MIN), COOL_TAU_MAX);
    }
  }
  const float left = hold_s - (now_ms - c.entered_ms) / 1000.0f;
  if (left > 0) out.seconds = left;
  else c = Countdown{};
  return out;
}
#endif  // DABWRONG_COOLING_CURVE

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


// ---------- Sensor recovery ----------
// The MLX90614 can stop answering on the bus and stay that way until its power is cut;
// restarting the ESP32 doesn't help, because the Grove port stays powered. The firmware
// watches for that and resets the sensor by itself, more slowly each time it doesn't help.

// No good reading for this long counts as the sensor not answering (3 reads at the slow
// once-a-second rate, 12 at the normal rate)
inline constexpr uint32_t SENSOR_QUIET_MS = 3000;
// Still not answering this long after it went quiet: tell Home Assistant once
inline constexpr uint32_t SENSOR_ALERT_MS = 30000;

// How long to wait, after it went quiet (resets_done 0) or after the last reset, before
// the next reset: at once, then 2 s, 10 s, 30 s, 1 min, and every 5 minutes after that
inline uint32_t sensor_retry_wait_ms(int resets_done) {
  static constexpr uint32_t WAITS[] = {0, 2000, 10000, 30000, 60000};
  if (resets_done < 0) return 0;
  return resets_done < 5 ? WAITS[resets_done] : 300000;
}

// The first reset only frees the bus and nudges the chip; every later one also cuts the
// sensor's power, on a board that can switch it
inline bool sensor_reset_cuts_power(int resets_done) { return resets_done >= 1; }

// What the watchdog should do now. quiet_ms: time since the last good reading;
// since_try_ms: time since the last reset ended (or since it went quiet, before the first)
enum class SensorAction { NONE, RESET, RESET_WITH_POWER_CUT };
inline SensorAction sensor_watch(uint32_t quiet_ms, uint32_t since_try_ms, int resets_done, bool can_cut_power) {
  if (quiet_ms < SENSOR_QUIET_MS) return SensorAction::NONE;
  if (since_try_ms < sensor_retry_wait_ms(resets_done)) return SensorAction::NONE;
  return can_cut_power && sensor_reset_cuts_power(resets_done) ? SensorAction::RESET_WITH_POWER_CUT
                                                                : SensorAction::RESET;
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
