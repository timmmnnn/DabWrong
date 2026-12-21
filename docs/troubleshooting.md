# Troubleshooting

| Problem | Likely cause | Fix |
| --- | --- | --- |
| ESPHome says it can't find `dabwrong_logic.h` | the logic file isn't next to the YAML | put `firmware/dabwrong_logic.h` in the same folder as `dabwrong.yaml` |
| Sensor not found in the log | SDA and SCL swapped, or a loose header | swap `sda` and `scl` in the YAML; check the solder |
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
