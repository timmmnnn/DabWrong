# Build guide

About an hour, most of it soldering and the first flash.

## 1. Prepare the sensor board

- Solder the 4-pin header to the GY-906-DCI board, pins pointing away from the lens.
- Check the lens is the long black tube (the 5° DCI part). A short metal can is a wide-angle part and won't work at this distance.
- Optional: slide the board into a 10 mm aluminium tube so the tube sticks out 5 to 10 mm past the lens.

## 2. Wire it

Follow [hardware/wiring.md](../hardware/wiring.md): Grove red to VIN, black to GND, yellow to SDA, white to SCL. Plug the Grove end into the Atom Matrix.

## 3. Add the firmware to ESPHome

> **No ESPHome setup?** Use the [browser installer](https://timmmnnn.github.io/DabWrong/) instead of steps 3 and 4: plug in the Atom Matrix, press Install in Chrome or Edge and pick your Wi-Fi. See [web-install.md](web-install.md), then carry on at step 5.


1. In the ESPHome dashboard (or ESPHome Device Builder in Home Assistant), create a new device and replace its YAML with [firmware/dabwrong.yaml](../firmware/dabwrong.yaml).
2. Add `wifi_ssid`, `wifi_password` and `dab_api_key` to your ESPHome secrets. [firmware/secrets.example.yaml](../firmware/secrets.example.yaml) shows the names. Generate the API key with `openssl rand -base64 32` or let the dashboard make one.
3. Validate the config.

## 4. Flash

1. Connect the Atom Matrix over USB-C.
2. Install with "Plug into this computer" (or the CLI's `esphome run dabwrong.yaml`) for the first flash. Later updates go over Wi-Fi.
3. Watch the log: you should see the MLX90614 found at 0x5A and a surface temperature near room temperature. If it says the sensor wasn't found, swap SDA and SCL in the YAML.

The grid shows a dim centre dot when it's powered and idle.

No sensor yet? Flash anyway and turn on [demo mode](usage.md#demo-mode) from Home Assistant to try the grid, alerts and dashboard. The log will say the MLX90614 wasn't found; that's expected until it's wired.

## 5. Add it to Home Assistant

Home Assistant discovers the device as **DabWrong**. Accept it, enter the API key if asked, then:

- Allow the device to perform Home Assistant actions (Settings > Devices & services > ESPHome > DabWrong > Configure). Without this the `esphome.dab_ready` and `esphome.dab_dunk` events don't arrive.
- Set it up as described in [home-assistant.md](home-assistant.md).
- Place and calibrate it as described in [placement-and-calibration.md](placement-and-calibration.md).
