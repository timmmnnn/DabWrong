# Troubleshooting

| Problem | Likely cause | Fix |
| --- | --- | --- |
| ESPHome says it can't find `dabwrong_logic.h` | the logic file isn't next to the YAML | put `firmware/dabwrong_logic.h` in the same folder as `dabwrong.yaml` |
| Sensor not found in the log | SDA and SCL swapped, or a loose header | swap `sda` and `scl` in the YAML; check the solder |
| "SENSOR NOT ANSWERING" on the screen, Sensor not answering on in Home Assistant, or the temperature shows "--" | the sensor stopped answering on the bus | the device resets it by itself; see [the sensor stops answering](#the-sensor-stops-answering) |
| Reads near room temperature with a hot banger | sensor aimed past the banger, or it's a wide-angle part | re-centre it; check the lens is the long black DCI tube |
| Reads much lower than an IR gun | spot wider than the banger floor, or a dirty lens | move closer (5 to 7 cm), clean the lens, then calibrate |
| Reading sticks at about 280 °C however hot it gets, or shows 287+ | the sensor is a DCI (medical) MLX90614, whose amplifier runs out of range there | it's the sensor's limit, not the firmware's: the banger is that hot or hotter. The screens show a + and Reading at sensor limit turns on. For readings up to 380 °C, use a GY-906-BCI board, or [lower the DCI's gain](dci-gain-change.md) |
| Reading jumps around | vapour or a drip on the lens, or the sensor moving | add the hood and tilt; fix the mount |
| Top corners blink purple | sensor body too hot | move it lower or add a heat shield |
| No phone alert | actions not allowed, or wrong notify action | allow the device to perform Home Assistant actions; check the automation |
| Grid stays dark | LED alerts off, or brightness too low | check LED alerts and LED brightness |
| No sound | no buzzer fitted, or Buzzer switched off | fit a buzzer on G22, or hold the button 1 second |
| Top centre LED blinks white, temperature moves on its own | Demo mode is on | turn off Demo mode in Home Assistant, or restart the device |
| Settings reset after reboot | flash write not done yet | wait a minute after changing a setting before unplugging |

## The sensor stops answering

Now and then the MLX90614 stops answering on its I2C bus: it no longer acknowledges its address (`mlx90614: i2c read error 2` in the log) and stays that way until its power is cut. Restarting the board over Wi-Fi doesn't help, because the Grove port stays powered through a restart. A StickC Plus did this once on battery, and only cutting the sensor's power brought it back.

The firmware now watches for it. When there's been no reading for 3 seconds:

1. Sensor not answering turns on in Home Assistant, the surface temperature goes empty, and the StickC Plus screen says "SENSOR NOT ANSWERING" with what it's doing.
2. It resets the sensor: an SMBus request and a wake-up on the sensor's pins (both from the MLX90614 datasheet), then the I2C driver's own bus reset.
3. If that doesn't bring it back, it cuts the sensor's power for a second on a board that can (the StickC Plus switches the Grove port's 5 V through its power chip), holding the I2C lines low so the sensor can't run on through its pull-ups. The Atom Matrix and AtomS3 can't switch their Grove power, so they repeat the bus reset.
4. It tries again after 10 seconds, 30 seconds, a minute, then every 5 minutes, and the screen asks you to check the cable after the third try.
5. If it's still silent after 30 seconds, it sends the `esphome.dab_sensor` event once, which the [DabWrong alerts blueprint](home-assistant.md#alerts) can turn into a phone alert.

Each reset counts in Sensor resets, and the log says whether the power cut reached the sensor. On USB power the StickC Plus's Grove port may stay powered with the cut; if the log says "The sensor still has power with its supply switched off", unplug the Grove cable for a second instead. The Reset sensor button runs the same reset by hand.

If it happens often, check the Grove cable and the solder on the sensor board's header first.

