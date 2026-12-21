# Roadmap

| Version | Goal | Status |
| --- | --- | --- |
| 0.1 | Firmware, docs and Home Assistant setup for the Atom Matrix | done (untested on hardware) |
| 0.2 | First build: flash, wire, confirm readings | waiting on the sensor |
| 0.3 | Placement and calibration against a reference thermometer | next |
| 0.4 | Clip-on sensor pod and arm mount, 3D printed | compact shell modelled (sensor enclosed beside the Matrix, no arm yet), not printed |
| 0.5 | Desk base for the Matrix, cable routing | compact shell modelled, not printed |
| 0.6 | Optional battery for a cordless unit | idea |
| 1.0 | Repeatable build: print files, tested defaults, full guide | goal |

## Later ideas

- Support the AtomS3 (screen with the temperature as a number).
- Per-banger calibration profiles, chosen from Home Assistant.
- Cool-down curves in Home Assistant. (Session history is done: see the session log in docs/home-assistant.md.)
- A small aiming LED like competitor devices have.
- StickC Plus: turn the screen the right way up by itself from the built-in motion sensor (MPU6886, accelerometer only, gyro off), as well as the button B flip.

## Open questions

- How much does vapour and reclaim on the lens shift readings over a session?
- Is a fixed tilt enough, or does the hood need a removable shield?
- Does opaque quartz need its own emissivity default?
