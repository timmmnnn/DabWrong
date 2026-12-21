// Tests for firmware/dabwrong_logic.h: the states, the ready alert in each "Alert when"
// setting, hysteresis, the dunk alarm, a missing sensor, demo mode, the button profiles,
// and what the LED grid and the AtomS3 screen show. Run with tests/run.sh.
//
// The defaults below match the firmware's: target 250 °C, ready window ±8, idle below
// 60, hysteresis 2, dunk alarm at 120, alert when cooling down.

#include "check.h"
#include "dabwrong_logic.h"
#include "cooling_curves.h"

#include <algorithm>

#include <vector>

using namespace dabwrong;

namespace {

Settings defaults(int alert_when = ALERT_COOLING_DOWN) {
  return Settings{250.0f, 8.0f, 60.0f, 2.0f, 120.0f, alert_when};
}

// A device fed one reading at a time, counting what the logic asks for.
struct Device {
  Settings s;
  Memory mem;
  int alerts = 0;
  int dunks = 0;
  int changes = 0;
  int stop_flashes = 0;
  std::vector<int> zones;      // every zone it moved into, in order
  std::vector<float> alert_at; // the readings that sounded the ready alert

  explicit Device(Settings settings) : s(settings) {}

  Outcome read(float t) {
    const Outcome out = evaluate(mem, t, s);
    if (out.dunk) dunks++;
    if (out.changed) {
      changes++;
      zones.push_back(mem.zone);
    }
    if (out.stop_flash) stop_flashes++;
    if (out.ready_alert) {
      alerts++;
      alert_at.push_back(t);
    }
    return out;
  }

  // Readings from `from` to `to` in steps of `step` (either direction), both ends included.
  void ramp(float from, float to, float step = 0.5f) {
    if (from <= to) {
      for (float t = from; t <= to + 1e-3f; t += step) read(t);
    } else {
      for (float t = from; t >= to - 1e-3f; t -= step) read(t);
    }
  }

  void reset_counts() {
    alerts = dunks = changes = stop_flashes = 0;
    zones.clear();
    alert_at.clear();
  }
};

const std::vector<int> HEAT_UP_PAST{ZONE_IDLE, ZONE_BELOW, ZONE_READY, ZONE_TOO_HOT};
const std::vector<int> COOL_DOWN{ZONE_READY, ZONE_BELOW, ZONE_IDLE};

}  // namespace

// ---------- States ----------

TEST(state_names) {
  CHECK_EQ(zone_name(ZONE_UNKNOWN), "Idle");
  CHECK_EQ(zone_name(ZONE_IDLE), "Idle");
  CHECK_EQ(zone_name(ZONE_BELOW), "Below target");
  CHECK_EQ(zone_name(ZONE_READY), "Ready");
  CHECK_EQ(zone_name(ZONE_TOO_HOT), "Too hot");
}

TEST(zone_boundaries) {
  // Ready window is 242 to 258 inclusive
  CHECK_EQ(classify(59.9f, 250, 8, 60), (int) ZONE_IDLE);
  CHECK_EQ(classify(60.0f, 250, 8, 60), (int) ZONE_BELOW);
  CHECK_EQ(classify(241.9f, 250, 8, 60), (int) ZONE_BELOW);
  CHECK_EQ(classify(242.0f, 250, 8, 60), (int) ZONE_READY);
  CHECK_EQ(classify(258.0f, 250, 8, 60), (int) ZONE_READY);
  CHECK_EQ(classify(258.1f, 250, 8, 60), (int) ZONE_TOO_HOT);
}

TEST(first_reading_after_boot_sets_the_state_without_an_alert) {
  for (int mode : {ALERT_COOLING_DOWN, ALERT_HEATING_UP, ALERT_BOTH}) {
    Device d(defaults(mode));
    CHECK_EQ(d.mem.zone, (int) ZONE_UNKNOWN);
    const Outcome out = d.read(250);
    CHECK(out.changed);
    CHECK_EQ(d.mem.zone, (int) ZONE_READY);
    CHECK_EQ(d.alerts, 0);
  }
}

TEST(a_steady_reading_changes_nothing) {
  Device d(defaults());
  d.read(150);
  d.reset_counts();
  for (int i = 0; i < 100; i++) d.read(150);
  CHECK_EQ(d.changes, 0);
  CHECK_EQ(d.alerts, 0);
}

// ---------- Heat-up past the window ----------

TEST(heat_up_past_the_window_alerts_only_when_set_to_heating_up_or_both) {
  struct Case {
    int mode;
    int alerts;
  };
  for (Case c : {Case{ALERT_COOLING_DOWN, 0}, Case{ALERT_HEATING_UP, 1}, Case{ALERT_BOTH, 1}}) {
    Device d(defaults(c.mode));
    d.ramp(22, 350);
    CHECK(d.zones == HEAT_UP_PAST);
    CHECK_EQ(d.alerts, c.alerts);
    if (c.alerts == 1) CHECK_EQ(d.alert_at[0], 242.0f);  // as soon as it enters the window
  }
}

TEST(heating_straight_from_idle_into_the_window_counts_as_heating) {
  // A jump from idle straight into the window, as a reading can after a gap
  Device d(defaults(ALERT_HEATING_UP));
  d.read(40);
  d.read(250);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
  CHECK_EQ(d.alerts, 1);
}

// ---------- Cooling into ready ----------

TEST(cooling_into_the_window_alerts_only_when_set_to_cooling_down_or_both) {
  struct Case {
    int mode;
    int alerts;
  };
  for (Case c : {Case{ALERT_COOLING_DOWN, 1}, Case{ALERT_HEATING_UP, 0}, Case{ALERT_BOTH, 1}}) {
    Device d(defaults(c.mode));
    d.ramp(22, 350);
    d.reset_counts();
    d.ramp(350, 250);
    CHECK_EQ(d.mem.zone, (int) ZONE_READY);
    CHECK_EQ(d.alerts, c.alerts);
    if (c.alerts == 1) CHECK_EQ(d.alert_at[0], 258.0f);  // as soon as it enters the window
  }
}

TEST(a_whole_session_alerts_once_per_pass_through_the_window) {
  struct Case {
    int mode;
    int alerts;
  };
  for (Case c : {Case{ALERT_COOLING_DOWN, 1}, Case{ALERT_HEATING_UP, 1}, Case{ALERT_BOTH, 2}}) {
    Device d(defaults(c.mode));
    d.ramp(22, 350);
    d.ramp(350, 22);
    CHECK_EQ(d.alerts, c.alerts);
    CHECK_EQ(d.mem.zone, (int) ZONE_IDLE);
  }
}

TEST(cooling_through_the_window_and_on_down) {
  Device d(defaults());
  d.ramp(22, 350);
  d.reset_counts();
  d.ramp(350, 22);
  const std::vector<int> expected{ZONE_READY, ZONE_BELOW, ZONE_IDLE};
  CHECK(d.zones == expected);
}

TEST(going_back_into_the_window_from_below_counts_as_heating) {
  // Cooled out of the window, then a quick torch hit brings it back up
  Device cooling(defaults(ALERT_COOLING_DOWN));
  Device heating(defaults(ALERT_HEATING_UP));
  for (Device *d : {&cooling, &heating}) {
    d->ramp(22, 350);
    d->ramp(350, 230);
    d->reset_counts();
    d->ramp(230, 250);
  }
  CHECK_EQ(cooling.alerts, 0);
  CHECK_EQ(heating.alerts, 1);
}

TEST(leaving_ready_stops_the_flash_and_arriving_does_not) {
  Device d(defaults());
  d.read(300);
  CHECK(d.read(250).stop_flash == false);  // into Ready
  CHECK(d.read(230).stop_flash);           // out of Ready
  CHECK(d.read(30).stop_flash);            // any other change
}

// ---------- Hysteresis: no flapping ----------

TEST(ready_holds_within_hysteresis_of_the_window) {
  Device d(defaults(ALERT_BOTH));
  d.read(250);
  d.reset_counts();
  // Window 242 to 258, hysteresis 2: anything from 240 to 260 keeps it Ready
  for (float t : {241.0f, 240.0f, 259.0f, 260.0f, 240.5f, 259.5f, 250.0f}) d.read(t);
  CHECK_EQ(d.changes, 0);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);

  d.read(239.9f);
  CHECK_EQ(d.mem.zone, (int) ZONE_BELOW);
  d.read(250);
  d.read(260.1f);
  CHECK_EQ(d.mem.zone, (int) ZONE_TOO_HOT);
}

TEST(noise_at_the_top_edge_while_cooling_alerts_once) {
  Device d(defaults(ALERT_COOLING_DOWN));
  d.read(300);
  d.reset_counts();
  for (int i = 0; i < 40; i++) d.read(i % 2 ? 259.0f : 257.5f);  // ±0.75 around the edge
  CHECK_EQ(d.alerts, 1);
  CHECK_EQ(d.changes, 1);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
}

TEST(noise_at_the_bottom_edge_while_heating_alerts_once) {
  Device d(defaults(ALERT_HEATING_UP));
  d.read(200);
  d.reset_counts();
  for (int i = 0; i < 40; i++) d.read(i % 2 ? 241.0f : 242.5f);
  CHECK_EQ(d.alerts, 1);
  CHECK_EQ(d.changes, 1);
}

TEST(too_hot_has_no_hysteresis_on_the_way_down) {
  // Leaving Too hot happens as soon as the reading is back in the window
  Device d(defaults());
  d.read(300);
  d.read(258.0f);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
}

TEST(idle_holds_until_clearly_above_the_idle_point) {
  Device d(defaults());
  d.read(30);
  d.reset_counts();
  for (float t : {60.0f, 61.0f, 61.9f, 60.5f}) d.read(t);
  CHECK_EQ(d.changes, 0);
  d.read(62.0f);
  CHECK_EQ(d.mem.zone, (int) ZONE_BELOW);
  // Back down: idle again as soon as it's below the idle point
  d.read(59.9f);
  CHECK_EQ(d.mem.zone, (int) ZONE_IDLE);
}

// ---------- Settings changed from Home Assistant ----------

TEST(raising_the_target_mid_session_moves_the_state) {
  Device d(defaults(ALERT_BOTH));
  d.read(250);
  d.reset_counts();
  d.s.target = 300;  // window now 292 to 308
  d.read(250);
  CHECK_EQ(d.mem.zone, (int) ZONE_BELOW);
  d.s.target = 200;  // window now 192 to 208
  d.read(250);
  CHECK_EQ(d.mem.zone, (int) ZONE_TOO_HOT);
  CHECK_EQ(d.alerts, 0);
}

TEST(widening_the_window_brings_a_reading_into_ready) {
  Device d(defaults(ALERT_BOTH));
  d.read(270);
  CHECK_EQ(d.mem.zone, (int) ZONE_TOO_HOT);
  d.s.tolerance = 25;
  d.read(270);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
  CHECK_EQ(d.alerts, 1);  // counts as cooling into the window
}

// ---------- Dunk alarm ----------

TEST(dunk_alarm_fires_once_after_a_hot_session) {
  Device d(defaults());
  d.ramp(22, 350);
  CHECK_EQ(d.dunks, 0);
  CHECK(d.mem.session_hot);
  d.ramp(350, 22);
  CHECK_EQ(d.dunks, 1);
  CHECK(!d.mem.session_hot);
}

TEST(dunk_alarm_fires_as_it_drops_below_the_dunk_temperature) {
  Device d(defaults());
  d.read(250);
  CHECK(!d.read(120.0f).dunk);  // not below yet
  CHECK(d.read(119.5f).dunk);
  CHECK(!d.read(119.0f).dunk);  // once only
}

TEST(dunk_alarm_needs_the_banger_to_reach_the_window_first) {
  Device d(defaults());
  d.ramp(22, 241.5f);  // just short of the window
  d.ramp(241.5f, 22);
  CHECK_EQ(d.dunks, 0);
}

TEST(dunk_alarm_arms_again_for_the_next_session) {
  Device d(defaults());
  for (int session = 0; session < 3; session++) {
    d.ramp(22, 300);
    d.ramp(300, 22);
  }
  CHECK_EQ(d.dunks, 3);
}

TEST(dunk_alarm_is_the_same_in_every_alert_setting) {
  for (int mode : {ALERT_COOLING_DOWN, ALERT_HEATING_UP, ALERT_BOTH}) {
    Device d(defaults(mode));
    d.ramp(22, 300);
    d.ramp(300, 22);
    CHECK_EQ(d.dunks, 1);
  }
}

TEST(dunk_alarm_follows_its_temperature_setting) {
  Device d(defaults());
  d.s.dunk_temp = 80;
  d.read(250);
  CHECK(!d.read(100).dunk);
  CHECK(d.read(79).dunk);
}

TEST(dunk_alarm_above_the_bottom_of_the_window_fires_on_the_way_up_current_behaviour) {
  // Known quirk, kept as it is: with a dunk temperature above the bottom of the ready
  // window (here target 120 ±8, dunk 150), the alarm arms and fires during heat-up,
  // and again each time a reading between 112 and 150 arrives after a hotter one.
  Device d(defaults());
  d.s.target = 120;
  d.s.dunk_temp = 150;
  d.ramp(22, 200, 1);
  CHECK(d.dunks >= 1);
}

// ---------- Sensor missing or not a number ----------

TEST(a_missing_reading_changes_nothing) {
  Device d(defaults(ALERT_BOTH));
  d.ramp(22, 300);
  d.ramp(300, 250);
  const Memory before = d.mem;
  d.reset_counts();
  for (int i = 0; i < 20; i++) {
    const Outcome out = d.read(NAN);
    CHECK(!out.changed && !out.dunk && !out.ready_alert && !out.stop_flash);
  }
  CHECK_EQ(d.mem.zone, before.zone);
  CHECK_EQ(d.mem.session_hot, before.session_hot);
}

TEST(a_missing_reading_keeps_the_last_state_current_behaviour) {
  // Kept as it is: if the sensor drops out while Ready, the State stays "Ready" until
  // a real reading arrives (the LED grid and screen show the reading is missing).
  Device d(defaults());
  d.read(250);
  d.read(NAN);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
}

TEST(no_reading_at_boot_leaves_the_state_unknown) {
  Device d(defaults());
  d.read(NAN);
  CHECK_EQ(d.mem.zone, (int) ZONE_UNKNOWN);
  CHECK_EQ(d.changes, 0);
}

TEST(readings_carry_on_normally_after_a_gap) {
  Device d(defaults(ALERT_COOLING_DOWN));
  d.ramp(22, 300);
  d.read(NAN);
  d.read(NAN);
  d.ramp(300, 250);
  CHECK_EQ(d.alerts, 1);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
}

TEST(emissivity_correction) {
  // Emissivity 1.0 (or out of range): the reading is used as it is
  CHECK_EQ(correct_emissivity(250, 1.0f, 30), 250.0f);
  CHECK_EQ(correct_emissivity(250, 0.999f, 30), 250.0f);
  CHECK_EQ(correct_emissivity(250, 0.05f, 30), 250.0f);
  // No ambient or no emissivity yet: as it is
  CHECK_EQ(correct_emissivity(250, 0.95f, NAN), 250.0f);
  CHECK_EQ(correct_emissivity(250, NAN, 30), 250.0f);
  // A surface that emits less reads low, so the correction raises it
  const float c95 = correct_emissivity(250, 0.95f, 30);
  const float c80 = correct_emissivity(250, 0.80f, 30);
  CHECK(c95 > 250.0f && c95 < 265.0f);
  CHECK(c80 > c95);
  // A missing reading stays missing
  CHECK(std::isnan(correct_emissivity(NAN, 0.95f, 30)));
}

// ---------- Demo mode ----------

namespace {

struct DemoRun {
  Device dev;
  Demo demo;
  uint32_t now;
  int cycles = 0;          // completed heat-up to rest cycles
  float peak = -1000;
  bool left_ready_while_holding = false;
  std::vector<int> phases;  // every phase it moved into

  DemoRun(Settings s, uint32_t start_ms = 1000) : dev(s), demo(demo_start(22, start_ms)), now(start_ms) {}

  // Runs the firmware's 250 ms demo tick for `seconds`
  void run(float seconds) {
    const int ticks = (int) (seconds * 4);
    for (int i = 0; i < ticks; i++) {
      now += 250;
      const int before = demo.phase;
      demo_step(demo, now, 0.25f, 22, dev.s.target, dev.s.tolerance, 90);
      if (demo.phase != before) {
        phases.push_back(demo.phase);
        if (demo.phase == DEMO_HEAT) cycles++;
      }
      peak = std::max(peak, demo.t);
      dev.read(demo.t);
      if (demo.phase == DEMO_HOLD && before == DEMO_HOLD && dev.mem.zone != ZONE_READY)
        left_ready_while_holding = true;
    }
  }
};

}  // namespace

TEST(demo_cycle_goes_through_every_phase_in_order) {
  DemoRun r(defaults());
  r.run(400);
  const std::vector<int> one{DEMO_PEAK, DEMO_COOL_TO_TARGET, DEMO_HOLD, DEMO_COOL_DOWN, DEMO_REST, DEMO_HEAT};
  CHECK(r.phases.size() >= one.size());
  CHECK(std::vector<int>(r.phases.begin(), r.phases.begin() + one.size()) == one);
  CHECK(r.cycles >= 2);  // and then it repeats
}

TEST(demo_cycle_takes_about_three_minutes) {
  DemoRun r(defaults());
  while (r.cycles == 0 && r.now < 600000) r.run(0.25f);
  const float seconds = (r.now - 1000) / 1000.0f;
  CHECK(seconds > 150 && seconds < 220);
}

TEST(demo_pauses_at_the_peak_holds_and_rests_for_the_set_times) {
  DemoRun r(defaults());
  uint32_t entered[6] = {};
  float seconds_in[6] = {};
  int last = r.demo.phase;
  entered[last] = r.now;
  while (r.cycles == 0) {
    r.run(0.25f);
    if (r.demo.phase != last) {
      seconds_in[last] = (r.now - entered[last]) / 1000.0f;
      last = r.demo.phase;
      entered[last] = r.now;
    }
  }
  CHECK_NEAR(seconds_in[DEMO_PEAK], 4, 0.3);
  CHECK_NEAR(seconds_in[DEMO_HOLD], 20, 0.3);
  CHECK_NEAR(seconds_in[DEMO_REST], 10, 0.3);
  CHECK(seconds_in[DEMO_HEAT] > 10 && seconds_in[DEMO_HEAT] < 30);   // about 20 s
  CHECK(seconds_in[DEMO_COOL_DOWN] > 60 && seconds_in[DEMO_COOL_DOWN] < 120);  // about 1.5 minutes
}

TEST(demo_peaks_past_the_window_and_holds_in_it) {
  DemoRun r(defaults());
  r.run(200);
  CHECK_NEAR(r.peak, 250 + 8 + 90, 0.01);
  CHECK(!r.left_ready_while_holding);
}

TEST(demo_drives_the_same_states_and_alerts_as_a_real_session) {
  struct Case {
    int mode;
    int alerts;
  };
  for (Case c : {Case{ALERT_COOLING_DOWN, 1}, Case{ALERT_HEATING_UP, 1}, Case{ALERT_BOTH, 2}}) {
    DemoRun r(defaults(c.mode));
    while (r.cycles == 0) r.run(0.25f);
    const std::vector<int> expected{ZONE_IDLE, ZONE_BELOW, ZONE_READY, ZONE_TOO_HOT,
                                    ZONE_READY, ZONE_BELOW, ZONE_IDLE};
    CHECK(r.dev.zones == expected);
    CHECK_EQ(r.dev.alerts, c.alerts);
    CHECK_EQ(r.dev.dunks, 1);
    // The second cycle does the same again
    r.dev.reset_counts();
    while (r.cycles == 1) r.run(0.25f);
    CHECK_EQ(r.dev.alerts, c.alerts);
    CHECK_EQ(r.dev.dunks, 1);
  }
}

TEST(demo_completes_at_the_extremes_of_the_settings) {
  // Lowest and highest target, narrowest and widest window
  for (float target : {90.0f, 250.0f, 370.0f}) {
    for (float tol : {2.0f, 30.0f}) {
      Settings s = defaults();
      s.target = target;
      s.tolerance = tol;
      DemoRun r(s);
      r.run(600);
      CHECK(r.cycles >= 2);
      CHECK(!r.left_ready_while_holding);
    }
  }
}

TEST(demo_follows_a_target_changed_mid_cycle) {
  DemoRun r(defaults());
  r.run(30);  // past the peak, cooling
  r.dev.s.target = 200;
  r.run(400);
  CHECK(r.cycles >= 1);
  CHECK(!r.left_ready_while_holding);
}

TEST(demo_timing_survives_the_millis_clock_wrapping) {
  // millis() wraps to 0 after about 49 days
  Demo d{348.0f, DEMO_PEAK, 0xFFFFF000u};
  demo_step(d, 0x00000100u, 0.25f, 22, 250, 8, 90);  // 4.35 s later, across the wrap
  CHECK_EQ(d.phase, (int) DEMO_COOL_TO_TARGET);
  Demo e{348.0f, DEMO_PEAK, 0xFFFFF000u};
  demo_step(e, 0xFFFFF100u, 0.25f, 22, 250, 8, 90);  // only 0.25 s later
  CHECK_EQ(e.phase, (int) DEMO_PEAK);
}

// ---------- Atom Matrix LED grid ----------

TEST(led_bar_fills_while_heating) {
  // Below target: one LED at the idle point, all 25 at the bottom of the window
  CHECK_EQ(led_bar(ZONE_BELOW, 60, 250, 8, 60, 15, 150).lit, 1);
  CHECK_EQ(led_bar(ZONE_BELOW, 151, 250, 8, 60, 15, 150).lit, 13);
  CHECK_EQ(led_bar(ZONE_BELOW, 241.9f, 250, 8, 60, 15, 150).lit, 25);
}

TEST(led_bar_empties_while_cooling_and_turns_amber_when_almost_there) {
  const Bar just_over = led_bar(ZONE_TOO_HOT, 259, 250, 8, 60, 15, 150);
  CHECK_EQ(just_over.lit, 1);
  CHECK(just_over.amber);
  CHECK(led_bar(ZONE_TOO_HOT, 273, 250, 8, 60, 15, 150).amber);    // 15 over: still amber
  CHECK(!led_bar(ZONE_TOO_HOT, 274, 250, 8, 60, 15, 150).amber);   // 16 over: red
  CHECK_EQ(led_bar(ZONE_TOO_HOT, 408, 250, 8, 60, 15, 150).lit, 25);
  CHECK_EQ(led_bar(ZONE_TOO_HOT, 600, 250, 8, 60, 15, 150).lit, 25);
}

TEST(led_bar_handles_a_window_below_the_idle_point) {
  // Target 90 ±30 puts the window's bottom at the idle point: no divide by zero
  const Bar b = led_bar(ZONE_BELOW, 60, 90, 30, 60, 15, 150);
  CHECK(b.lit >= 1 && b.lit <= 25);
}

// ---------- AtomS3 screen ----------

TEST(screen_words_for_each_state) {
  const float band = 0.3f, nearly = 15;
  CHECK_EQ(screen_state(ZONE_READY, NAN, 250, 8, 0, band, nearly).label, "NO READING");
  CHECK_EQ(screen_state(ZONE_UNKNOWN, 25, 250, 8, 0, band, nearly).label, "IDLE");
  CHECK_EQ(screen_state(ZONE_IDLE, 40, 250, 8, 0, band, nearly).label, "IDLE");
  CHECK_EQ(screen_state(ZONE_BELOW, 200, 250, 8, 2.0f, band, nearly).label, "HEATING");
  CHECK_EQ(screen_state(ZONE_BELOW, 200, 250, 8, 0.0f, band, nearly).label, "HEATING");
  CHECK_EQ(screen_state(ZONE_BELOW, 200, 250, 8, -1.0f, band, nearly).label, "TOO COOL");
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, -1.0f, band, nearly).label, "READY");
  CHECK_EQ(screen_state(ZONE_TOO_HOT, 265, 250, 8, -1.0f, band, nearly).label, "ALMOST");
  CHECK_EQ(screen_state(ZONE_TOO_HOT, 265, 250, 8, 1.0f, band, nearly).label, "TOO HOT");
  CHECK_EQ(screen_state(ZONE_TOO_HOT, 320, 250, 8, -1.0f, band, nearly).label, "COOLING");
  CHECK_EQ(screen_state(ZONE_TOO_HOT, 320, 250, 8, 1.0f, band, nearly).label, "TOO HOT");
}

TEST(screen_colours_for_each_state) {
  const float band = 0.3f, nearly = 15;
  CHECK_EQ((int) screen_state(ZONE_IDLE, 40, 250, 8, 0, band, nearly).accent, (int) ACCENT_MUTED);
  CHECK_EQ((int) screen_state(ZONE_BELOW, 200, 250, 8, 0, band, nearly).accent, (int) ACCENT_BLUE);
  CHECK_EQ((int) screen_state(ZONE_READY, 250, 250, 8, 0, band, nearly).accent, (int) ACCENT_GREEN);
  CHECK_EQ((int) screen_state(ZONE_TOO_HOT, 265, 250, 8, 1, band, nearly).accent, (int) ACCENT_AMBER);
  CHECK_EQ((int) screen_state(ZONE_TOO_HOT, 320, 250, 8, 1, band, nearly).accent, (int) ACCENT_RED);
  // White text on the blue and red bands only
  CHECK(screen_state(ZONE_BELOW, 200, 250, 8, 0, band, nearly).dark_band);
  CHECK(screen_state(ZONE_TOO_HOT, 320, 250, 8, -1, band, nearly).dark_band);
  CHECK(!screen_state(ZONE_TOO_HOT, 265, 250, 8, -1, band, nearly).dark_band);
  CHECK(!screen_state(ZONE_READY, 250, 250, 8, 0, band, nearly).dark_band);
}

TEST(screen_trend) {
  CHECK_EQ(next_trend(5.0f, NAN, 200), 0.0f);
  CHECK_EQ(next_trend(5.0f, 200, NAN), 0.0f);
  // Rising a steady 2 °C a second settles at +2
  float trend = 0, last = 100;
  for (int i = 1; i <= 30; i++) {
    const float t = 100 + 2.0f * i;
    trend = next_trend(trend, t, last);
    last = t;
  }
  CHECK_NEAR(trend, 2.0, 0.01);
}

TEST(screen_follows_a_demo_cool_down) {
  // Through a demo cycle the screen reads TOO HOT on the way up past the window,
  // COOLING then ALMOST on the way down, READY, then IDLE at the end
  DemoRun r(defaults());
  float trend = 0, last = NAN;
  std::vector<std::string> seen;
  for (int s = 0; s < 200; s++) {
    r.run(1);
    trend = next_trend(trend, r.demo.t, last);
    last = r.demo.t;
    const char *label = screen_state(r.dev.mem.zone, r.demo.t, 250, 8, trend, 0.3f, 15).label;
    if (seen.empty() || seen.back() != label) seen.push_back(label);
  }
  auto index_of = [&](const char *label, size_t from) {
    for (size_t i = from; i < seen.size(); i++)
      if (seen[i] == label) return (int) i;
    return -1;
  };
  const int heating = index_of("HEATING", 0);
  const int too_hot = index_of("TOO HOT", heating);
  const int cooling = index_of("COOLING", too_hot);
  const int almost = index_of("ALMOST", cooling);
  const int ready = index_of("READY", almost);
  const int idle = index_of("IDLE", ready);
  CHECK(heating >= 0 && too_hot > heating && cooling > too_hot && almost > cooling && ready > almost &&
        idle > ready);
}

TEST(single_clicks_cycle_through_the_four_profiles) {
  // Nothing picked yet (-1) starts at Low, then Medium, High, Household and back to Low
  CHECK_EQ(PROFILE_COUNT, 4);
  CHECK_EQ(next_profile(-1), 0);
  CHECK_EQ(next_profile(0), 1);
  CHECK_EQ(next_profile(1), 2);
  CHECK_EQ(next_profile(2), PROFILE_HOUSEHOLD);
  CHECK_EQ(next_profile(PROFILE_HOUSEHOLD), 0);
  // A stored value that's out of range (from a future version, say) starts again at Low
  CHECK_EQ(next_profile(7), 0);
  int p = -1;
  for (int i = 0; i < 30; i++) {
    p = next_profile(p);
    CHECK(p >= 0 && p < PROFILE_COUNT);
  }
}

TEST(double_click_starts_the_picked_profile_or_low) {
  CHECK_EQ(profile_to_start(-1), 0);
  CHECK_EQ(profile_to_start(0), 0);
  CHECK_EQ(profile_to_start(1), 1);
  CHECK_EQ(profile_to_start(2), 2);
  CHECK_EQ(profile_to_start(3), 3);
  CHECK_EQ(profile_to_start(4), 0);
  CHECK_NEAR(profile_temp(-1, 230, 260, 300), 230, 0);
  CHECK_NEAR(profile_temp(0, 230, 260, 300), 230, 0);
  CHECK_NEAR(profile_temp(1, 230, 260, 300), 260, 0);
  CHECK_NEAR(profile_temp(2, 230, 260, 300), 300, 0);
  // Household has no target temperature
  CHECK(std::isnan(profile_temp(PROFILE_HOUSEHOLD, 230, 260, 300)));
}

TEST(only_the_household_profile_is_household) {
  CHECK(is_household(PROFILE_HOUSEHOLD));
  for (int p = -1; p < PROFILE_HOUSEHOLD; p++) CHECK(!is_household(p));
  CHECK(!is_household(7));
}

TEST(profile_names) {
  CHECK_EQ(profile_name(0), "Low");
  CHECK_EQ(profile_name(1), "Medium");
  CHECK_EQ(profile_name(2), "High");
  CHECK_EQ(profile_name(-1), "Low");
  CHECK_EQ(profile_label(0), "LOW");
  CHECK_EQ(profile_label(1), "MEDIUM");
  CHECK_EQ(profile_label(2), "HIGH");
  CHECK_EQ(profile_name(PROFILE_HOUSEHOLD), "Household");
  CHECK_EQ(profile_label(PROFILE_HOUSEHOLD), "HOUSEHOLD");
}

TEST(each_profile_has_its_own_beep) {
  CHECK_EQ(std::string(profile_beep(0)), std::string("low"));
  CHECK_EQ(std::string(profile_beep(1)), std::string("medium"));
  CHECK_EQ(std::string(profile_beep(2)), std::string("high"));
  CHECK_EQ(std::string(profile_beep(PROFILE_HOUSEHOLD)), std::string("household"));
  CHECK_EQ(std::string(profile_beep(-1)), std::string("low"));
  for (int p = 0; p < PROFILE_COUNT; p++) CHECK(is_profile_beep(profile_beep(p)));
  CHECK(!is_profile_beep("ready"));
  CHECK(!is_profile_beep("click"));
}

TEST(profile_dots_sit_on_the_middle_row_one_two_three) {
  for (int p = 0; p < PROFILE_HOUSEHOLD; p++) {
    const uint32_t dots = profile_dots(p);
    int count = 0;
    for (int i = 0; i < 32; i++) {
      if (!(dots & (1u << i))) continue;
      count++;
      CHECK(i >= 10 && i <= 14);  // middle row of the 5 x 5 grid
    }
    CHECK_EQ(count, p + 1);
    // Symmetric around the centre LED, so the grid reads the same either way up
    for (int i = 10; i <= 14; i++) CHECK_EQ((bool) (dots & (1u << i)), (bool) (dots & (1u << (24 - i))));
  }
}

TEST(household_shows_a_house_that_reads_the_same_mirrored) {
  const uint32_t house = profile_dots(PROFILE_HOUSEHOLD);
  CHECK(house != 0u);
  CHECK((house >> 25) == 0u);       // on the 5 x 5 grid
  CHECK(house & (1u << 2));          // roof peak, top centre
  CHECK((house & 0x1F00000u) == 0x1F00000u);   // a full bottom row: the floor
  for (int p = 0; p < PROFILE_HOUSEHOLD; p++) CHECK(house != profile_dots(p));
  // Left-right mirror image of itself
  for (int row = 0; row < 5; row++)
    for (int col = 0; col < 5; col++)
      CHECK_EQ((bool) (house & (1u << (row * 5 + col))), (bool) (house & (1u << (row * 5 + 4 - col))));
}

TEST(household_emissivity_swaps_quartz_for_the_surface) {
  // A stock sensor calibrated on quartz: the Household emissivity is used as it is
  CHECK_NEAR(household_emissivity(QUARTZ_EMISSIVITY, 0.95f), 0.95f, 1e-6f);
  CHECK_NEAR(household_emissivity(QUARTZ_EMISSIVITY, 0.90f), 0.90f, 1e-6f);
  // A DCI sensor at half gain, calibrated to 0.53 on quartz: the chip's factor stays
  CHECK_NEAR(household_emissivity(0.53f, 0.95f), 0.53f, 1e-6f);
  CHECK_NEAR(household_emissivity(0.53f, 0.98f), 0.53f * 0.98f / 0.95f, 1e-6f);
  CHECK(household_emissivity(0.53f, 0.98f) > household_emissivity(0.53f, 0.95f));
  // Never past 1.0 (correct_emissivity then leaves the reading as it is)
  CHECK_NEAR(household_emissivity(1.0f, 1.0f), 1.0f, 1e-6f);
  // A missing setting falls back to the other one
  CHECK_NEAR(household_emissivity(NAN, 0.95f), 0.95f, 1e-6f);
  CHECK_NEAR(household_emissivity(0.53f, NAN), 0.53f, 1e-6f);
}

TEST(household_emissivity_edits_by_hundredths_inside_its_range) {
  CHECK_NEAR(adjust_household_emissivity(0.95f, PROFILE_STEP), 0.96f, 1e-6f);
  CHECK_NEAR(adjust_household_emissivity(0.95f, -PROFILE_STEP), 0.94f, 1e-6f);
  CHECK_NEAR(adjust_household_emissivity(1.00f, PROFILE_STEP), 1.00f, 1e-6f);
  CHECK_NEAR(adjust_household_emissivity(0.50f, -PROFILE_STEP), 0.50f, 1e-6f);
  CHECK(std::isnan(adjust_household_emissivity(NAN, PROFILE_STEP)));
  // Forty taps up and forty down land back where they started, on whole hundredths
  float e = 0.95f;
  for (int i = 0; i < 40; i++) e = adjust_household_emissivity(e, -1);
  CHECK_NEAR(e, 0.55f, 1e-6f);
  for (int i = 0; i < 40; i++) e = adjust_household_emissivity(e, 1);
  CHECK_NEAR(e, 0.95f, 1e-6f);
  // A value between hundredths snaps onto them
  CHECK_NEAR(adjust_household_emissivity(0.953f, 1), 0.96f, 1e-6f);
  CHECK_EQ(emissivity_hundredths(0.95f), 95);
  CHECK_EQ(emissivity_hundredths(1.0f), 100);
  CHECK_EQ(emissivity_hundredths(NAN), 0);
}

TEST(household_reads_skin_the_same_whichever_sensor_gain) {
  // A surface at 36 °C in a 21 °C room with emissivity 0.95. The full-gain sensor sees
  // e x (T^4 - Ta^4); the half-gain one sees half that, which its calibration (0.53 on
  // quartz) already carries. Both should read back 36 °C in Household.
  auto k4 = [](float c) { const float k = c + 273.15f; return k * k * k * k; };
  const float ta = 21, surface = 36, e = 0.95f;
  auto seen = [&](float factor) {
    const float t4 = k4(ta) + factor * e * (k4(surface) - k4(ta));
    return powf(t4, 0.25f) - 273.15f;
  };
  const float full = seen(1.0f), half = seen(0.53f / QUARTZ_EMISSIVITY);
  CHECK_NEAR(correct_emissivity(full, household_emissivity(QUARTZ_EMISSIVITY, e), ta), surface, 0.05f);
  CHECK_NEAR(correct_emissivity(half, household_emissivity(0.53f, e), ta), surface, 0.05f);
}

TEST(a_click_during_an_alert_only_silences_it) {
  CHECK(click_silences(true, false));
  CHECK(click_silences(false, true));
  CHECK(click_silences(true, true));
  CHECK(!click_silences(false, false));
}

TEST(starting_a_profile_moves_the_state_like_changing_the_target) {
  // Sitting at 262 °C: Ready for the Medium profile (260 ±8), Too hot for Low (230 ±8)
  Device d(defaults());
  d.s.target = profile_temp(1, 230, 260, 300);
  d.read(262);
  CHECK_EQ(d.mem.zone, (int) ZONE_READY);
  d.s.target = profile_temp(0, 230, 260, 300);
  d.read(262);
  CHECK_EQ(d.mem.zone, (int) ZONE_TOO_HOT);
  // Cooling into Low's window then gives the usual ready alert
  d.reset_counts();
  d.ramp(262, 235);
  CHECK_EQ(d.alerts, 1);
}

// The grid as text, top row first, '#' for a lit LED, for readable scroll tests.
static std::string grid(uint32_t mask) {
  std::string out;
  for (int row = 0; row < 5; row++) {
    for (int x = 0; x < 5; x++) out += (mask & (1u << (row * 5 + x))) ? '#' : '.';
    if (row < 4) out += '/';
  }
  return out;
}

TEST(scroll_digits_are_three_by_five) {
  // Every digit fits 3 columns, uses every row, and no two look the same
  for (int d = 0; d <= 9; d++) {
    for (int row = 0; row < 5; row++) CHECK(digit_row(d, row) <= 7);
    for (int e = d + 1; e <= 9; e++) {
      bool differ = false;
      for (int row = 0; row < 5; row++) differ = differ || digit_row(d, row) != digit_row(e, row);
      CHECK(differ);
    }
  }
  CHECK_EQ((int) digit_row(10, 0), 0);
  CHECK_EQ((int) digit_row(0, 5), 0);
}

TEST(scroll_reads_the_digits_in_order) {
  CHECK_EQ(digit_count(5), 1);
  CHECK_EQ(digit_count(90), 2);
  CHECK_EQ(digit_count(260), 3);
  CHECK_EQ(digit_count(1000), 4);
  CHECK_EQ(digit_at(260, 0), 2);
  CHECK_EQ(digit_at(260, 1), 6);
  CHECK_EQ(digit_at(260, 2), 0);
  CHECK_EQ(digit_at(90, 0), 9);
  CHECK_EQ(digit_at(90, 1), 0);
  CHECK_EQ(scroll_width(260), 11);
  CHECK_EQ(scroll_frames(260), 15);
  CHECK_EQ(scroll_frames(90), 11);
}

TEST(scroll_enters_from_the_right_and_leaves_at_the_left) {
  // Frame 0: the 2's left column at the right edge
  CHECK_EQ(grid(scroll_frame(260, 0)), "....#/...../....#/....#/....#");
  // Frame 4: the whole 2 in the left 3 columns, the blank gap, then the 6's left column
  CHECK_EQ(grid(scroll_frame(260, 4)), "###.#/..#.#/###.#/#...#/###.#");
  // Frame 12: the whole 0 at the left edge
  CHECK_EQ(grid(scroll_frame(260, 12)), "###../#.#../#.#../#.#../###..");
  // Blank before it starts and once it has gone
  CHECK_EQ(scroll_frame(260, -1), 0u);
  CHECK_EQ(scroll_frame(260, scroll_frames(260)), 0u);
  CHECK(scroll_frame(260, scroll_frames(260) - 1) != 0u);
}

TEST(scroll_starts_with_the_first_digit_showing) {
  // A click shows the number at once: the first frame drawn has the whole first digit
  // at the left edge, never a blank grid
  CHECK_EQ(grid(scroll_frame(260, SCROLL_FIRST_FRAME)).substr(0, 3), "###");
  CHECK_EQ(grid(scroll_frame(300, SCROLL_FIRST_FRAME)).substr(0, 3), "###");
  for (int t = 90; t <= 370; t++) CHECK(scroll_frame(t, SCROLL_FIRST_FRAME) != 0u);
  CHECK_EQ(scroll_shown_frames(260), 11);
  CHECK_EQ(scroll_shown_frames(90), 7);
}

TEST(profiles_have_their_own_colours) {
  // Low green, Medium orange, High red, and anything out of range is Low's
  CHECK(profile_rgb(0).g == 255 && profile_rgb(0).r == 0);
  CHECK(profile_rgb(1).r == 255 && profile_rgb(1).g > 0 && profile_rgb(1).g < 255);
  CHECK(profile_rgb(2).r == 255 && profile_rgb(2).g == 0);
  CHECK(profile_rgb(-1).g == profile_rgb(0).g && profile_rgb(-1).r == profile_rgb(0).r);
  // Household white
  CHECK(profile_rgb(PROFILE_HOUSEHOLD).r == 255 && profile_rgb(PROFILE_HOUSEHOLD).g == 255 &&
        profile_rgb(PROFILE_HOUSEHOLD).b == 255);
}

TEST(editing_steps_by_five_inside_the_setting_range) {
  CHECK_NEAR(adjust_profile_temp(230, PROFILE_STEP), 235, 0);
  CHECK_NEAR(adjust_profile_temp(230, -PROFILE_STEP), 225, 0);
  CHECK_NEAR(adjust_profile_temp(368, PROFILE_STEP), 370, 0);
  CHECK_NEAR(adjust_profile_temp(370, PROFILE_STEP), 370, 0);
  CHECK_NEAR(adjust_profile_temp(92, -PROFILE_STEP), 90, 0);
  CHECK(std::isnan(adjust_profile_temp(NAN, PROFILE_STEP)));
}

TEST(passing_up_through_the_window_is_still_heating) {
  const float band = 0.3f, nearly = 15;
  // Cooling down (the default): rising through the window reads HEATING, in blue
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, 3.0f, band, nearly).label, "HEATING");
  CHECK_EQ((int) screen_state(ZONE_READY, 250, 250, 8, 3.0f, band, nearly).accent, (int) ACCENT_BLUE);
  // Holding or cooling in the window: READY
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, 0.1f, band, nearly).label, "READY");
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, -2.0f, band, nearly).label, "READY");
  // Heating up or Both: rising through the window is READY, as those alerts say
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, 3.0f, band, nearly, ALERT_HEATING_UP).label, "READY");
  CHECK_EQ(screen_state(ZONE_READY, 250, 250, 8, 3.0f, band, nearly, ALERT_BOTH).label, "READY");
}

TEST(countdown_to_ready_only_while_cooling_above_the_window) {
  // 30 °C above the top of the window (258), cooling 1.5 °C a second: 20 seconds
  CHECK_NEAR(seconds_to_ready(288, 250, 8, -1.5f), 20, 0.01);
  // Heating up, holding, or already in or below the window: no countdown
  CHECK(std::isnan(seconds_to_ready(288, 250, 8, 2.0f)));
  CHECK(std::isnan(seconds_to_ready(288, 250, 8, -0.1f)));
  CHECK(std::isnan(seconds_to_ready(255, 250, 8, -1.5f)));
  CHECK(std::isnan(seconds_to_ready(200, 250, 8, -1.5f)));
  CHECK(std::isnan(seconds_to_ready(NAN, 250, 8, -1.5f)));
  // Too far off to say
  CHECK(std::isnan(seconds_to_ready(390, 250, 8, -0.2f)));
  // Shown as whole seconds up to a minute, then in steps of 5
  CHECK_EQ(countdown_shown(0.2f), 1);
  CHECK_EQ(countdown_shown(7.3f), 8);
  CHECK_EQ(countdown_shown(11.0f), 11);
  CHECK_EQ(countdown_shown(59.5f), 60);
  CHECK_EQ(countdown_shown(61.0f), 65);
  CHECK_EQ(countdown_shown(NAN), -1);
  // Up by a second or two from noise: it stays put; down, or a real change, it moves
  CHECK_EQ(countdown_steady(20, 21), 20);
  CHECK_EQ(countdown_steady(20, 22), 20);
  CHECK_EQ(countdown_steady(20, 19), 19);
  CHECK_EQ(countdown_steady(20, 30), 30);
  CHECK_EQ(countdown_steady(-1, 30), 30);
}

TEST(a_stuck_hot_reading_counts_as_the_sensor_limit) {
  float last = NAN;
  int still = 0;
  // A banger heating up: never the limit
  for (float t = 150; t < 279; t += 3) CHECK(!track_sensor_limit(last, still, t));
  // Stuck at 280.2: the limit after a second's worth of readings
  CHECK(!track_sensor_limit(last, still, 280.2f));
  for (int i = 1; i < LIMIT_STILL_READS; i++) CHECK(!track_sensor_limit(last, still, 280.2f));
  CHECK(track_sensor_limit(last, still, 280.2f));
  CHECK(track_sensor_limit(last, still, 280.21f));
  // Cooling again: no longer the limit at once
  CHECK(!track_sensor_limit(last, still, 276.0f));
  // A hot reading that wobbles a little never counts
  float wl = NAN;
  int ws = 0;
  for (int i = 0; i < 40; i++) CHECK(!track_sensor_limit(wl, ws, 300.0f + ((i % 2) ? 0.3f : -0.3f)));
  // Still but cool, or no reading: never the limit
  float cl = NAN;
  int cs = 0;
  for (int i = 0; i < 20; i++) CHECK(!track_sensor_limit(cl, cs, 25.0f));
  CHECK(!track_sensor_limit(cl, cs, NAN));
}

TEST(edit_mode_shows_the_temperature_over_and_over) {
  // Holds the first digit, scrolls the rest, then starts again, never a blank grid
  const int ms = 90;
  CHECK_EQ(edit_scroll_frame(260, 0, ms), SCROLL_FIRST_FRAME);
  CHECK_EQ(edit_scroll_frame(260, (EDIT_HOLD_FRAMES - 1) * ms, ms), SCROLL_FIRST_FRAME);
  CHECK_EQ(edit_scroll_frame(260, EDIT_HOLD_FRAMES * ms, ms), SCROLL_FIRST_FRAME);
  CHECK_EQ(edit_scroll_frame(260, (EDIT_HOLD_FRAMES + 1) * ms, ms), SCROLL_FIRST_FRAME + 1);
  const int period = EDIT_HOLD_FRAMES + scroll_shown_frames(260);
  CHECK_EQ(edit_scroll_frame(260, period * ms, ms), SCROLL_FIRST_FRAME);
  for (int t = 90; t <= 370; t += 5)
    for (uint32_t e = 0; e < 5000; e += 37) CHECK(scroll_frame(t, edit_scroll_frame(t, e, ms)) != 0u);
  CHECK_EQ(edit_scroll_frame(260, 1234, 0), SCROLL_FIRST_FRAME);
  CHECK(EDIT_TIMEOUT_MS >= 10000);
}

TEST(scroll_shows_every_profile_temperature) {
  // Each profile's temperature, across the whole settings range, lights only the 25 LEDs
  // and shows something on every frame
  for (int t = 90; t <= 370; t++) {
    for (int f = 0; f < scroll_frames(t); f++) {
      const uint32_t m = scroll_frame(t, f);
      CHECK((m >> 25) == 0u);
      CHECK(m != 0u);
    }
  }
}

// ---------- Hold at target ----------

namespace {

// Readings 250 ms apart, as the sensor gives them, with Hold at target set.
struct TimedDevice {
  Settings s;
  Memory mem;
  uint32_t now = 1000;
  int alerts = 0;
  std::vector<int> zones;

  explicit TimedDevice(uint32_t hold_ms) : s(defaults()) { s.ready_hold_ms = hold_ms; }

  void read(float t) {
    const Outcome out = evaluate(mem, t, s, now);
    if (out.changed) zones.push_back(mem.zone);
    if (out.ready_alert) alerts++;
    now += 250;
  }
  void hold(float t, uint32_t ms) {
    for (uint32_t i = 0; i < ms / 250; i++) read(t);
  }
};

}  // namespace

TEST(hold_zero_is_unchanged) {
  // No hold: the same as before, Ready on the first reading in the window
  TimedDevice d(0);
  d.read(300);
  d.read(255);
  CHECK_EQ(d.mem.zone, ZONE_READY);
  CHECK_EQ(d.alerts, 1);
}

TEST(hold_waits_for_a_steady_reading) {
  TimedDevice d(3000);
  d.read(300);
  CHECK_EQ(d.mem.zone, ZONE_TOO_HOT);
  d.hold(255, 3000);   // 12 readings, the last 2.75 s after the first
  CHECK_EQ(d.mem.zone, ZONE_TOO_HOT);
  CHECK_EQ(d.alerts, 0);
  d.read(255);         // 3 s after the first
  CHECK_EQ(d.mem.zone, ZONE_READY);
  CHECK_EQ(d.alerts, 1);
}

TEST(hold_ignores_a_quick_pass_through) {
  // Cooling fast through the window, 1 °C a reading: 16 readings (4 s) in it, hold 5 s
  TimedDevice d(5000);
  d.read(300);
  for (float t = 270; t >= 230; t -= 1) d.read(t);
  CHECK_EQ(d.alerts, 0);
  for (int z : d.zones) CHECK(z != ZONE_READY);
  CHECK_EQ(d.mem.zone, ZONE_BELOW);
}

TEST(hold_restarts_after_leaving_the_window) {
  TimedDevice d(3000);
  d.read(300);
  d.hold(255, 2000);
  d.read(265);         // out of the window (over 258): the clock starts again
  d.hold(255, 2000);
  CHECK_EQ(d.mem.zone, ZONE_TOO_HOT);
  d.hold(255, 1250);
  CHECK_EQ(d.mem.zone, ZONE_READY);
  CHECK_EQ(d.alerts, 1);
}

TEST(hold_keeps_ready_through_hysteresis) {
  // Once Ready, a reading just outside the window (within the hysteresis) stays Ready,
  // and coming back in doesn't need another hold
  TimedDevice d(3000);
  d.read(300);
  d.hold(255, 3250);
  CHECK_EQ(d.mem.zone, ZONE_READY);
  d.read(259);
  d.read(255);
  CHECK_EQ(d.mem.zone, ZONE_READY);
  CHECK_EQ(d.alerts, 1);
}

TEST(hold_still_arms_the_dunk_alarm) {
  // The dunk alarm arms at the bottom of the window whether or not Ready was reached
  TimedDevice d(5000);
  d.read(300);
  for (float t = 270; t >= 100; t -= 5) d.read(t);
  CHECK_EQ(d.alerts, 0);
  CHECK(!d.mem.session_hot);   // it armed, then fired and disarmed below 120 °C
}

TEST(sensor_watch_waits_for_three_quiet_seconds) {
  CHECK(dabwrong::sensor_watch(0, 0, 0, true) == dabwrong::SensorAction::NONE);
  CHECK(dabwrong::sensor_watch(2999, 2999, 0, true) == dabwrong::SensorAction::NONE);
  CHECK(dabwrong::sensor_watch(3000, 0, 0, true) == dabwrong::SensorAction::RESET);
}

TEST(sensor_watch_cuts_power_from_the_second_reset) {
  // First reset: the bus only. Then a power cut, 2 s after the first reset ended
  CHECK(dabwrong::sensor_watch(5000, 1999, 1, true) == dabwrong::SensorAction::NONE);
  CHECK(dabwrong::sensor_watch(5000, 2000, 1, true) == dabwrong::SensorAction::RESET_WITH_POWER_CUT);
  // A board that can't switch the sensor's power keeps doing bus resets
  CHECK(dabwrong::sensor_watch(5000, 2000, 1, false) == dabwrong::SensorAction::RESET);
}

TEST(sensor_watch_backs_off) {
  CHECK_EQ((int) dabwrong::sensor_retry_wait_ms(2), 10000);
  CHECK_EQ((int) dabwrong::sensor_retry_wait_ms(3), 30000);
  CHECK_EQ((int) dabwrong::sensor_retry_wait_ms(4), 60000);
  CHECK_EQ((int) dabwrong::sensor_retry_wait_ms(5), 300000);
  CHECK_EQ((int) dabwrong::sensor_retry_wait_ms(40), 300000);
  CHECK(dabwrong::sensor_watch(600000, 299999, 9, true) == dabwrong::SensorAction::NONE);
  CHECK(dabwrong::sensor_watch(600000, 300000, 9, true) == dabwrong::SensorAction::RESET_WITH_POWER_CUT);
}

// ---------- The cooling-curve countdown ----------
namespace {

// A banger cooling along Newton's law from `from` with cooling time `tau`
float newton(float from, float tau, float secs) { return COOL_ROOM + (from - COOL_ROOM) * expf(-secs / tau); }

// When a curve of readings (one a second) first gets down to `to`, by straight-line
// interpolation between the readings
template <size_t N>
float crossing(const curves::Point (&c)[N], float to) {
  for (size_t i = 1; i < N; i++)
    if (c[i].t <= to) return c[i - 1].s + (c[i - 1].t - to) / (c[i - 1].t - c[i].t) * (c[i].s - c[i - 1].s);
  return NAN;
}

template <size_t N>
float whole_tau(const curves::Point (&c)[N]) {
  CoolingFit f;
  for (const auto &p : c) cool_fit_add(f, 1.0, p.s, log((double) p.t - COOL_ROOM));
  float k = NAN, var = NAN;
  CHECK(cool_fit_rate(f, k, var));
  return 1.0f / k;
}

struct Errors {
  std::vector<float> fit, line;
  static float part(std::vector<float> v, float q) {
    std::sort(v.begin(), v.end());
    return v.empty() ? NAN : v[(size_t) (v.size() * q)];
  }
  float median(const std::vector<float> &v) const { return part(v, 0.5f); }
};

// Runs the countdown and the old straight-line estimate along a real curve for a few ready
// windows inside it, and collects how far off each was (in seconds, before the hold),
// starting 2 seconds in. tau_learned: what other sessions taught.
template <size_t N>
void replay(const curves::Point (&c)[N], float tau_learned, int sessions, Errors &e) {
  const float hi = c[0].t, lo = c[N - 1].t;
  for (float frac : {0.35f, 0.5f, 0.65f, 0.8f, 0.9f}) {
    const float top = hi - (hi - lo) * frac;
    const float tol = 5, target = top - tol;
    const float when = crossing(c, top);
    Countdown cd;
    float trend = 0, last = NAN;
    for (size_t i = 0; i < N && c[i].t > top; i++) {
      if (!std::isnan(last)) trend = 0.6f * trend + 0.4f * (c[i].t - last);
      last = c[i].t;
      const auto out = countdown_step(cd, c[i].t, i == 0 ? -1.0f : trend, (uint32_t) (c[i].s * 1000), target, tol,
                                      0, tau_learned, sessions);
      if (i < 2) continue;
      const float left = when - c[i].s;
      if (!std::isnan(out.seconds)) e.fit.push_back(fabsf(out.seconds - left));
      const float line = seconds_to_ready(c[i].t, target, tol, trend);
      if (!std::isnan(line)) e.line.push_back(fabsf(line - left));
    }
  }
}

}  // namespace

TEST(cooling_countdown_follows_a_newton_curve) {
  // Target 290 ±5, Hold at target 3 s, a banger with a 120 s cooling time from 360 °C.
  // Top of the window 295: it gets there after 120 ln(335/270) = 25.9 s, Ready 3 s later.
  Countdown c;
  const float tau = 120, ready_at = 120 * logf(335.0f / 270.0f) + 3;
  int shown = -1, last_shown = 1000;
  for (int s = 0; s <= 25; s++) {
    const float t = newton(360, tau, s);
    const auto out = countdown_step(c, t, -2.0f, s * 1000u, 290, 5, 3, tau, 3);
    CHECK(!std::isnan(out.seconds));
    CHECK_NEAR(out.seconds, ready_at - s, 0.5);
    shown = countdown_steady(last_shown == 1000 ? -1 : last_shown, countdown_shown(out.seconds));
    CHECK(shown <= last_shown);   // never counts up
    last_shown = shown;
  }
  // In the window: it counts down the hold, and teaches the cooling time once
  auto out = countdown_step(c, newton(360, tau, 26), -2.0f, 26000u, 290, 5, 3, tau, 3);
  CHECK(out.learned);
  CHECK_NEAR(out.session_tau, 120, 3);
  CHECK_NEAR(out.seconds, 3, 0.01);
  out = countdown_step(c, newton(360, tau, 27), -2.0f, 27000u, 290, 5, 3, tau, 3);
  CHECK(!out.learned);
  CHECK_NEAR(out.seconds, 2, 0.01);
  out = countdown_step(c, newton(360, tau, 29), -2.0f, 29000u, 290, 5, 3, tau, 3);
  CHECK(std::isnan(out.seconds));   // the ready alert's moment: the countdown is done
}

TEST(cooling_countdown_corrects_a_wrong_learned_time) {
  // It learned 200 s, but tonight's banger cools in 90 s: within a few seconds the live
  // fit takes over and the estimate is within a second
  Countdown c;
  const float truth = 90 * logf(335.0f / 270.0f);
  float last = NAN;
  for (int s = 0; s <= 10; s++) {
    const auto out = countdown_step(c, newton(360, 90, s), -2.0f, s * 1000u, 290, 5, 0, 200, 5);
    if (s == 0) CHECK(out.seconds > truth + 10);   // the learned time alone is well off
    last = out.seconds;
  }
  CHECK_NEAR(last, truth - 10, 1.0);
}

TEST(cooling_countdown_starts_only_when_cooling_above_the_window) {
  Countdown c;
  CHECK(std::isnan(countdown_step(c, 350, 2.0f, 0, 290, 5, 3, 120, 0).seconds));    // heating up
  CHECK(std::isnan(countdown_step(c, 350, -0.1f, 1000, 290, 5, 3, 120, 0).seconds));  // holding
  CHECK(std::isnan(countdown_step(c, 280, -2.0f, 2000, 290, 5, 3, 120, 0).seconds));  // already in the window
  CHECK(std::isnan(countdown_step(c, NAN, -2.0f, 3000, 290, 5, 3, 120, 0).seconds));  // no reading
  CHECK(!std::isnan(countdown_step(c, 350, -2.0f, 4000, 290, 5, 3, 120, 0).seconds));
  // Too far off to say: over 10 minutes
  Countdown far;
  CHECK(std::isnan(countdown_step(far, 500, -1.0f, 0, 100, 5, 3, 600, 3).seconds));
}

TEST(cooling_countdown_rides_out_a_glance_away_and_restarts_on_the_torch) {
  Countdown c;
  for (int s = 0; s < 8; s++) countdown_step(c, newton(360, 120, s), -2.0f, s * 1000u, 290, 5, 3, 120, 3);
  // The sensor looks at the room for a second: the countdown carries on from the curve
  const float expect = 120 * logf((newton(360, 120, 8) - 25) / 270.0f) + 3;
  auto out = countdown_step(c, 40, -20.0f, 8000, 290, 5, 3, 120, 3);
  CHECK_NEAR(out.seconds, expect, 0.5);
  out = countdown_step(c, newton(360, 120, 9), -2.0f, 9000, 290, 5, 3, 120, 3);
  CHECK_NEAR(out.seconds, expect - 1, 0.5);
  // The torch goes back on: no countdown until it cools again
  out = countdown_step(c, 340, 5.0f, 10000, 290, 5, 3, 120, 3);
  CHECK(std::isnan(out.seconds));
  CHECK(!c.cooling);
  // Five readings in a row somewhere else (the banger moved): it starts over from there
  Countdown m;
  for (int s = 0; s < 5; s++) countdown_step(m, newton(360, 120, s), -2.0f, s * 1000u, 290, 5, 3, 120, 3);
  for (int s = 5; s < 10; s++) out = countdown_step(m, newton(330, 120, s), -2.0f, s * 1000u, 290, 5, 3, 120, 3);
  CHECK_NEAR(out.seconds, 120 * logf((newton(330, 120, 9) - 25) / 270.0f) + 3, 1.0);
}

TEST(learning_the_cooling_time) {
  CHECK_NEAR(learn_cool_tau(125, 0, 140), 140, 0.01);       // the first session replaces the guess
  CHECK_NEAR(learn_cool_tau(140, 1, 100), 120, 0.01);       // the second moves it half way
  CHECK_NEAR(learn_cool_tau(120, 5, 150), 129, 0.01);       // later ones 30% of the way
  CHECK_NEAR(learn_cool_tau(120, 5, 5000), 120 + 0.3f * (COOL_TAU_MAX - 120), 0.01);  // kept in range
  CHECK_NEAR(learn_cool_tau(120, 5, NAN), 120, 0.01);
  // A short stretch (under 8 s to the window) teaches nothing
  Countdown c;
  CountdownOut out;
  for (int s = 0; s <= 5; s++) out = countdown_step(c, newton(305, 120, s), -2.0f, s * 1000u, 290, 5, 3, 120, 3);
  CHECK(!out.learned);
  // The blend: before any session the learned time counts for less
  CHECK(cool_prior_spread(0) > cool_prior_spread(3));
  CHECK_NEAR(cool_blend_rate(NAN, 0, false, NAN, NAN), 1 / COOL_TAU_DEFAULT, 1e-6);
}

TEST(cooling_countdown_beats_the_straight_line_on_real_curves) {
  // Tonight's four stretches. Each is replayed with the cooling time the other three would
  // have taught, as after a few sessions. The fit's typical error should be a second or
  // two, and well under the straight-line estimate's.
  const float ta = whole_tau(curves::curve_a), tb = whole_tau(curves::curve_b);
  const float tc = whole_tau(curves::curve_c), td = whole_tau(curves::curve_d);
  CHECK(ta > 80 && ta < 200 && tb > 80 && tb < 200 && tc > 60 && tc < 200 && td > 80 && td < 200);
  Errors e;
  replay(curves::curve_a, (tb + tc + td) / 3, 3, e);
  replay(curves::curve_b, (ta + tc + td) / 3, 3, e);
  replay(curves::curve_c, (ta + tb + td) / 3, 3, e);
  replay(curves::curve_d, (ta + tb + tc) / 3, 3, e);
  const float fit = e.median(e.fit), line = e.median(e.line);
  std::printf("    real curves: off by %.1f s typically and %.1f s at worst 1 in 10 with the curve fit,"
              " %.1f s and %.1f s with the straight line\n",
              fit, Errors::part(e.fit, 0.9f), line, Errors::part(e.line, 0.9f));
  CHECK(fit < 1.5f);
  CHECK(fit < line);
}

// ---------- Heat soak coach ----------
namespace {

// Target 290, window ±5, soak line 40 over (330), 10 s soak, the firmware's idle point,
// trend band and ceiling
SoakSettings soak_defaults(uint32_t soak_ms = 10000, float margin = 40) {
  return SoakSettings{290.0f, 5.0f, margin, soak_ms, 60.0f, 0.3f, 360.0f};
}

// Feeds one reading a second with the firmware's smoothed trend, counting stop cues.
struct Soaker {
  SoakSettings s;
  SoakMemory m;
  float trend = 0, last = NAN;
  int cues = 0;
  std::vector<int> phases;  // every phase it moved into, in order

  explicit Soaker(SoakSettings settings) : s(settings) {}

  void read(float t, bool at_limit = false) {
    trend = next_trend(trend, t, last);
    last = t;
    const auto out = soak_step(m, t, trend, at_limit, s);
    if (out.stop_cue) cues++;
    if (out.changed) phases.push_back(m.phase);
  }
  void ramp(float from, float to, float per_s) {
    const float step = from <= to ? per_s : -per_s;
    for (float t = from; from <= to ? t <= to : t >= to; t += step) read(t);
  }
  void hold(float t, int seconds, bool at_limit = false) {
    for (int i = 0; i < seconds; i++) read(t, at_limit);
  }
};

}  // namespace

TEST(soak_cue_after_soak_time_over_the_line) {
  Soaker d(soak_defaults());
  d.ramp(25, 345, 15);          // torch on: about 20 s to 345
  CHECK_EQ(d.m.phase, SOAK_SOAKING);
  CHECK_EQ(d.cues, 0);
  d.hold(345, 8);
  CHECK_EQ(d.cues, 0);           // not 10 s over the line yet
  d.hold(345, 3);
  CHECK_EQ(d.cues, 1);
  CHECK_EQ(d.m.phase, SOAK_STOP);
  d.hold(345, 5);                // still torching: the cue stays, but sounds once
  CHECK_EQ(d.cues, 1);
  CHECK_EQ(d.m.phase, SOAK_STOP);
  d.ramp(345, 300, 3);           // torch off: cooling hands over to the countdown
  CHECK_EQ(d.m.phase, SOAK_DONE);
  CHECK_EQ(d.cues, 1);
}

TEST(soak_ignores_a_stray_reading) {
  // The torch's flame in view can throw one reading far over the line
  Soaker d(soak_defaults(2000));
  d.ramp(25, 310, 15);
  for (int i = 0; i < 6; i++) {
    d.read(i % 2 ? 380 : 310);   // every other second over the line, never two in a row
  }
  CHECK_EQ(d.m.soaked_ms, 0u);
  CHECK_EQ(d.cues, 0);
}

TEST(soak_short_when_the_torch_comes_off_early) {
  Soaker d(soak_defaults());
  d.ramp(25, 340, 15);
  d.hold(340, 4);
  d.ramp(338, 310, 4);           // cooling from over the window, soak not done
  CHECK_EQ(d.m.phase, SOAK_SHORT);
  CHECK_EQ(d.cues, 0);
  const uint32_t so_far = d.m.soaked_ms;
  CHECK(so_far > 0);
  d.ramp(315, 345, 8);           // torch back on: the time already soaked still counts
  CHECK_EQ(d.m.phase, SOAK_SOAKING);
  d.hold(345, 10);
  CHECK_EQ(d.cues, 1);
}

TEST(soak_no_short_without_reaching_the_line) {
  // Heating to just over the window and letting it cool isn't a short soak
  Soaker d(soak_defaults());
  d.ramp(25, 315, 15);
  d.ramp(314, 296, 3);
  CHECK(d.m.phase != SOAK_SHORT);
  CHECK_EQ(d.cues, 0);
}

TEST(soak_next_heat_up_starts_afresh) {
  Soaker d(soak_defaults());
  d.ramp(25, 345, 15);
  d.hold(345, 12);
  d.ramp(345, 270, 3);           // cooled through the window and below it
  d.hold(270, 4);
  CHECK_EQ(d.m.phase, SOAK_IDLE);
  CHECK_EQ(d.m.soaked_ms, 0u);
  d.ramp(270, 345, 10);          // the next dab: torch on again
  d.hold(345, 5);
  CHECK_EQ(d.m.phase, SOAK_SOAKING);
  CHECK_EQ(d.cues, 1);
  d.hold(345, 6);
  CHECK_EQ(d.cues, 2);
}

TEST(soak_cue_gives_way_after_a_while) {
  // A reading stuck at the sensor's limit never shows it cooling; the cue still ends
  Soaker d(soak_defaults());
  d.ramp(25, 355, 15);
  d.hold(360, 12, true);
  CHECK_EQ(d.m.phase, SOAK_STOP);
  d.hold(360, 31, true);
  CHECK_EQ(d.m.phase, SOAK_DONE);
  CHECK_EQ(d.cues, 1);
}

TEST(soak_line_stays_under_the_ceiling) {
  // Target 340 + 40 would be 380, over what the sensor can read: the line is the ceiling,
  // and a reading stuck at the limit counts as over it
  SoakSettings s = soak_defaults(3000);
  s.target = 340;
  CHECK_NEAR(soak_line(s.target, s.margin, s.ceiling), 360.0f, 0.01f);
  Soaker d(s);
  d.ramp(25, 355, 15);
  d.hold(358, 5, true);
  CHECK_EQ(d.cues, 1);
}

TEST(soak_time_zero_cues_at_the_line) {
  Soaker d(soak_defaults(0));
  d.ramp(25, 320, 15);
  CHECK_EQ(d.cues, 0);
  d.read(331);
  CHECK_EQ(d.cues, 1);
}

TEST(soak_missing_reading_changes_nothing) {
  Soaker d(soak_defaults());
  d.ramp(25, 345, 15);
  const SoakMemory before = d.m;
  const auto out = soak_step(d.m, NAN, d.trend, false, d.s);
  CHECK(!out.changed && !out.stop_cue);
  CHECK_EQ(d.m.phase, before.phase);
  CHECK_EQ(d.m.soaked_ms, before.soaked_ms);
}

TEST(soak_names) {
  CHECK_EQ(std::string(soak_name(SOAK_IDLE)), std::string("Idle"));
  CHECK_EQ(std::string(soak_name(SOAK_STOP)), std::string("Stop torch"));
  CHECK_EQ(std::string(soak_name(SOAK_SHORT)), std::string("Short soak"));
}
