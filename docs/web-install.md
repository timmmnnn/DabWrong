# Browser install

The [install page](https://timmmnnn.github.io/DabWrong/) flashes DabWrong onto an M5Stack Atom Matrix, AtomS3 or M5StickC Plus straight from your browser, using [ESP Web Tools](https://esphome.github.io/esp-web-tools/). You don't need ESPHome, Python or any secrets.

## What you need

- Chrome or Edge on a Mac, Windows or Linux computer. Phones and Safari or Firefox can't reach USB devices from a web page.
- A USB-C cable that carries data.
- If no port shows up, the USB serial driver for your board from M5Stack's site.

## Install

1. Plug in your board, open the install page, and choose your sensor and your board. The page shows the firmware that fits, or says there isn't one.
2. Press **Install** and pick the board's port. For a first install, let it erase the device.
3. When it's written, the page asks for your Wi-Fi over USB (Improv serial). Pick your network and enter the password.
4. Home Assistant discovers **DabWrong**. Add it, then allow it to perform Home Assistant actions (Settings > Devices & services > ESPHome > DabWrong > Configure). Carry on with [step 5 of the build guide](build-guide.md#5-add-it-to-home-assistant).

If the page never asks for Wi-Fi, or you move the device to another network, it starts its own hotspot called **DabWrong** after about a minute without a connection. Join it from a phone and pick your network on the page that opens.

## Update

A device installed from this page checks for a new GitHub release every 6 hours. When there is one, Home Assistant shows it under **Settings > Updates** and on the device's page as **Firmware**. Press **Install** there: the device downloads the new firmware over Wi-Fi, checks it against the MD5 in the release's manifest, restarts and keeps your Wi-Fi and settings. Nothing installs unless you press Install, and you can skip a version or turn the Firmware entity off if you'd rather not be asked.

This needs firmware from a release after 0.2.0, since 0.2.0 doesn't have the update check yet. To get there, or if a device is offline or unhappy, plug it in, open the page, choose the same sensor and board, and press Install again. Say no to erasing and it keeps your Wi-Fi and settings.

The check reads `https://timmmnnn.github.io/DabWrong/manifest.json`. That file is public and the device sends nothing to it beyond an ordinary web request.

### AtomS3

From 0.3.0, the page also installs the AtomS3 build ([firmware/dabwrong-atoms3-web.yaml](../firmware/dabwrong-atoms3-web.yaml)). Choose the AtomS3 on the page; if you plug in a board with a different chip, it stops and installs nothing. Updates work the same way.

### M5StickC Plus

From 0.4.0, the page also installs [firmware/dabwrong-stickc-plus-web.yaml](../firmware/dabwrong-stickc-plus-web.yaml). The StickC Plus and the Atom Matrix have the same ESP32 chip, and ESP Web Tools can only tell boards apart by chip, so check that you've chosen the right one. For the same reason it has its own manifest, `manifest-stickc-plus.json`, and a StickC checks that one for updates, so it's never offered the Atom Matrix build. If a release has no StickC files, the page says so and shows no Install button.

## How the shared build differs

The page installs [firmware/dabwrong-web.yaml](../firmware/dabwrong-web.yaml), or [firmware/dabwrong-atoms3-web.yaml](../firmware/dabwrong-atoms3-web.yaml) on an AtomS3. Each loads your-own-build config ([firmware/dabwrong.yaml](../firmware/dabwrong.yaml) or [firmware/dabwrong-atoms3.yaml](../firmware/dabwrong-atoms3.yaml)) and [firmware/prebuilt.yaml](../firmware/prebuilt.yaml), which changes only these:

| | dabwrong.yaml (your own build) | dabwrong-web.yaml (browser install) |
| --- | --- | --- |
| Wi-Fi | from your secrets | Improv over USB, or the DabWrong hotspot |
| API encryption | your key | none, so Home Assistant adds it without a key |
| Device name | `dabwrong` | `dabwrong-` and the last part of its MAC address |
| Entity ids | `sensor.dabwrong_...` | the same, since they come from the friendly name |
| Updates | from ESPHome, when you install your own build | offered in Home Assistant from each GitHub release |

To add an API key later, build your own copy from `dabwrong.yaml` and install it over Wi-Fi from ESPHome. Your own build doesn't load `prebuilt.yaml`, so it has no Firmware update entity and never checks GitHub: ESPHome updates it as it does any other device.

## Adding a sensor or a board (for maintainers)

The choices are three lists at the bottom of [web/index.html](../web/index.html): `SENSORS`, `BOARDS` and `FIRMWARE`. Add the sensor or board, then one `FIRMWARE` line for each pair that has a tested build, with the manifest it's in and the board's chip. A pair with no line shows "No firmware" and no Install button. New firmware files also need a line in [tools/release/make_manifest.py](../tools/release/make_manifest.py) and in the release workflow. Give a new sensor its own manifest, so devices already out there are never offered firmware for another sensor.

## Making a release (for maintainers)

1. **One-time:** Settings > Pages > Build and deployment > Source: **GitHub Actions**.
2. Create a GitHub release with a tag like `v0.2.0`.
3. The **Release firmware** workflow compiles `dabwrong-web.yaml`, `dabwrong-atoms3-web.yaml` and `dabwrong-stickc-plus-web.yaml` with that version, stops if any secret from `dabwrong.yaml` survived into any of them, and attaches `dabwrong-<version>.factory.bin`, `dabwrong-<version>.ota.bin` and the same two files for `dabwrong-atoms3-` and `dabwrong-stickc-plus-` to the release.
4. The **Install page** workflow then copies the factory and OTA files, the page in `web/` and the manifests to GitHub Pages. [tools/release/make_manifest.py](../tools/release/make_manifest.py) writes `manifest.json` (Atom Matrix and AtomS3) and `manifest-stickc-plus.json`: one build per board, with the factory file the page flashes and an `ota` block (path and MD5) that devices on the shared firmware read to offer the update. It runs on `main`, since GitHub Pages only deploys from the default branch by default. Edits to `web/` or `tools/release/` on `main` republish the page with the latest release.

Devices see a new version as soon as the Install page workflow has published it, on their next check. The version they compare is the release tag without the `v`, so tag releases in order and don't reuse a tag.

To rebuild a release's firmware, run **Release firmware** by hand with its tag.
