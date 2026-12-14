<p>
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="brand/logo/dabwrong-logo-white.svg">
    <img src="brand/logo/dabwrong-logo.svg" alt="DabWrong" width="360">
  </picture>
</p>

# DabWrong

[![Firmware build](https://github.com/timmmnnn/DabWrong/actions/workflows/firmware.yml/badge.svg)](https://github.com/timmmnnn/DabWrong/actions/workflows/firmware.yml)

A low-cost, DIY infrared thermometer that sits under the banger of a glass rig and tells you, without touching anything, when the banger has cooled to the temperature you want. It does the same core job as commercial IR dab thermometers (competitor devices), built from off-the-shelf parts and running on ESPHome, with every setting in Home Assistant.

**Status:** v0.1, design stage. Firmware written and checked with ESPHome 2026.11.3; first hardware build and calibration next. See [ROADMAP.md](ROADMAP.md).

## At a glance

- **On the desk:** an M5Stack Atom Matrix (24 mm cube, 5x5 LED grid, one button) shows the state: blue bar while heating, red to amber while too hot, a green flash when ready.
- **Under the banger:** a narrow 5° MLX90614 sensor on a short arm reads the banger floor from 5 to 7 cm away.
- **In Home Assistant:** target temperature, alert behaviour, calibration and the dunk alarm are set from your phone or dashboard. The device keeps them when it's away from Wi-Fi.
- **Alerts:** the LED grid, an optional buzzer, and Home Assistant events for phone or speaker announcements.
- **Cost:** about US$24 in new parts if you already own an Atom Matrix and a Grove cable.

## Why it exists

Getting a banger to the right temperature by timer or by eye is unreliable: cool-down time changes with banger thickness, torch output, room temperature and how clean the quartz is. Dedicated IR dab thermometers fix that, but they cost well over US$100, and the cheaper rivals mostly lack alerts. DabWrong builds the same core function for a fraction of the price, using hardware many Home Assistant users already own.

**Goals:** low cost, accurate to a few degrees after a one-off calibration, small and portable, works offline, fully DIY and open.

**Not in scope:** it is not a safety device, it doesn't control the heat source, and Home Assistant is its only app.

## How it works

1. **Measure:** the MLX90614 reads infrared from a spot about 1 cm across on the banger floor, four times a second, plus its own body temperature.
2. **Correct:** the firmware applies the emissivity for quartz (0.95 by default) and your calibration offset.
3. **Decide:** it sorts the reading into Idle, Below target, Ready or Too hot, with a small dead band so the state doesn't flicker.
4. **Alert:** when the banger cools into the ready window, the grid flashes green, the optional buzzer chimes, and an `esphome.dab_ready` event goes to Home Assistant. An optional dunk alarm fires as the banger cools to cleaning temperature.
5. **Report:** surface temperature, state and diagnostics go to Home Assistant once a second.

Quartz is transparent to visible light but stops passing infrared above about 5 µm. The sensor reads 5.5 to 14 µm, so it sees the quartz surface rather than through it.

## Repository layout

| Path | What's in it |
| --- | --- |
| [firmware/dabwrong.yaml](firmware/dabwrong.yaml) | the ESPHome config for the Atom Matrix |
| [firmware/secrets.example.yaml](firmware/secrets.example.yaml) | the secrets the config expects |
| [homeassistant/automations.yaml](homeassistant/automations.yaml) | phone alerts for the ready and dunk events |
| [homeassistant/dashboard.yaml](homeassistant/dashboard.yaml) | a ready-made DabWrong dashboard |
| [hardware/bill-of-materials.md](hardware/bill-of-materials.md) | parts and costs |
| [hardware/wiring.md](hardware/wiring.md) | sensor to Atom Matrix wiring |
| [hardware/housing/](hardware/housing/) | 3D-printed compact shell: OpenSCAD model, print files and renders (not yet printed) |
| [docs/build-guide.md](docs/build-guide.md) | prepare, wire, flash and add to Home Assistant |
| [docs/home-assistant.md](docs/home-assistant.md) | settings, readouts, alerts and dashboard |
| [docs/placement-and-calibration.md](docs/placement-and-calibration.md) | mounting under the banger and calibrating |
| [docs/usage.md](docs/usage.md) | everyday use, the LED grid, the button and care |
| [docs/troubleshooting.md](docs/troubleshooting.md) | common problems and fixes |
| [docs/safety.md](docs/safety.md) | safety notes |
| [ROADMAP.md](ROADMAP.md) | the path to a finished product |

## Specifications

| Item | Value |
| --- | --- |
| Sensor | Melexis MLX90614-DCI, 5° field of view, on a GY-906 board |
| Spot size | about 1 cm at 6 cm, 1.3 cm at 8 cm |
| Working distance | 5 to 7 cm below the banger floor |
| Target range | 90 to 370 °C |
| Readings | 4 per second on the device, 1 per second to Home Assistant |
| Expected accuracy | a few degrees after calibration |
| Controller | M5Stack Atom Matrix (ESP32, 5x5 RGB LEDs, one button) |
| Firmware | ESPHome |
| Power | 5 V over USB-C |

## Safety

DabWrong is a convenience alert, not a safety device. Never leave a lit torch or a hot banger unattended. See [docs/safety.md](docs/safety.md).

## Sources

- [Melexis FIR sensor selection guide](https://www.melexis.com/-/media/files/documents/selection-guides/fir-selection-guide-melexis.pdf)
- [M5Stack Atom Matrix docs](https://docs.m5stack.com/en/core/ATOM%20Matrix)
- [ESPHome mlx90614](https://esphome.io/components/sensor/mlx90614/) and [rtttl](https://esphome.io/components/rtttl/)

## Licence

MIT. See [LICENSE](LICENSE).

DabWrong is an independent hobby project and isn't affiliated with the makers of any competitor device.
