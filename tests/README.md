# Logic tests

These test the decisions DabWrong makes, on a computer, with no board, sensor, ESPHome or Home Assistant:

- **States:** Idle, Below target, Ready and Too hot, and where each one starts.
- **Ready alert:** heat-up past the window and cooling into it, for each "Alert when" setting.
- **Hysteresis:** a reading wobbling at the edge of the window gives one alert, not a stream of them.
- **Dunk alarm:** arms in the ready window, fires once below the dunk temperature, arms again next session.
- **Missing sensor:** a reading that isn't a number changes nothing.
- **Demo mode:** a full simulated cycle drives the same states, alerts and dunk alarm as a real session, at every target and window.
- **Button profiles:** single clicks cycle Low, Medium and High, a double click starts the one picked, its temperature scrolls across the grid in 3 × 5 digits, the grid then shows it as 1, 2 or 3 dots, and a click during an alert only silences it, each profile has its own colour, and edit mode steps by 5 °C inside the setting range and keeps showing the temperature.
- **Display:** the LED bar on the Atom Matrix, and the words and colours on the AtomS3 screen (Heating, Too cool, Almost, Cooling, Too hot).

The logic lives in [firmware/dabwrong_logic.h](../firmware/dabwrong_logic.h). The firmware's YAML calls it, so the tests run the same code that goes on the device.

## Run them

You need a C++ compiler (g++ or clang++):

```bash
tests/run.sh
```

It builds the tests twice (C++17 and C++20) with warnings as errors and memory checks on, runs them, and prints one line per test. The Firmware build check on GitHub runs it on every push and pull request.

## Two things the tests pin down as they are

Two tests are named `..._current_behaviour`. They record how the firmware behaves today, so a change to either shows up as a failing test rather than slipping through:

- If the sensor stops answering while Ready, the State stays Ready until a real reading arrives.
- If the dunk alarm temperature is above the bottom of the ready window, the dunk alarm fires on the way up too.
