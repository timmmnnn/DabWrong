# Reading past 280 °C with a DCI sensor: lowering its gain

A GY-906-DCI board stops at about 280 °C because the medical (D) version of the MLX90614 runs its amplifier at a higher gain, and the chip's converter overloads. Lowering that gain one step, from 100 to 50, halves the signal and moves the limit to about 375 °C. This guide does that with a backup first and a way back.

The clean fix is still a GY-906-BCI board, which reads to 380 °C as it comes (see the [build guide](build-guide.md)). Do this only on a DCI board you're happy to experiment on.

> **The risk:** Melexis calibrates each chip at its shipped gain and lists the gain bits as ones to leave alone to keep that calibration. After the change the chip reads about half the signal, so DabWrong needs a different emissivity and a fresh calibration. The backup below lets you write the old setting back, but there's no guarantee the chip behaves exactly as before.

It was first done on a GY-906-DCI on an M5StickC Plus on 21 December 2026. After calibration it read 318 °C against an e-rig, and three calibration points from room temperature to 260 °C sat within 3 °C.

## What changes

The gain is three bits (13 to 11) of the chip's settings word, Config Register 1 at EEPROM address 0x05 (SMBus command 0x25):

| Bits | Setting | Change? |
| --- | --- | --- |
| 15 | Sensor self-test | No |
| 14 | Kt2 sign (factory) | No |
| 13..11 | Amplifier gain: code 100 = 25×, 101 = 50×, 110 = 100×, 111 = 100× | **Yes, one step down** |
| 10..8 | FIR filter | No |
| 7 | Ks sign (factory) | No |
| 6 | Single or dual IR sensor | No |
| 5..4 | PWM output | No |
| 3 | Factory bit | No |
| 2..0 | IIR filter | No |

On the first board this was done on, the word read 0xB7F5 (gain 100) and was changed to 0xAFF5 (gain 50). Yours may differ in the other bits: keep them as they are and change only bits 13..11.

Writing the EEPROM follows the datasheet: write 0x0000 to erase the cell, wait 10 ms, check it, write the new value, wait 10 ms, check it, then power the chip off and on so it loads the new value. Every write carries a CRC-8 (PEC) byte.

## 1. Add the chip tool to your config

Paste this into your device's YAML in the ESPHome builder, at the matching top-level sections. It needs your Grove I2C bus to have an id: on the StickC Plus it's already `bus_grove`; on the Atom Matrix and AtomS3, add `id: bus_grove` under `i2c:`.

It adds:

- **Back up sensor chip:** reads all 32 EEPROM words and shows them in Home Assistant as Sensor chip backup, with the settings word and gain in Sensor chip settings word. It writes nothing.
- **Allow sensor chip writes:** a switch that turns itself off after 60 seconds. Neither write button does anything unless it's on.
- **Lower sensor gain:** writes the new settings word, only if the chip still holds the old one and only the gain bits differ.
- **Restore sensor gain:** writes the old settings word back.

After step 2, put your own values in the two buttons marked `# yours`: your backup's settings word, and the same word with bits 13..11 one step lower (110 to 101 is the same as subtracting 0x0800).

```yaml
switch:
  - platform: template
    id: chip_write_armed
    name: Allow sensor chip writes
    icon: mdi:lock-open-alert
    optimistic: true
    restore_mode: ALWAYS_OFF
    entity_category: config
    on_turn_on:
      - delay: 60s
      - switch.turn_off: chip_write_armed

text_sensor:
  - platform: template
    id: chip_backup
    name: Sensor chip backup
    icon: mdi:chip
    entity_category: diagnostic
    update_interval: never
  - platform: template
    id: chip_config
    name: Sensor chip settings word
    icon: mdi:chip
    entity_category: diagnostic
    update_interval: never

button:
  - platform: template
    name: Back up sensor chip
    icon: mdi:content-save-outline
    entity_category: diagnostic
    on_press:
      - lambda: |-
          auto pec = [](const uint8_t *d, int n) {
            uint8_t c = 0;
            for (int i = 0; i < n; i++) {
              c ^= d[i];
              for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t) ((c << 1) ^ 0x07) : (uint8_t) (c << 1);
            }
            return c;
          };
          i2c::I2CDevice dev;
          dev.set_i2c_bus(id(bus_grove));
          dev.set_i2c_address(0x5A);
          std::string dump;
          int bad = 0;
          uint16_t cfg = 0;
          bool cfg_ok = false;
          for (uint8_t a = 0x20; a <= 0x3F; a++) {
            uint8_t buf[6] = {0x5A << 1, a, (0x5A << 1) | 1, 0, 0, 0};
            bool ok = false;
            for (int tries = 0; tries < 3 && !ok; tries++) {
              ok = dev.read_register(a, buf + 3, 3) == i2c::ERROR_OK && pec(buf, 5) == buf[5];
              if (!ok) delay(5);
            }
            const uint16_t w = (uint16_t) buf[3] | ((uint16_t) buf[4] << 8);
            char s[8];
            if (ok) snprintf(s, sizeof(s), "%04X", w);
            else { snprintf(s, sizeof(s), "ERR!"); bad++; }
            if (!dump.empty()) dump += " ";
            dump += s;
            ESP_LOGI("chip_backup", "EEPROM 0x%02X = %s", a, s);
            if (a == 0x25 && ok) { cfg = w; cfg_ok = true; }
          }
          id(chip_backup).publish_state(dump);
          if (!cfg_ok) { id(chip_config).publish_state("Read failed"); return; }
          static const char *const gains[] = {"1", "3", "6", "12.5", "25", "50", "100", "100"};
          char s[64];
          snprintf(s, sizeof(s), "0x%04X, gain %s (code %d), %d bad reads", cfg, gains[(cfg >> 11) & 7], (cfg >> 11) & 7, bad);
          id(chip_config).publish_state(s);
  - platform: template
    name: Lower sensor gain
    icon: mdi:chip
    entity_category: config
    on_press:
      - script.execute:
          id: chip_write_config
          expect_from: 0xB7F5   # yours: the settings word from your backup
          value: 0xAFF5         # yours: the same word with the gain one step lower
  - platform: template
    name: Restore sensor gain
    icon: mdi:backup-restore
    entity_category: config
    on_press:
      - script.execute:
          id: chip_write_config
          expect_from: -1
          value: 0xB7F5         # yours: the settings word from your backup

script:
  - id: chip_write_config
    mode: single
    parameters:
      expect_from: int
      value: int
    then:
      - lambda: |-
          auto pec = [](const uint8_t *d, int n) {
            uint8_t c = 0;
            for (int i = 0; i < n; i++) {
              c ^= d[i];
              for (int b = 0; b < 8; b++) c = (c & 0x80) ? (uint8_t) ((c << 1) ^ 0x07) : (uint8_t) (c << 1);
            }
            return c;
          };
          auto report = [&](const char *msg) {
            ESP_LOGW("chip_write", "%s", msg);
            id(chip_config).publish_state(msg);
          };
          if (!id(chip_write_armed).state) { report("Not written: turn on Allow sensor chip writes first"); return; }
          id(chip_write_armed).turn_off();
          i2c::I2CDevice dev;
          dev.set_i2c_bus(id(bus_grove));
          dev.set_i2c_address(0x5A);
          const uint8_t reg = 0x25;
          auto read_word = [&](uint16_t &w) {
            for (int tries = 0; tries < 3; tries++) {
              uint8_t buf[6] = {0x5A << 1, reg, (0x5A << 1) | 1, 0, 0, 0};
              if (dev.read_register(reg, buf + 3, 3) == i2c::ERROR_OK && pec(buf, 5) == buf[5]) {
                w = (uint16_t) buf[3] | ((uint16_t) buf[4] << 8);
                return true;
              }
              delay(5);
            }
            return false;
          };
          auto write_word = [&](uint16_t w) {
            uint8_t buf[5] = {0x5A << 1, reg, (uint8_t) (w & 0xFF), (uint8_t) (w >> 8), 0};
            buf[4] = pec(buf, 4);
            return dev.write_register(reg, buf + 2, 3) == i2c::ERROR_OK;
          };
          char s[96];
          uint16_t now_w = 0;
          if (!read_word(now_w)) { report("Not written: could not read the settings word"); return; }
          const uint16_t target = (uint16_t) value;
          if (now_w == target) { snprintf(s, sizeof(s), "Already 0x%04X, nothing written", now_w); report(s); return; }
          if (expect_from >= 0 && now_w != (uint16_t) expect_from) {
            snprintf(s, sizeof(s), "Not written: chip reads 0x%04X, expected 0x%04X", now_w, expect_from);
            report(s);
            return;
          }
          if (expect_from >= 0 && ((now_w ^ target) & ~0x3800) != 0) { report("Not written: new value changes more than the gain bits"); return; }
          if (!write_word(0x0000)) { report("Erase failed. Press Back up sensor chip to check"); return; }
          delay(10);
          uint16_t check = 0xFFFF;
          if (!read_word(check) || check != 0x0000) { report("Erase not confirmed. Use Restore sensor gain"); return; }
          if (!write_word(target)) { report("Write failed after erase. Use Restore sensor gain"); return; }
          delay(10);
          check = 0;
          if (!read_word(check) || check != target) { report("Write not confirmed. Use Restore sensor gain"); return; }
          static const char *const gains[] = {"1", "3", "6", "12.5", "25", "50", "100", "100"};
          snprintf(s, sizeof(s), "Written 0x%04X, gain %s. Power cycle to apply", check, gains[(check >> 11) & 7]);
          report(s);
```

Install it. Your readings don't change, because nothing is written yet.

## 2. Back up the chip

1. Press **Back up sensor chip** in Home Assistant.
2. Check **Sensor chip settings word** says gain 100 and 0 bad reads. A DCI should show gain 100. If it shows anything else, or any read failed, stop here.
3. Copy the whole **Sensor chip backup** line somewhere safe, off the device. The sixth word is the settings word.
4. Put your values in the two buttons marked `# yours` and install again.

## 3. Write the new gain

1. Keep the board on USB power, so it can't lose power mid-write.
2. Turn on **Allow sensor chip writes**, then press **Lower sensor gain** within a minute.
3. **Sensor chip settings word** should say "Written … gain 50. Power cycle to apply". Any other message means nothing was written, or says what to do next.
4. Switch the board fully off and on. On the StickC Plus, hold the power button for 6 seconds, then press it again. On an Atom, unplug it.
5. Press **Back up sensor chip** again and check the settings word kept its new value and every other word matches your backup.

## 4. Recalibrate

At room temperature the reading barely changes, because the object and the sensor are at nearly the same temperature. When hot it reads far lower, about 180 °C on a 250 °C banger, because the chip now sees half the signal and doesn't correct for it.

Emissivity uses the same maths, so it can undo that in DabWrong's firmware, with nothing written to the chip:

1. Set **Emissivity** to about 0.53 (half the signal, times the quartz's own emissivity), **Temperature gain** to 1.000 and **Temperature offset** to 0.
2. Run the two-point calibration on the dashboard's Calibrate page against your IR gun or e-rig: room temperature, then about 200 °C and 260 °C. Let each point hold steady for a minute before you capture it.
3. Apply the suggested gain and offset.
4. Heat past 300 °C. The reading should keep climbing instead of sticking at about 280 °C.

## Going back

1. Turn on **Allow sensor chip writes** and press **Restore sensor gain**.
2. Power cycle the board, then press **Back up sensor chip** to check the settings word is your old value.
3. Set **Emissivity** back to 0.95 and recalibrate.

Once you're happy with the result, you can remove the chip tool from your config. Keep your backup line.

## Sources

- [Melexis MLX90614 datasheet](https://media.melexis.com/-/media/files/documents/datasheets/mlx90614-datasheet-melexis.pdf): EEPROM table, Config Register 1, the EEPROM write sequence and the note on medical versions' higher gain.
- [Melexis app note on changing emissivity](https://media.melexis.com/-/media/files/documents/application-notes/mlx90614-changing-emissivity-unlocking-key-application-note-melexis.pdf): DCI chips are gradient-compensated (xCx) parts.
