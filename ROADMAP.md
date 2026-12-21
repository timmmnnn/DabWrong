# Roadmap

These are build milestones, not release numbers. What each release contains is in [CHANGELOG.md](CHANGELOG.md).

| Milestone | Goal | Status |
| --- | --- | --- |
| 0.1 | Firmware, docs and Home Assistant setup for the Atom Matrix | done |
| 0.2 | First build: flash, wire, confirm readings | done on 21 December 2026: an Atom Matrix and then an M5StickC Plus 1.1, each with a GY-906-DCI 5° sensor, read a real banger |
| 0.3 | Placement and calibration against a reference thermometer | started: one two-point calibration on the StickC Plus, against an electronic rig's set temperatures, came within about 3 °C. How far readings drift over a session isn't known yet |
| 0.4 | Clip-on sensor pod and arm mount, 3D printed | modelled, not printed: the compact Atom Matrix shell, and the StickC stand that holds the sensor at a fixed height and lean |
| 0.5 | Desk base, cable routing | modelled, not printed: the StickC stand is a desk base with a cable channel |
| 0.6 | Optional battery for a cordless unit | the StickC Plus has one built in, and its battery use was measured (about 1.2 hours with the screen on, about 3.5 hours with it off and the savings on). A battery for the Atom boards is still an idea |
| 1.0 | Repeatable build: print files, tested defaults, full guide | goal |

## Done on 21 December 2026

The hardware notes say what has actually been tried. Anything else passes the build check only.

- **M5StickC Plus firmware** ([#20](https://github.com/timmmnnn/DabWrong/pull/20), [#22](https://github.com/timmmnnn/DabWrong/pull/22), [#26](https://github.com/timmmnnn/DabWrong/pull/26)): screen, built-in buzzer, battery, profiles on button A, a cooling countdown after a heat soak and a sensor-limit warning. Running on a StickC Plus 1.1 with the sensor fitted.
- **Edit-mode taps fixed on every board** ([#22](https://github.com/timmmnnn/DabWrong/pull/22)): a tap adds 5 °C and a double tap takes 5 °C off. Tried on the StickC Plus.
- **Two-point calibration** ([#25](https://github.com/timmmnnn/DabWrong/pull/25), [#26](https://github.com/timmmnnn/DabWrong/pull/26)): a Temperature gain setting beside the offset, and a Home Assistant helper that fits both from a cold point and hot points. Done once on the StickC Plus.
- **Reading past 280 °C** ([#23](https://github.com/timmmnnn/DabWrong/pull/23), [#27](https://github.com/timmmnnn/DabWrong/pull/27)): a guide to lowering a GY-906-DCI's gain, done on the StickC Plus's sensor, which then read 318 °C after calibration. The build guide also has a section on swapping in a BCI chip, which hasn't been done yet.
- **Dashboard for every board** ([#25](https://github.com/timmmnnn/DabWrong/pull/25)): one dashboard for the Atom Matrix, AtomS3 and StickC Plus, in the order you use it, with its own Calibrate page. Not tried with an AtomS3.
- **StickC stand** ([#28](https://github.com/timmmnnn/DabWrong/pull/28)): a printed desk stand that keeps the sensor's aim, so a calibration stays valid between sessions. Not printed yet.
- **Atom Matrix catch-up** ([#30](https://github.com/timmmnnn/DabWrong/pull/30)): Reading steady and Sensor head warming rate on every board. Flashed to the Matrix with no sensor fitted, since the one sensor is in the StickC Plus.
- **StickC Plus on the README** ([#32](https://github.com/timmmnnn/DabWrong/pull/32)): its own section, with a stand render and its screens.
- **Release 0.4.0 notes and install docs** ([#31](https://github.com/timmmnnn/DabWrong/pull/31)): merged. The release itself isn't published yet.
- **StickC Plus battery savings** ([#33](https://github.com/timmmnnn/DabWrong/pull/33)): slower CPU and readings while the screen is off, panel sleep, dimming and power off when idle, with the current measured on a StickC Plus 1.1 (see [docs/stickc-battery.md](docs/stickc-battery.md)).
- **Hold at target** ([#33](https://github.com/timmmnnn/DabWrong/pull/33)): the reading has to stay in the ready window for a set time (3 seconds to start) before it counts as Ready. On the StickC Plus. The Matrix and AtomS3 builds have it but haven't been flashed with it.
- **Green-to-red glass** ([#33](https://github.com/timmmnnn/DabWrong/pull/33)): the StickC Plus glass fades from green at the bottom to red at the top.
- **StickC Plus screen layouts** ([#34](https://github.com/timmmnnn/DabWrong/pull/34)): the power button cycles five layouts (Glass, Glass minimal, Ring, Ring minimal and Graph), which can also be picked from Home Assistant. On the StickC Plus.
- **Heat soak coach** ([#41](https://github.com/timmmnnn/DabWrong/pull/41)): torch past the target and the device says when it has soaked long enough to stop the torch, with STOP TORCH on the screen, a purple flash on the Matrix and a Home Assistant event. Installed on the StickC Plus, not yet seen on a real heat-up.
- **Cooling-curve countdown** ([#42](https://github.com/timmmnnn/DabWrong/pull/42)): the Ready in countdown fits the banger's cooling curve and learns its cooling time from each session. Installed on the StickC Plus, not yet seen on a real heat-up.
- **Sensor lock-up recovery** ([#43](https://github.com/timmmnnn/DabWrong/pull/43)): when the sensor stops answering, the device resets it by itself, the StickC Plus also cuts its power, and Home Assistant hears if it stays silent. Installed on the StickC Plus and reset by hand three times; not yet seen on a real lock-up.
- **AtomS3 catch-up** ([#40](https://github.com/timmmnnn/DabWrong/pull/40)): the Glass and Ring layouts, the first-click profile peek and a font fix, with the heat soak coach on every layout. Passes the build check; not installed on an AtomS3.
- **Sounds** ([#44](https://github.com/timmmnnn/DabWrong/pull/44)): one beep per profile that rises in pitch, short sounds for heating, stop the torch, ready, cooled, dunk and a silent sensor, Buzzer volume and Try a sound. Installed on the StickC Plus.
- **Hold at target on the dashboard** ([#35](https://github.com/timmmnnn/DabWrong/pull/35)): a tile for the setting and a Battery saving group for the StickC Plus. The Matrix was flashed with Hold at target.
- **Phone alerts with the profile** ([#36](https://github.com/timmmnnn/DabWrong/pull/36)): the ready alert names the profile and target, with an optional mute switch. Tried: it reached a phone.
- **Weekly session summary** ([#38](https://github.com/timmmnnn/DabWrong/pull/38)): for the last 7 days, the average peak, the average time to ready and how many sessions reached ready, on the dashboard.

## Planned

- **Higher-range sensor: the MLX90614ESF-BCI.** It reads up to 380 °C with the same 5° view and wiring, so it needs no gain change. Chosen, not bought yet. Until it's fitted, the DCI with lowered gain covers readings past 280 °C.
- **StickC Plus auto-flip.** Turn the screen the right way up by itself from the built-in motion sensor (MPU6886, accelerometer only, gyro off), as well as the button B flip.

## Next

Work that's open now. None of it counts as done until it's merged and tried.

- **StickC Plus updates from releases.** Move a StickC Plus built in the ESPHome builder onto firmware updates from GitHub releases in Home Assistant.

## Ideas

Ideas to explore, not promises.

- **Rate your dabs.** Rate a session after it ends, and over time learn the temperature you like best.
- **Spoken ready alert** on home speakers through Home Assistant.
- **Per-banger calibration profiles**, chosen from Home Assistant.
- **A small aiming LED** like competitor devices have.

Done from the old ideas list: AtomS3 support with a temperature screen (0.3.0, not tried on hardware), the session log in Home Assistant, the learned cooling-curve countdown and the heat soak coach.

## Open questions

- How much does vapour and reclaim on the lens shift readings over a session?
- Is a fixed tilt enough, or does the hood need a removable shield?
- Does opaque quartz need its own emissivity default?
