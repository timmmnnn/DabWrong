# Build guide

This guide goes from a pile of parts to the first reading in Home Assistant, then into the printed shell and under the rig. It covers all three boards: the **Atom Matrix** (5 × 5 LED grid), the **AtomS3** (small screen) and the **M5StickC Plus** (bigger screen, buzzer and battery). Where they differ, the step says so.

Allow about an hour of hands-on time, most of it soldering and the first flash, plus a few hours for the print to run.

1. [Check the sensor](#1-check-the-sensor)
2. [Print the housing](#2-print-the-housing)
3. [Solder the cable](#3-solder-the-cable)
4. [Flash the firmware and check the first reading](#4-flash-the-firmware-and-check-the-first-reading)
5. [Add it to Home Assistant](#5-add-it-to-home-assistant)
6. [Assemble the housing](#6-assemble-the-housing)
7. [Place it under the rig](#7-place-it-under-the-rig)
8. [Calibrate it](#8-calibrate-it)
9. [Before your first session](#9-before-your-first-session)

Reading past 280 °C? See [Upgrade: swap in a BCI chip](#upgrade-swap-in-a-bci-chip).
- Solder the 4-pin header to the GY-906-DCI board, pins pointing away from the lens. If you're building it into the printed housing, skip the header and solder the Grove wires straight to the pads instead, as the [print guide](print-guide.md#5-assemble) describes.
- Check the lens is the long black tube (the 5° DCI part). A short metal can is a wide-angle part and won't work at this distance.
- Optional: slide the board into a 10 mm aluminium tube so the tube sticks out 5 to 10 mm past the lens.

## What you need

### Parts

| Part | What to look for | Needed? |
| --- | --- | --- |
| M5Stack Atom Matrix, AtomS3 **or** M5StickC Plus | the controller. The Matrix shows the LED grid, the AtomS3 and StickC Plus show a screen. The StickC Plus (v1 or v1.1, not the Plus2) has its own buzzer and battery, but doesn't fit the printed shell | yes, one of them |
| GY-906-DCI sensor board | an MLX90614 with the **5° lens**: a long black tube, not a short metal can. Four pads marked VIN, GND, SCL, SDA | yes. The DCI tops out near 280 °C, so for hotter dabs fit a BCI chip, as the [upgrade](#upgrade-swap-in-a-bci-chip) shows |
| GY-906-BCI sensor board | an MLX90614 with the **5° lens**: a long black tube, not a short metal can. Four pads marked VIN, GND, SCL, SDA. The BCI reads up to 380 °C. A DCI board fits the same way, but it's the medical version and stops reading at about 280 °C | yes |
| Grove cable | a standard 4-wire Grove cable. You'll cut one plug off and keep about 8 cm | yes |
| Shell, lid and hood | three printed parts, under 20 g of ASA or PETG | yes, for the finished build |
| USB-C cable that carries data, and a 5 V USB charger | for flashing and power | yes |
| Passive buzzer | for sound on the device. The firmware works without it | optional |
| Silicone cap for the lens tube | keeps dust off between sessions | optional |

Costs, a backup sensor and what to avoid are in the [bill of materials](../hardware/bill-of-materials.md).

### Tools

- Soldering iron, solder and a little flux
- Flush cutters and wire strippers
- Kapton tape or small heat-shrink, to keep the joints from touching anything
- Calipers, to measure the sensor before you print
- A 3D printer, or a friend or service with one
- A computer with Chrome or Edge, for the browser installer
- For calibration: an IR gun that lets you set emissivity, or a thermocouple probe
- Isopropyl alcohol, for cleaning the lens later

## 1. Check the sensor

1. **Check the lens.** The 5° DCI part has a long black tube on top of the sensor. A short, flat metal can is a wide-angle part. It sees far more than the banger floor at this distance and reads low, so it won't work here. The DCI is Melexis's medical version, and its readings stop climbing near 280 °C. If you want to watch the banger cool from above that, the [BCI upgrade](#upgrade-swap-in-a-bci-chip) reads to 380 °C.
2. **Check the power.** Most GY-906 boards have a small 3.3 V regulator and take 3 to 5 V on VIN, and DabWrong feeds VIN from the Grove port's 5 V. If your board's listing says 3.3 V only, take power from the Atom's 3V3 header pin instead of the red Grove wire.
3. **Measure the tube height** with calipers, from the board to the top of the tube. The printed shell is sized around it, so you need this before you print.

## 2. Print the housing

Start the print now, so it runs while you solder and flash.

1. Open [hardware/housing/dabwrong_shell.scad](../hardware/housing/dabwrong_shell.scad) in OpenSCAD, set `can_h` to the tube height you measured, and check `pcb_l`, `pcb_w` and `bore_d` against your board. The defaults come from listings, not from a real board.
2. Export the shell, lid and hood, or use the ready-made files in [hardware/housing/stl](../hardware/housing/stl/) if your measurements match the defaults.
3. Print in **ASA or PETG**, with 3 or 4 walls and 20% infill. PLA softens around 60 °C, which is too close to a hot banger.

The [housing notes](../hardware/housing/) explain every value and how the parts fit. A full print guide with slicer settings and a fit check is coming soon ([pull request #7](https://github.com/timmmnnn/DabWrong/pull/7)).

## 3. Solder the cable

![Wiring diagram: the Atom's Grove port to the GY-906-DCI board. Yellow from SDA (G26 on the Matrix, G2 on the AtomS3) to the SDA pad, white from SCL (G32 or G1) to SCL, red from 5V to VIN, black from GND to GND](images/wiring.svg)

| Grove wire | Atom Matrix | AtomS3 | StickC Plus | Sensor pad |
| --- | --- | --- | --- | --- |
| yellow | G26 (SDA) | G2 (SDA) | G32 (SDA) | SDA |
| white | G32 (SCL) | G1 (SCL) | G33 (SCL) | SCL |
| red | 5 V | 5 V | 5 V | VIN |
| black | GND | GND | GND | GND |

To keep the box small, the wires go straight onto the sensor board's pads, with no header or jumper plugs.

1. **Cut the cable.** Keep the Grove plug and about 8 cm of cable. Strip about 2 mm from each of the four wires and tin them.
2. **Tin the pads** on the sensor board.
3. **Solder each wire** from the side of the board away from the lens, so the wires run under the board. Go by the labels printed on your board, not by their position: red to VIN, black to GND, white to SCL, yellow to SDA. The wires cross over, because the Grove plug's order (yellow, white, red, black) isn't the board's order.
4. **Check your work.** Look for solder bridges between pads, and give each wire a gentle tug. Cover the joints with a strip of Kapton tape.
5. **Optional buzzer:** solder a passive buzzer's + leg to G22 on the Atom Matrix's header, or G5 on the AtomS3's, and its − leg to GND. The printed shell has no room for it yet. The StickC Plus has a buzzer built in.

Want to test before you commit? Fit the board's 4-pin header and use a Grove to female jumper cable for now, then swap to soldered wires when you build it into the shell. The header adds about 12 mm of height, so it won't fit in the shell.

More detail is in [hardware/wiring.md](../hardware/wiring.md).

## 4. Flash the firmware and check the first reading

Plug the Grove end into your board's Grove port before you flash, so the sensor is there on the first boot.

### Browser installer

The quickest way, with no ESPHome setup.

1. Plug your board into your computer with a USB-C data cable.
2. Open the [install page](https://timmmnnn.github.io/DabWrong/) in Chrome or Edge, choose your sensor and your board, and press **Install**. Pick the board's port and let it erase the device on a first install.
3. When it asks for Wi-Fi, pick your network and enter the password.

If no port shows up, or the page never asks for Wi-Fi, [browser install](web-install.md) has the fixes, including the **DabWrong** hotspot.

### Atom Matrix with your own ESPHome

1. In the ESPHome dashboard, or ESPHome Device Builder in Home Assistant, create a device and replace its YAML with [firmware/dabwrong.yaml](../firmware/dabwrong.yaml). Put [firmware/dabwrong_logic.h](../firmware/dabwrong_logic.h) in the same folder (in Home Assistant, `/config/esphome/`): it holds the ready, alert and dunk logic that the YAML calls.
2. Add `wifi_ssid`, `wifi_password` and `dab_api_key` to your ESPHome secrets. [firmware/secrets.example.yaml](../firmware/secrets.example.yaml) shows the names. Make the API key with `openssl rand -base64 32`, or let the dashboard make one.
3. Install with "Plug into this computer", or from the command line:

   ```bash
   esphome run firmware/dabwrong.yaml
   ```

Later updates go over Wi-Fi.

### Follow GitHub from the ESPHome builder

Your own build can take its firmware straight from this repo, so an update is one press of **Install** and nothing is copied by hand. It keeps your device's name, API key and Wi-Fi, so Home Assistant keeps the same device and entities. Replace the device's YAML with this (for the Atom Matrix use `firmware/dabwrong.yaml`, for the AtomS3 `firmware/dabwrong-atoms3.yaml`):

```yaml
substitutions:
  name: dabwrong-stickc              # your device's name, as it is now
  friendly_name: DabWrong StickC
  logic_header: ../firmware/dabwrong_logic.h   # the repo's header, not a copy in your folder

packages:
  dabwrong:
    url: https://github.com/timmmnnn/DabWrong
    ref: main                       # or a release tag such as v0.5.0, or a branch to try
    refresh: always
    files: [firmware/dabwrong-stickc-plus.yaml]

api:
  encryption:
    key: !secret dabwrong_stickc_api_key   # your device's own key
```

The repo's files still ask for the secrets `wifi_ssid`, `wifi_password` and `dab_api_key`, so they need to exist in your secrets, even though the `api:` section here uses your device's own key. Anything you add below, such as the sensor chip tool from [lowering a DCI sensor's gain](dci-gain-change.md), goes on top of the repo's firmware. To try a branch, set `ref:` to it, install, then set it back.

### AtomS3 with your own ESPHome

1. Put [firmware/dabwrong-atoms3.yaml](../firmware/dabwrong-atoms3.yaml), [firmware/dabwrong.yaml](../firmware/dabwrong.yaml) **and** [firmware/dabwrong_logic.h](../firmware/dabwrong_logic.h) side by side in your ESPHome folder, since the AtomS3 file builds on the other two.
2. Add the same three secrets as above.
3. Install over USB-C:

   ```bash
   esphome run firmware/dabwrong-atoms3.yaml
   ```

### M5StickC Plus with your own ESPHome

On the install page, check that you've chosen the M5StickC Plus and not the Atom Matrix, because they have the same chip and the page can't catch a wrong pick. To build it yourself:

1. Put [firmware/dabwrong-stickc-plus.yaml](../firmware/dabwrong-stickc-plus.yaml), [firmware/dabwrong.yaml](../firmware/dabwrong.yaml) **and** [firmware/dabwrong_logic.h](../firmware/dabwrong_logic.h) side by side in your ESPHome folder.
2. Add the same three secrets as above.
3. Install over USB-C:

   ```bash
   esphome run firmware/dabwrong-stickc-plus.yaml
   ```

If it doesn't come up, hold the power button on the left side for 6 seconds to switch it off, then press it for 2 seconds to switch it on.

### The first reading

- **Atom Matrix:** the grid shows a dim centre dot. That means it's on and the reading is below 60 °C.
- **AtomS3 and StickC Plus:** the screen says Idle and shows the live temperature. The StickC also shows its battery along the bottom.
- **In the log** (ESPHome's Logs, or **Logs & Console** on the install page), the sensor appears at address 0x5A and the surface temperature sits near room temperature.
- **Quick check:** hold a mug of hot water a few centimetres above the lens. The reading should climb within a second or two, then fall when you take it away.

If the sensor isn't found, the most likely cause is SDA and SCL the wrong way round. Swap the yellow and white wires at the pads, or swap `sda` and `scl` in the YAML if you built it yourself. Then check the joints. [Troubleshooting](troubleshooting.md) has more.

No sensor yet? Flash anyway and turn on [demo mode](usage.md#demo-mode) from Home Assistant to try the grid, alerts and dashboard. The log will say the MLX90614 wasn't found; that's expected until it's wired.

## 5. Add it to Home Assistant

1. Home Assistant discovers **DabWrong** (Settings > Devices & services). Add it, and enter your API key if you built it yourself. The browser install needs no key.
2. Allow it to perform Home Assistant actions: Settings > Devices & services > ESPHome > DabWrong > Configure. Without this, the ready and dunk events never arrive.
3. Add the [dashboard](../homeassistant/dashboard.yaml) and the [alerts blueprint](home-assistant.md#alerts).
4. Install the [calibration package](../homeassistant/packages/dabwrong_calibration.yaml), which the dashboard's guided calibration uses.
5. Set your target temperature and ready window. The defaults are 250 °C and plus or minus 8 °C.

[Home Assistant setup](home-assistant.md) covers every setting, readout and event, and how to add the dashboard and package. A session log, which records how long each session took to reach the ready window, is coming soon ([pull request #9](https://github.com/timmmnnn/DabWrong/pull/9)).

## 6. Assemble the housing

1. **Sensor first.** Turn the shell over and slide the sensor's lens tube up into the bore in the sensor bay. The top of the tube sits just below the top surface.
2. **Route the cable.** Run the Grove cable under the board, through the pass at the bottom of the inner wall and up to the Atom's pocket.
3. **Lid.** Push the lid into the open bottom. Its small tube presses on the back of the sensor board and holds it against the boss. It's hollow, so it clears the solder joints.
4. **Atom.** Plug the Grove cable into the Atom, then press the Atom into the top pocket with its USB-C port facing the slot in the end wall. If it's too tight, shave the small crush ribs with a knife.
5. **Hood.** Plug the hood into the socket around the lens. Its weep slot goes on the low side.

Nobody has printed the shell yet, so fit is untested. If something doesn't fit, the values to change are in the [housing notes](../hardware/housing/). The AtomS3 has the same 24 mm footprint as the Matrix, but nobody has test-fitted it in the shell either.

## 7. Place it under the rig

- **Distance:** 5 to 7 cm between the lens and the banger floor. At 6 cm the sensor sees a spot about 1 cm across.
- **Angle:** the shell already leans the sensor 12° to one side. Put the box so the lens is just off to the side of the banger's lowest point, so drips fall past the hood rather than into it.
- **Aim:** heat the banger, then slide the box slowly while you watch the reading. Leave it where the reading peaks, and mark the spot so it goes back to the same place every time.
- **Keep it cool.** If the grid's top corners blink purple, or the AtomS3 says Sensor hot, the sensor body is past 70 °C. Move the box back a little. M5Stack rates the AtomS3 and StickC Plus only to 40 °C, so give them more room than the Matrix. The StickC Plus has a LiPo battery inside: never leave it where the torch or the banger can heat it.

Details are in [placement and calibration](placement-and-calibration.md).

## 8. Calibrate it

Calibrate once per banger and position, against an IR gun set to emissivity 0.95 and °C, or a thermocouple touching the banger floor. Aim the reference at the same spot DabWrong sees.

1. Let the box warm up with the rig for a minute first.
2. Heat the banger and let it cool.
3. On the dashboard's Calibration section, capture a point at about 300 °C and type in the reference reading. Add points at 250 and 200 °C if you can.
4. Press **Apply offset**, or **Apply emissivity and offset** when the card suggests it. Nothing changes until you press one.
5. Next session, check a reading or two against the reference.

[Placement and calibration](placement-and-calibration.md) explains how it works out the numbers, and how to do it by hand.

## 9. Before your first session

- Keep the torch flame well away from the box, the Atom and the cable. The plastics, the LED panel and the USB cable will melt.
- Run the USB cable away from the work area.
- Press **Test alert** in Home Assistant to check the grid or screen, the buzzer and your phone alert.
- DabWrong tells you when to dab. It doesn't control the heat, so never leave a lit torch or a hot banger unattended.

Read [safety](safety.md) once before you start, and [everyday use](usage.md) for the button and care. Build reports are welcome as [issues](https://github.com/timmmnnn/DabWrong/issues).

## Upgrade: swap in a BCI chip

The DCI chip on most 5° GY-906 boards is Melexis's medical version. Its extra gain overloads the sensor at high temperatures, so the reading stops climbing at about 280 °C, however hot the banger gets. The **MLX90614ESF-BCI** has the same 5° view, the same 4 legs and the same I2C address, and reads up to 380 °C. It runs on 3 V, which the GY-906 board's own regulator already supplies, so the wiring and firmware stay as they are.

Buy the bare BCI chip from an electronics distributor rather than a cheap "GY-906-BCI" board. The genuine chip alone costs more than most of those boards, so a cheap one is likely mislabelled.

1. **Photograph the old chip** before you touch it, so you can see which way its small metal tab points.
2. **Remove the old chip.** Add flux and clear each of the 4 joints with solder wick or a pump. If you don't want to keep the DCI, it's easier to clip its legs close to the board and pull out each stub.
3. **Fit the BCI** with its tab pointing the same way as in your photo, and solder each leg quickly. Keep your fingers and flux off the lens on top.
4. **Check the first reading.** Power it up. It should show about room temperature, just like before.
5. **Check the range.** Heat the banger past 300 °C and watch the reading climb past where it used to stop at about 280 °C.
6. **Calibrate again** as in [step 8](#8-calibrate-it). The new chip and lens need their own offset.

If you built it into the printed shell, measure the new chip's height above the board before you put it back. The shell is sized around the old tube.
