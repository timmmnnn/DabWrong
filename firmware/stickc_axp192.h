// The AXP192 power chip on the M5StickC Plus (v1 and v1.1), for dabwrong-stickc-plus.yaml.
//
// ESPHome has no AXP192 component, so the few registers DabWrong needs are set here over
// the StickC's internal I2C bus (G21 / G22, address 0x34). Register values follow
// M5Stack's own M5StickCPlus library (AXP192::begin, ScreenBreath, GetBatVoltage).
//
// Not for the StickC Plus2: it has no AXP192 and needs a different config.
#pragma once

#include <cmath>
#include "esphome/components/i2c/i2c.h"

namespace stickc {

inline esphome::i2c::I2CDevice &axp() {
  static esphome::i2c::I2CDevice dev;
  return dev;
}

inline uint8_t axp_read(uint8_t reg) {
  uint8_t v = 0;
  axp().read_byte(reg, &v);
  return v;
}

inline void axp_write(uint8_t reg, uint8_t v) { axp().write_byte(reg, v); }

// Power up the screen and the 5 V Grove output. Call once, before the display starts.
inline void axp_begin(esphome::i2c::I2CBus *bus) {
  axp().set_i2c_bus(bus);
  axp().set_i2c_address(0x34);
  axp_write(0x28, 0xCC);                     // LDO2 (backlight) and LDO3 (screen) at 3.0 V
  axp_write(0x82, 0xFF);                     // all ADCs on, for the battery readings
  axp_write(0x33, 0xC0);                     // charge the battery to 4.2 V at 100 mA
  axp_write(0x12, axp_read(0x12) | 0x4D);    // EXTEN (5 V Grove), LDO2, LDO3, DCDC1 on
  axp_write(0x36, 0x0C);                     // power key: 128 ms on, 4 s off
  axp_write(0x30, 0x80);                     // no VBUS hold limit
  axp_write(0x39, 0xFC);                     // battery temperature protection
  axp_write(0x35, 0xA2);                     // charge the RTC backup cell
  axp_write(0x32, 0x46);                     // battery detection on
}

// Screen backlight, 0 to 1. 0 turns the backlight supply (LDO2) off; anything else sets
// it between 2.5 V (dim) and 3.0 V (full, M5Stack's own maximum for this screen).
inline void set_backlight(float level) {
  const uint8_t on = axp_read(0x12);
  if (!(level > 0.0f)) {
    axp_write(0x12, on & ~0x04);
    return;
  }
  const int step = 7 + (int) lroundf(std::min(level, 1.0f) * 5.0f);   // 1.8 V + 0.1 V per step
  axp_write(0x28, (axp_read(0x28) & 0x0F) | (step << 4));
  axp_write(0x12, on | 0x04);
}

// Battery voltage in volts (1.1 mV per step), NAN if there's no reading
inline float battery_volts() {
  const uint8_t hi = axp_read(0x78), lo = axp_read(0x79);
  const float v = (((uint16_t) hi << 4) | (lo & 0x0F)) * 0.0011f;
  return v > 0.5f ? v : NAN;
}

// A rough charge level from the voltage: 3.3 V empty, 4.1 V full
inline float battery_percent(float volts) {
  if (std::isnan(volts)) return NAN;
  const float f = (volts - 3.3f) / (4.1f - 3.3f);
  return std::min(std::max(f, 0.0f), 1.0f) * 100.0f;
}

// Plugged in over USB-C
inline bool on_usb() { return (axp_read(0x00) & 0xA0) != 0; }   // ACIN or VBUS present

// The battery is charging
inline bool charging() { return (axp_read(0x01) & 0x40) != 0; }

}  // namespace stickc
