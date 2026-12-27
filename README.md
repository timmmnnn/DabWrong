<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="brand/logo/dabwrong-logo-white.svg">
    <img src="brand/logo/dabwrong-logo.svg" alt="DabWrong" width="380">
  </picture>
</p>

<h3 align="center">Named wrong. Reads right.</h3>

<p align="center">
  A DIY infrared thermometer that sits under your banger and tells you when it's ready.<br>
  Runs on an M5Stack Atom Matrix, AtomS3 or M5StickC Plus.<br>
  About US$24 in new parts, ESPHome inside, every setting in Home Assistant.
</p>

<p align="center">
  <a href="https://github.com/timmmnnn/DabWrong/actions/workflows/firmware.yml"><img alt="Firmware build" src="https://github.com/timmmnnn/DabWrong/actions/workflows/firmware.yml/badge.svg"></a>
  <a href="https://github.com/timmmnnn/DabWrong/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/timmmnnn/DabWrong?style=flat-square&label=release&color=0A5AFF"></a>
  <a href="#pick-your-board"><img alt="Boards: Atom Matrix, AtomS3, M5StickC Plus" src="https://img.shields.io/badge/boards-Atom%20Matrix%20%7C%20AtomS3%20%7C%20StickC%20Plus-121317?style=flat-square"></a>
  <a href="firmware/dabwrong.yaml"><img alt="ESPHome 2026.11" src="https://img.shields.io/badge/ESPHome-2026.11-0A5AFF?style=flat-square&logo=esphome&logoColor=white"></a>
  <a href="docs/home-assistant.md"><img alt="Works with Home Assistant" src="https://img.shields.io/badge/Home%20Assistant-ready-0A5AFF?style=flat-square&logo=homeassistant&logoColor=white"></a>
  <a href="hardware/housing/"><img alt="3D-printed housing" src="https://img.shields.io/badge/housing-3D%20printed-121317?style=flat-square"></a>
  <a href="LICENSE"><img alt="MIT licence" src="https://img.shields.io/badge/licence-MIT-121317?style=flat-square"></a>
</p>

<p align="center">
  <a href="#pick-your-board"><b>Pick your board</b></a> ·
  <a href="#quick-start"><b>Quick start</b></a> ·
  <a href="docs/build-guide.md"><b>Build guide</b></a> ·
  <a href="hardware/housing/"><b>Print files</b></a> ·
  <a href="docs/home-assistant.md"><b>Home Assistant</b></a> ·
  <a href="ROADMAP.md"><b>Roadmap</b></a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/hero-dark.png">
    <img src="docs/images/hero-light.png" alt="Three DabWrong builds side by side. On the left, a small black box with a blue drip hood and an Atom Matrix in the top, its 5 by 5 grid lit green. In the middle, an orange M5StickC Plus leaning in a black stand with the sensor in a tower behind it, its screen reading 260 degrees. On the right, the same black box with a white AtomS3 in the top, its round gauge reading 260" width="100%">
  </picture>
</p>

<p align="center"><sub>Renders, not photos. The shell and the stand haven't been printed yet, and nobody has run the AtomS3 build on a real board. <a href="#pick-your-board">What's been tried so far</a></sub></p>

## What it is

Heat the banger, put the torch down and watch the lights or the screen. DabWrong reads the banger floor with a narrow infrared sensor from about 6 cm below, without touching anything. When the banger cools into your ready window, the Atom Matrix's grid flashes green, the AtomS3 or StickC Plus screen flashes white, and your phone gets a message.

It does the same core job as competitor devices for a fraction of the price, built from a US$24 sensor and a small M5Stack board that many Home Assistant users already own: an Atom Matrix, an AtomS3 or an M5StickC Plus.

<table>
  <tr>
    <td width="33%" valign="top"><b>Reads the floor, not the air</b><br>A 5° MLX90614 sensor sees a spot about 1 cm across from 6 cm away, through a hood that keeps drips off the lens.</td>
    <td width="33%" valign="top"><b>Reads at a glance</b><br>On the Atom Matrix, blue while it heats, red then amber while it cools, green when it's ready. On the AtomS3 and StickC Plus, a big temperature on a screen that fills up toward your target.</td>
    <td width="33%" valign="top"><b>Tells your phone</b><br>A Home Assistant event when it's ready, plus an optional dunk alarm when it's time to clean the banger.</td>
  </tr>
  <tr>
    <td valign="top"><b>Set it from your phone</b><br>Target temperature, ready window, alerts, brightness and calibration all live in Home Assistant. Or click the button to pick a Low, Medium or High profile, or Household for a plain reading of anything around the house.</td>
    <td valign="top"><b>Works offline</b><br>Settings are stored on the device, so it keeps working when Wi-Fi or Home Assistant is down.</td>
    <td valign="top"><b>Fully open</b><br>ESPHome firmware, parametric OpenSCAD print files, and an MIT licence.</td>
  </tr>
</table>

## Pick your board

<p align="center">
  <img src="docs/images/boards.png" alt="The three boards side by side. Atom Matrix: a 5 by 5 light grid, lit green. AtomS3: a small white square board with a 0.85 inch colour screen showing 260 degrees in a round gauge. M5StickC Plus: an orange stick with a 1.14 inch colour screen showing 260 degrees on a green-to-red glass" width="100%">
</p>

<p align="center"><sub>Renders. The boards are stand-ins built to M5Stack's sizes, and the screens are drawn from the display code.</sub></p>

All three run the same firmware underneath, use the same sensor and Grove cable, and work with the same Home Assistant dashboard and alerts.

| | Atom Matrix | [AtomS3](#prefer-a-screen-use-an-atoms3) | [M5StickC Plus](#got-an-m5stickc-plus) |
| --- | --- | --- | --- |
| **Shows** | 5 × 5 light grid | 0.85" screen | 1.14" screen |
| **Sound** | add a buzzer | add a buzzer | built in |
| **Power** | USB-C | USB-C | battery or USB-C |
| **Printed part** | [shell](hardware/housing/) | the same shell, fit not checked | [its own stand](hardware/housing/stickc-stand/) |
| **Rated to** | 60 °C | 40 °C | 40 °C |
| **Tried so far** | an earlier version read a real banger; 0.5.0 hasn't run on one | build check only, never run on a real one | 0.5.0's features run on a StickC Plus 1.1 and read a real banger |

Neither the shell nor the stand has been printed yet. The [install page](https://timmmnnn.github.io/DabWrong/) lets you choose your sensor and board and gives you the firmware that fits. Nobody has installed over USB from the new page yet.

## Under the rig

<p align="center">
  <img src="docs/images/under-the-rig.png" alt="A glass rig with a quartz banger. DabWrong sits on the desk below the banger, its drip hood angled up at the banger floor and its LED grid lit green" width="100%">
</p>

This is the Atom Matrix build. The box sits on the desk with its lens 5 to 7 cm below the banger floor. The sensor leans 12° to one side, so drips fall past the hood instead of into it. Find the spot once by moving the box while the banger is warm and leaving it where the reading peaks. [Placement and calibration](docs/placement-and-calibration.md) has the details.

## Twenty-five lights. One right temperature.

<p align="center">
  <img src="docs/images/led-states.png" alt="Six close-ups of the LED grid: a dim centre dot when idle, a blue bar while heating, a red bar when too hot, an amber bar when nearly there, all green when ready, and all cyan for the dunk alarm" width="100%">
</p>

This is how the Atom Matrix tells you. The AtomS3 and the StickC Plus use their [screens](#prefer-a-screen-use-an-atoms3) instead.

| Grid | Meaning |
| --- | --- |
| Dim centre dot | On and idle, below 60 °C |
| Blue bar filling up | Heating toward the ready window |
| Red bar emptying | Too hot, cooling down |
| Amber bar | Nearly there: within 15 °C of the window |
| Green, flashing then solid | Ready. Dab now. |
| Cyan, flashing | Dunk alarm: time to clean the banger |
| Top corners blinking purple | The sensor itself is getting hot. Move the box back a little. |
| Scrolling numbers, then 1, 2 or 3 dots | The profile you picked with the button and its temperature: green Low, orange Medium, red High. The dots flash when it starts. |

Click the face of the Atom Matrix to pick a Low, Medium or High profile (its temperature scrolls across, then 1, 2 or 3 dots), and it becomes your target straight away. A fourth click picks Household, a plain thermometer with no target or alerts (a white house, then the reading scrolls past). Hold it to edit the profile: tap for +5 °C, double-tap for -5 °C. A click during an alert stops the flash and the buzzer, and holding it for about 5 seconds turns the buzzer on or off. More in [everyday use](docs/usage.md).

## Prefer a screen? Use an AtomS3

<p align="center">
  <img src="docs/images/atoms3-screens.png" alt="Eight AtomS3 screens: Idle in grey, Heating in blue at 182 degrees, Cooling in red at 334, Almost in amber at 268, Ready flashing green at 252, Ready at 249 with a green band, the dunk alarm in cyan, and a purple Sensor hot warning" width="100%">
</p>

If you have an M5Stack AtomS3 (the one with the 0.85" screen), flash [firmware/dabwrong-atoms3.yaml](firmware/dabwrong-atoms3.yaml) instead. It has the StickC Plus's Glass and Ring layouts, picked with Screen layout in Home Assistant and kept after a restart. Glass fills up as it heats, fading from green through amber to red, and is full at your target. Ring is a gauge round the big temperature that fills the same way, with your target in the gap at the bottom. Glass minimal and Ring minimal show only the colours and the temperature. Classic, shown above, has the state in a coloured band across the top, your target and a gauge with the ready window marked in green; it says Heating or Too cool, Cooling or Too hot depending on which way the temperature is moving, and Almost when you're within 15 °C of the window.

<p align="center">
  <img src="docs/images/atoms3-layouts.png" alt="Eight AtomS3 screens: the Glass layout heating at 184 degrees and cooling at 274 with Ready in 15 s, the Ring layout at 231 with Steady, Glass minimal and Ring minimal at 231, the screen flashing white when ready, the first click showing the Medium profile with Press again to change, and the High profile picked" width="100%">
</p>

It's the same firmware underneath, with the same device name and entities, so the dashboard and automation work with any of the boards. On the AtomS3, LED alerts turns the screen on or off and LED brightness sets the screen brightness.

- **Wiring:** the same Grove cable. On the AtomS3, yellow is G2 (SDA) and white is G1 (SCL).
- **Flashing:** from the [install page](https://timmmnnn.github.io/DabWrong/), with AtomS3 as the board, or keep `dabwrong-atoms3.yaml` next to `dabwrong.yaml` and `dabwrong_logic.h`, since it builds on them, and run `esphome run firmware/dabwrong-atoms3.yaml`. In Home Assistant's ESPHome builder, put all three files in the esphome folder.
- **Button:** click the screen once to see the profile in use, and again while it's on show to pick the next one (it becomes the target). Hold it to edit a profile, click during an alert to stop the flash or the buzzer, or hold it for about 5 seconds to turn the buzzer on or off. An optional buzzer goes between G5 and GND.
- **Heat:** M5Stack rates the AtomS3 to 40 °C, lower than the Atom Matrix, so keep it well clear of the banger. It has the same 24 mm footprint as the Matrix, but nobody has test-fitted it in the printed shell yet.

## Got an M5StickC Plus?

<p align="center">
  <img src="docs/images/stickc-stand.png" alt="An orange M5StickC Plus leaning back in a black printed stand, its screen at 260 degrees with the glass full, green at the bottom fading through amber to red at the top. Beside it a square tower holds the sensor under a blue drip hood, aimed up at the floor of a quartz banger on a glass rig" width="100%">
</p>

<p align="center"><sub>Render of the StickC stand. The stand hasn't been printed yet, and the StickC, sensor and rig are stand-ins.</sub></p>

The M5StickC Plus (v1 or v1.1, the one with the AXP192 power chip) runs DabWrong from [firmware/dabwrong-stickc-plus.yaml](firmware/dabwrong-stickc-plus.yaml), and it brings three things the Atoms don't have: a bigger 1.14" screen, a buzzer built in, and a battery, so it works with no cable for a while.

<p align="center">
  <img src="docs/images/stickc-screens.png" alt="Eight StickC screens: idle at 24 degrees on black, heating at 184 with the glass two thirds full and fading from green at the bottom to amber, too hot at 318 all red, cooling at 274 with Ready in 25 s on a full glass from green to red, ready flashing white at 259, the Medium profile picked at 260 in orange, the dunk alarm in cyan, and a muted, steady reading at 247 on a nearly full green-to-red glass" width="100%">
</p>

<p align="center"><sub>Drawn from the display code in the firmware, with a target of 260 °C.</sub></p>

The screen fills like a glass as it heats and is full at the target. The liquid fades from green at the bottom through amber to red at the top, so it turns redder as it rises, goes all red if it's 60 °C or more over, and flashes white when it's ready. On top are Heating or Cooling while it's moving, the big temperature and one line for the target or the "Ready in" countdown, with the battery level and a Muted note along the bottom. The buzzer plays the ready and dunk alerts out of the box. Same device name and entities, so the dashboard and automation work as they are, plus Battery, Battery voltage and Charging for this board. To make the battery last longer, see [docs/stickc-battery.md](docs/stickc-battery.md).

<p align="center">
  <img src="docs/images/stickc-layouts.png" alt="Six StickC screens. Top row at 272 degrees, cooling with Ready in 15 s: the Glass layout full and fading from green to red, the Ring layout with a gauge round the number filled from green to red up to a tick at the target, and the Graph layout with two minutes of readings rising past the dashed target line and easing back toward the green ready band. Bottom row: the Glass minimal and Ring minimal layouts at 231 degrees with only the colours and the number, and the first press of button A showing the Medium profile at 260 with Press again to change" width="100%">
</p>

<p align="center"><sub>The five screen layouts and the first press of button A, drawn from the display code with a target of 260 °C.</sub></p>

Press the power button on the left to move between five screen layouts: the Glass, a Ring gauge round the temperature that fills up to a tick at the target, a Graph of the last two minutes with the ready window as a green band, and minimal versions of the Glass and the Ring with only the colours and the temperature (no state, countdown, battery or Muted line; they still flash when it's ready). Screen layout in Home Assistant does the same, and the StickC keeps the one you picked after a restart.

- **Wiring:** the same Grove cable into the StickC's Grove port. Yellow is G32 (SDA) and white is G33 (SCL). The firmware turns on the port's 5 V.
- **Flashing:** from the [install page](https://timmmnnn.github.io/DabWrong/), with M5StickC Plus as the board, or keep `dabwrong-stickc-plus.yaml` next to `dabwrong.yaml` and `dabwrong_logic.h` and run `esphome run firmware/dabwrong-stickc-plus.yaml`. In Home Assistant's ESPHome builder, put all three files in the esphome folder.
- **Buttons:** button A (the big one under the screen) works like the Atom's face button: click to pick a profile and make it the target (each click acts at once, however fast you press), hold to edit it, then tap A for +5 °C and B for -5 °C. Button B on the side turns the buzzer on or off, the same as the Buzzer switch in Home Assistant; hold it for a second or more to turn the screen 180°.
- **Screen and power:** the screen goes dark after 2 minutes with nothing happening (Screen timeout in Home Assistant, 0 keeps it on), and any button or heat wakes it. Hold the power button on the left side for about 4 seconds, or press Power off in Home Assistant, to turn it off. A short press turns it on.
- **Heat:** it has a LiPo battery inside and M5Stack rates it to 40 °C, so keep it well clear of the torch and the banger. It doesn't fit the printed shell; the sensor goes on its Grove cable.
- **Not the StickC Plus2:** that model has no AXP192 and different pins, so this firmware isn't for it.

**The stand.** The StickC doesn't fit the Atom shell, so it has its own [printed stand](hardware/housing/stickc-stand/). The StickC leans back in a cradle at the front, away from the heat, and a tower beside it holds the sensor under a drip hood at a fixed height and angle. A printed gauge sets the distance to the banger once, so the calibration still holds the next time you set up. It hasn't been printed yet, so check the fit notes and measure your banger height before you print.

**Two-point calibration.** The StickC firmware has a Temperature gain setting as well as the offset, so the calibration page in Home Assistant can fit both from two readings, one low and one high. On the first unit, two points brought it within 3 °C of an electronic rig's set temperatures.

**Past 280 °C.** The GY-906-DCI sensor stops at about 280 °C. On the first StickC build, lowering the sensor chip's gain let it read up to 318 °C. [Reading past 280 °C](docs/dci-gain-change.md) explains how, with a backup and a way back. It changes a setting the chip maker calibrates at the factory, so read the risks there first.

**Tested so far:** one StickC Plus 1.1, flashed over USB and then updated over Wi-Fi, with the screen, the button taps, two-point calibration and readings past 300 °C checked on real hardware. The stand and the screen pictures above are renders.

## On your phone

<p align="center">
  <img src="docs/images/app.png" alt="Two phones. One shows a lock screen notification from DabWrong: Banger ready at 252 °C. The other shows the DabWrong dashboard in Home Assistant with the surface temperature at 248 °C and a Ready, dab now banner" width="100%">
</p>

The [ready-made dashboard](homeassistant/dashboard.yaml) uses built-in cards only: a live gauge, the ready banner, target and alert settings, the last hour as a graph, and the calibration tools. The [alerts blueprint](docs/home-assistant.md#alerts) turns the ready and dunk events into phone notifications or speaker announcements, set up from the Home Assistant UI with one import button. A [plain YAML automation](homeassistant/automations.yaml) does the same if you prefer. An optional [session log](docs/home-assistant.md#session-log) records how long each session took to reach the ready window, its peak and how long it stayed there. See [Home Assistant setup](docs/home-assistant.md).

## How it works

<p align="center">
  <img src="docs/images/how-it-works.png" alt="Side view: the infrared beam runs from the sensor in the box, through the drip hood, 5 to 7 cm up to a spot on the banger floor. Beside it, four steps: measure, correct, decide, alert" width="100%">
</p>

Quartz lets visible light through but stops infrared above about 5 µm. The sensor reads 5.5 to 14 µm, so it sees the quartz surface rather than through it. The firmware applies an emissivity of 0.95 for quartz plus your calibration offset, then sends the surface temperature, the state and diagnostics to Home Assistant once a second.

## Inside the shell

<p align="center">
  <img src="docs/images/exploded.png" alt="Exploded view of the housing: the Atom Matrix and the drip hood above the shell, the GY-906-DCI sensor below it and the push-in lid at the bottom" width="100%">
</p>

This is the Atom shell; the StickC Plus has [its own stand](#got-an-m5stickc-plus). Three printed parts and two bought ones, with no screws and no glue. The Atom Matrix presses into the top on small crush ribs. The sensor sits in its own bay with its tube in a bore that leans away from the Atom, and the lid pushes in from below to hold the sensor board in place. The [housing notes](hardware/housing/) cover fit, wiring and which values to measure before you print.

## Print it your way

<p align="center">
  <img src="docs/images/colourways.png" alt="Three colourways of the housing: matrix black with a blue hood, quartz white with a black hood, and heat blue with a white hood" width="100%">
</p>

Any colour works, as long as it's ASA or PETG. PLA softens around 60 °C, which is too close to a hot banger. Use 3 or 4 walls and 20% infill.

## Parts and cost

| Part | Notes | Cost |
| --- | --- | --- |
| M5Stack Atom Matrix, AtomS3 or M5StickC Plus | one of them: [pick your board](#pick-your-board) | if you own one |
| GY-906-BCI board (or DCI) | MLX90614 with the 5° lens (the long black tube). The BCI reads up to 380 °C; the DCI stops at about 280 °C | about US$24 |
| Grove cable | cut to about 8 cm and soldered to the sensor board | if you own one |
| Shell, lid and hood | under 20 g of ASA or PETG, [print files](hardware/housing/stl/). For the StickC Plus, print [its stand](hardware/housing/stickc-stand/) instead | under US$1 for the shell |
| USB-C cable and charger | power | if you own one |
| Passive buzzer | for sound on the Atom Matrix or AtomS3; the StickC Plus has one | optional |

The full list, with a backup sensor and what to avoid, is in the [bill of materials](hardware/bill-of-materials.md).

## Quick start

About an hour, most of it soldering and the first flash.

1. **Check the sensor.** The 5° board has a long black lens tube. A short metal can is a wide-angle part and won't work at this distance.
2. **Print** the [shell, lid and hood](hardware/housing/stl/). Measure your sensor's tube height first and set it in the [OpenSCAD model](hardware/housing/dabwrong_shell.scad). The [print guide](docs/print-guide.md) has the settings. For a StickC Plus, print the [stand](hardware/housing/stickc-stand/) instead.
3. **Wire it.** Grove red to VIN, black to GND, yellow to SDA and white to SCL. See [wiring](hardware/wiring.md).
4. **Flash it.** The quickest way is the [browser installer](https://timmmnnn.github.io/DabWrong/): plug your board into a computer, open the page in Chrome or Edge, choose your sensor and your board, press Install and pick your Wi-Fi. No ESPHome setup needed.

   <a href="https://timmmnnn.github.io/DabWrong/"><img alt="Install DabWrong from your browser" src="https://img.shields.io/badge/Install-from_your_browser-0A5AFF?style=for-the-badge"></a>

   Already use ESPHome? For the Atom Matrix, create a device, paste in [firmware/dabwrong.yaml](firmware/dabwrong.yaml), put [firmware/dabwrong_logic.h](firmware/dabwrong_logic.h) next to it, add your secrets and install over USB-C:

   ```bash
   esphome run firmware/dabwrong.yaml
   ```

   The AtomS3 and StickC Plus have their own files, listed under [AtomS3](#prefer-a-screen-use-an-atoms3) and [M5StickC Plus](#got-an-m5stickc-plus).

5. **Add it to Home Assistant.** It's discovered as DabWrong. Allow it to perform Home Assistant actions, so the ready and dunk events arrive.
6. **Place and calibrate it** once per banger, against an IR gun or a thermocouple.

The [build guide](docs/build-guide.md) walks through each step, from the parts list to the first reading, with a [wiring diagram](docs/images/wiring.svg) for the Atom boards and the pins for all three.

## Specifications

| | |
| --- | --- |
| **Sensor** | Melexis MLX90614-DCI, 5° field of view, on a GY-906 board |
| **Spot size** | about 1 cm at 6 cm, 1.3 cm at 8 cm |
| **Working distance** | 5 to 7 cm below the banger floor |
| **Target range** | 90 to 370 °C |
| **Readings** | 4 per second on the device, 1 per second to Home Assistant |
| **Expected accuracy** | a few degrees after calibration |
| **Board** | M5Stack Atom Matrix (5 × 5 RGB LEDs), AtomS3 (0.85" screen) or M5StickC Plus (1.14" screen, buzzer and battery) |
| **Housing** | Atom shell: 52 × 28 × 32 mm, ASA or PETG, three parts, no supports. StickC Plus: its own stand |
| **Firmware** | ESPHome, checked with 2026.11.3 |
| **Power** | 5 V over USB-C, or the StickC Plus's own battery |

## Documentation

| Guide | What's in it |
| --- | --- |
| [Build guide](docs/build-guide.md) | prepare, wire, flash and add to Home Assistant |
| [Print guide](docs/print-guide.md) | what to measure, material, slicer settings, fit and assembly |
| [Browser install](docs/web-install.md) | flash from Chrome or Edge, Wi-Fi setup, updates and how releases are made |
| [Home Assistant setup](docs/home-assistant.md) | settings, readouts, events, alerts and the dashboard |
| [Placement and calibration](docs/placement-and-calibration.md) | where it goes and how to calibrate it |
| [Everyday use](docs/usage.md) | the LED grid, the screens, the buttons and care |
| [Troubleshooting](docs/troubleshooting.md) | common problems and fixes |
| [Housing](hardware/housing/) | OpenSCAD model, print files, renders and fit notes |
| [Bill of materials](hardware/bill-of-materials.md) and [wiring](hardware/wiring.md) | parts, costs and connections |
| [Brand](brand/) | logo, colours, type and voice |
| [Logic tests](tests/) | the ready, alert, dunk and demo logic, tested on a computer |
| [Safety](docs/safety.md) | read this one |

## Roadmap

| | Version | Goal |
| --- | --- | --- |
| ✓ | 0.1 | Firmware, docs and Home Assistant setup |
| ✓ | 0.2 | First build: an Atom Matrix and a StickC Plus reading a real banger |
| ◐ | 0.3 to 0.5 | Calibration (started) and the printed housing and stand (modelled, not printed) |
| ◐ | 0.6 | Battery: built into the StickC Plus, still an idea for the Atom boards |
| ○ | 1.0 | A repeatable build with tested defaults |

The full plan and open questions are in [ROADMAP.md](ROADMAP.md). Ideas and build reports are welcome as [issues](https://github.com/timmmnnn/DabWrong/issues/new/choose), and [CONTRIBUTING.md](CONTRIBUTING.md) explains how to check a change and open a pull request.

## Safety

DabWrong is a convenience alert, not a safety device, and it doesn't control the heat. Never leave a lit torch or a hot banger unattended, and keep the torch away from the cable and the housing. See [docs/safety.md](docs/safety.md).

## Licence

MIT. See [LICENSE](LICENSE). The renders and mockups on this page come from the scripts in [tools/mockups](tools/mockups/).

<sub>DabWrong is an independent hobby project and isn't affiliated with the makers of any competitor device.</sub>
