# Changelog

## Unreleased

- Firmware updates in Home Assistant: devices installed from the browser installer check the latest GitHub release every 6 hours and Home Assistant offers it as a Firmware update with an Install button. Each release now also builds the AtomS3 (firmware/dabwrong-atoms3-web.yaml), and the install page's manifest carries both boards with the OTA file and its MD5. Builds from your own dabwrong.yaml or dabwrong-atoms3.yaml don't check for updates. The build check now compiles the AtomS3 shared build too and tests the update manifest.
- Demo mode: a switch in Home Assistant that plays a simulated heat-up, hold and cool-down through the same logic as the sensor, so the grid, alerts, dunk alarm and dashboard can be tried before the sensor is fitted. Off by default and after every restart, works with no sensor, and marked as demo on the grid, the AtomS3 screen, the dashboard and the ready and dunk events (`demo` in the event data).
- Guided calibration in Home Assistant: a package (homeassistant/packages/dabwrong_calibration.yaml) that captures up to three points against an IR gun or thermocouple, works out the offset and, when the points call for it, a new emissivity, and applies them only when you press Apply. The dashboard's Calibration section now walks you through it.
- Browser installer: flash DabWrong onto an Atom Matrix from Chrome or Edge with no ESPHome setup. A shared build (firmware/dabwrong-web.yaml, no secrets, Wi-Fi over USB or a DabWrong hotspot) is built for each GitHub release and published to an install page on GitHub Pages. The build check now compiles both configs.
- README rebuilt as a product page: hero renders for light and dark mode, the device under a rig, every LED state, colourways, an exploded view, phone alert and dashboard mockups, a how it works diagram, specs and a social preview image. Renders are made from the real housing source by the scripts in tools/mockups/.
- Housing redrawn as one compact shell (52 x 28.4 x 31.6 mm): the Atom Matrix presses into the top and the sensor is enclosed beside it, with a push-in lid and a plug-in drip hood. The first desk-base draft moved to hardware/housing/old-desk-base/. Not yet printed.
- First draft of the 3D-printed housing in hardware/housing/: parametric OpenSCAD model, STL files for the base, sensor pod, pod cap and drip hood, renders, and print and material notes. Not yet printed.
- Brand: tick grid logo, colours taken from the LED states, type, voice and taglines in `brand/`. Logo added to the README.
- Home Assistant dashboard (homeassistant/dashboard.yaml) with a preview image, built-in cards only.
- Fixed the example card in docs/home-assistant.md: the state entity is sensor.dabwrong_state.
- Session log in Home Assistant: a package (homeassistant/packages/dabwrong_sessions.yaml) that records each session's start, time to ready, peak temperature, time in the ready window and length from the entities the firmware already has. The dashboard has a new Sessions section with the last session, the ten most recent and a 30-day trend.
- Session log skips Demo mode: simulated runs are no longer logged as sessions, and turning Demo mode on during a real session ends and logs that session first.
- Alerts blueprint for Home Assistant (homeassistant/blueprints/automation/dabwrong/dabwrong_alerts.yaml), added with one import button in docs/home-assistant.md: pick your DabWrong, then phones, other notify actions, speakers and any extra actions, set the messages, and choose whether demo mode alerts. Only the chosen DabWrong's events count. The plain YAML automation stays as an option.

## 0.1 (2026-12-14)

- First version, named DabWrong.
- ESPHome firmware for the M5Stack Atom Matrix with an MLX90614-DCI 5° sensor on the Grove port.
- Ready alert on the LED grid, optional buzzer, and a Home Assistant event.
- Optional dunk alarm when the banger cools to cleaning temperature.
- Emissivity (default 0.95) and offset calibration from Home Assistant; raw reading as a diagnostic.
- Sensor head over-temperature warning.
- Build, Home Assistant, placement and calibration, usage, troubleshooting and safety docs.
