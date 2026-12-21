# Changelog

## Unreleased

## 0.4.0 (2026-12-21)

Adds the M5StickC Plus. The install page gets an Install on StickC Plus button, and a StickC installed from it is offered updates in Home Assistant from this release on.

Tried on real hardware: the StickC Plus build in this release runs on a StickC Plus 1.1 with a GY-906-DCI 5° sensor, flashed over USB and then updated over Wi-Fi. An Atom Matrix with the same sensor ran an earlier build from this release, before the profile, edit and countdown changes; those compile in the build check but haven't run on a Matrix yet. The AtomS3 build passes the build check. The install page's StickC button hasn't been tried yet, and neither the shell nor the StickC stand has been printed.

- StickC stand: a 3D-printed desk stand for the M5StickC Plus build (hardware/housing/stickc-stand/) that holds the sensor at a fixed height and a 12° lean under the banger, so a calibration stays valid between sessions. The StickC leans back in a cradle at the front with its screen, buttons and ports clear, the sensor board is clamped in a tower by a cap with a drip hood, and the Grove cable runs in a channel in the base. A printed aim gauge on the hood marks where the bottom of the banger goes, 60 mm along the beam. Parametric OpenSCAD with a fit check (tools/housing/export_stickc_stand.sh) that also runs in the housing check. Set for a banger 130 mm above the desk (lens 71 mm up). Not yet printed.
- Build guide: new section on swapping the GY-906 board's DCI chip for an MLX90614ESF-BCI, which reads up to 380 °C. The DCI is a medical version that stops climbing near 280 °C. The parts list and sensor check now point to it, and the upgrade is on the roadmap as a planned change.
- Fixed: tapping and double-tapping while editing a profile on the device did nothing (on every board). A tap now adds 5 °C and a double tap takes 5 °C off, as the screen says. Any hold of a second or more now finishes editing, including a 3 or 4 second hold.
- Countdown after the heat soak: while the banger cools toward the ready window, the AtomS3 and StickC Plus screens show "Ready in 20 s", and a new Ready in sensor gives the same in Home Assistant. With Alert when on Cooling down, passing up through the window on the way to the heat soak now shows Heating (blue) rather than Ready, on the grid and the screens.
- Sensor limit: when the sensor's reading sticks at the top of its range (about 280 °C on a GY-906-DCI board), the screens show the temperature with a + and a new Reading at sensor limit sensor turns on. The docs now recommend the GY-906-BCI, which reads up to 380 °C.
- Profile in Home Assistant: a new select that always shows the profile picked on the device; choosing one there picks it on the device. The Target temperature always matches the picked profile, including after a restart and when you edit that profile's temperature.
- StickC Plus screen: a glass that fills with green from the bottom as it heats and is full at the target; hotter than that the full glass turns orange, then red, and it drains again as it cools below the target. It flashes white and black when ready. The top line says only Heating or Cooling, and nothing when it's idle or steady.
- StickC Plus: help for calibrating. Reading steady turns on once the surface reading has held within 3 °C for 30 seconds, and the screen says "Steady", so points aren't taken while it's still climbing. A new Sensor head warming rate sensor shows how fast the MLX90614 itself is warming, as a diagnostic.
- Sensor limit: a raw reading now has to be above 270 °C and flat-line for 2 seconds (no change at all) before it counts as the sensor's limit, so a steady real reading, like a 290 °C hold on a sensor with lowered gain, isn't mistaken for it. The chip's converter flat-lines near 280 °C raw at any gain.
- StickC Plus: a simpler screen. The whole background fades with the temperature, under the state, the big temperature and one line for the target or the countdown. The band and gauge are gone, and the writing switches between white and black to stay readable.
- Profiles: a single click picks the next profile and makes it the target at once; there's no double click to start it any more (outside edit mode a double click counts as two clicks). The device always watches for the target, so the ready alert works as before.
- Two-point calibration: a new Temperature gain setting (default 1.000, so nothing changes until you calibrate) works with Temperature offset: Surface temperature = Reading before calibration × gain + offset. A new diagnostic Reading before calibration sensor gives the emissivity-corrected value to fit against.
- StickC Plus: hold button B for one to five seconds, or press Flip screen in Home Assistant, to turn the screen 180°; it's kept after a restart. A short press of B still mutes, and a press that wakes the screen does nothing else.
- StickC Plus: brighter screen (100% is now 3.2 V, the top of M5Stack's range, and new installs start at 100%), a Screen timeout setting (dark after 2 minutes with nothing happening, woken by any button or heat), a Power off button in Home Assistant, and "Hold to finish" on the edit screen. Its power chip setup now lives in its YAML, so it needs no extra C++ file.
- M5StickC Plus support: firmware/dabwrong-stickc-plus.yaml runs DabWrong on an M5StickC Plus (v1 or v1.1), with the state, live temperature, target and gauge on its 1.14" screen, the ready and dunk alerts on its built-in buzzer, button A for profiles, button B to mute, and three new entities for this board: Battery, Battery voltage and Charging. Releases build it too, and the install page has its own StickC Plus button with its own manifest (manifest-stickc-plus.json), since the StickC has the same chip as the Atom Matrix. The sensor gets an id (`mlx_sensor`) so a board with two I2C buses can point it at the Grove port. Not yet flashed to a real StickC.

- Button profiles: click the button on the device to pick a Low, Medium or High profile (230, 260 and 300 °C to start with, each a setting in Home Assistant), shown on the grid as its temperature scrolling across then 1, 2 or 3 dots or by name on the AtomS3 screen, and double-click to start it, which sets the Target temperature. A click during an alert still just silences it, and holding still toggles the buzzer. Starting one fires an `esphome.dab_profile` event. Three new settings: Low profile, Medium profile and High profile. Each profile has its own colour (green, orange, red), and holding the button edits the profile on show in 5 °C steps (tap up, double-tap down).
- Changed: holding the button for about 5 seconds, not 1, now turns the buzzer on or off, because a shorter hold edits a profile.
- Fixed a crash on every boot of the Atom Matrix, which left it in safe mode: on Wi-Fi, but never connecting to Home Assistant. The saved LED brightness was applied before the LED grid was set up. The AtomS3 firmware now waits for its backlight in the same way.
- Contributing guide (CONTRIBUTING.md) covering local firmware and housing checks, pull request expectations, safety and naming, plus issue forms for bug reports, build reports and feature requests, and a pull request template.
- Alerts blueprint for Home Assistant (homeassistant/blueprints/automation/dabwrong/dabwrong_alerts.yaml), added with one import button in docs/home-assistant.md: pick your DabWrong, then phones, other notify actions, speakers and any extra actions, set the messages, and choose whether demo mode alerts. Only the chosen DabWrong's events count. The plain YAML automation stays as an option.

## 0.3.0 (2026-12-14)

Not yet tried on real hardware. Every board config compiles in the build check, but nothing has been flashed to an Atom Matrix or AtomS3 with a sensor fitted, and the housing hasn't been printed.

- Demo mode: a switch in Home Assistant that plays a simulated heat-up, hold and cool-down through the same logic as the sensor, so the grid, alerts, dunk alarm and dashboard can be tried before the sensor is fitted. Off by default and after every restart, works with no sensor, and marked as demo on the grid, the AtomS3 screen, the dashboard and the ready and dunk events (`demo` in the event data).
- AtomS3 support: firmware/dabwrong-atoms3.yaml runs DabWrong on an AtomS3, with the live temperature, state, target and a gauge on its screen in place of the LED grid. Same device name and entities, so the dashboard and automation work with either board.
- Firmware updates in Home Assistant: devices installed from the browser installer check the latest GitHub release every 6 hours and Home Assistant offers it as a Firmware update with an Install button. Each release now also builds the AtomS3 (firmware/dabwrong-atoms3-web.yaml), and the install page's manifest carries both boards with the OTA file and its MD5. Builds from your own dabwrong.yaml or dabwrong-atoms3.yaml don't check for updates. A device on 0.2.0 doesn't have the update check yet, so install 0.3.0 from the install page once (say no to erasing to keep Wi-Fi and settings).
- Session log in Home Assistant: a package (homeassistant/packages/dabwrong_sessions.yaml) that records each session's start, time to ready, peak temperature, time in the ready window and length from the entities the firmware already has. The dashboard has a new Sessions section with the last session, the ten most recent and a 30-day trend. Demo mode runs aren't logged, and turning Demo mode on during a real session ends and logs that session first.
- Guided calibration in Home Assistant: a package (homeassistant/packages/dabwrong_calibration.yaml) that captures up to three points against an IR gun or thermocouple, works out the offset and, when the points call for it, a new emissivity, and applies them only when you press Apply. The dashboard's Calibration section now walks you through it.
- Build guide rewritten in nine steps, from the parts list to the first reading and then into the shell and under the rig, for both boards, with a new wiring diagram (docs/images/wiring.svg). hardware/wiring.md gains an AtomS3 column.
- Housing print files: tools/housing/export.sh renders the shell, lid and hood STLs from the source, tools/housing/check_stl.py checks them, and a housing check runs on every housing change. The shell is now one manifold body (no visible change). New print guide in docs/print-guide.md. Measure the sensor tube height before printing.
- The build check compiles all four firmware configs and tests the update manifest.

## 0.2.0 (2026-12-14)

- Browser installer: flash DabWrong onto an Atom Matrix from Chrome or Edge with no ESPHome setup. A shared build (firmware/dabwrong-web.yaml, no secrets, Wi-Fi over USB or a DabWrong hotspot) is built for each GitHub release and published to an install page on GitHub Pages. The build check now compiles both configs.
- README rebuilt as a product page: hero renders for light and dark mode, the device under a rig, every LED state, colourways, an exploded view, phone alert and dashboard mockups, a how it works diagram, specs and a social preview image. Renders are made from the real housing source by the scripts in tools/mockups/.
- Housing redrawn as one compact shell (52 x 28.4 x 31.6 mm): the Atom Matrix presses into the top and the sensor is enclosed beside it, with a push-in lid and a plug-in drip hood. The first desk-base draft moved to hardware/housing/old-desk-base/. Not yet printed.
- First draft of the 3D-printed housing in hardware/housing/: parametric OpenSCAD model, STL files for the base, sensor pod, pod cap and drip hood, renders, and print and material notes. Not yet printed.
- Brand: tick grid logo, colours taken from the LED states, type, voice and taglines in `brand/`. Logo added to the README.
- Home Assistant dashboard (homeassistant/dashboard.yaml) with a preview image, built-in cards only.
- Firmware build check with a README badge.
- Fixed the example card in docs/home-assistant.md: the state entity is sensor.dabwrong_state.

## 0.1 (2026-12-14)

- First version, named DabWrong.
- ESPHome firmware for the M5Stack Atom Matrix with an MLX90614-DCI 5° sensor on the Grove port.
- Ready alert on the LED grid, optional buzzer, and a Home Assistant event.
- Optional dunk alarm when the banger cools to cleaning temperature.
- Emissivity (default 0.95) and offset calibration from Home Assistant; raw reading as a diagnostic.
- Sensor head over-temperature warning.
- Build, Home Assistant, placement and calibration, usage, troubleshooting and safety docs.
