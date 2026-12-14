# Browser install

The [install page](https://timmmnnn.github.io/DabWrong/) flashes DabWrong onto an M5Stack Atom Matrix straight from your browser, using [ESP Web Tools](https://esphome.github.io/esp-web-tools/). You don't need ESPHome, Python or any secrets.

## What you need

- Chrome or Edge on a Mac, Windows or Linux computer. Phones and Safari or Firefox can't reach USB devices from a web page.
- A USB-C cable that carries data.
- If no port shows up, the USB serial driver for the Atom from M5Stack's site.

## Install

1. Plug in the Atom Matrix and open the install page.
2. Press **Install DabWrong** and pick the Atom's port. For a first install, let it erase the device.
3. When it's written, the page asks for your Wi-Fi over USB (Improv serial). Pick your network and enter the password.
4. Home Assistant discovers **DabWrong**. Add it, then allow it to perform Home Assistant actions (Settings > Devices & services > ESPHome > DabWrong > Configure). Carry on with [step 5 of the build guide](build-guide.md#5-add-it-to-home-assistant).

If the page never asks for Wi-Fi, or you move the device to another network, it starts its own hotspot called **DabWrong** after about a minute without a connection. Join it from a phone and pick your network on the page that opens.

## Update

Plug it in, open the page and press Install again. Say no to erasing and it keeps your Wi-Fi and settings.

## How the shared build differs

The page installs [firmware/dabwrong-web.yaml](../firmware/dabwrong-web.yaml). It loads [firmware/dabwrong.yaml](../firmware/dabwrong.yaml) and changes only these:

| | dabwrong.yaml (your own build) | dabwrong-web.yaml (browser install) |
| --- | --- | --- |
| Wi-Fi | from your secrets | Improv over USB, or the DabWrong hotspot |
| API encryption | your key | none, so Home Assistant adds it without a key |
| Device name | `dabwrong` | `dabwrong-` and the last part of its MAC address |
| Entity ids | `sensor.dabwrong_...` | the same, since they come from the friendly name |

To add an API key later, build your own copy from `dabwrong.yaml` and install it over Wi-Fi from ESPHome.

## Making a release (for maintainers)

1. **One-time:** Settings > Pages > Build and deployment > Source: **GitHub Actions**.
2. Create a GitHub release with a tag like `v0.2.0`.
3. The **Release firmware** workflow compiles `dabwrong-web.yaml` with that version, stops if any secret from `dabwrong.yaml` survived into the config, and attaches `dabwrong-<version>.factory.bin` and `.ota.bin` to the release.
4. The **Install page** workflow then copies the factory file, the page in `web/` and a `manifest.json` to GitHub Pages. It runs on `main`, since GitHub Pages only deploys from the default branch by default. Edits to `web/` on `main` republish the page with the latest release.

To rebuild a release's firmware, run **Release firmware** by hand with its tag.
