# Wiring

| Sensor pin | Grove wire | Atom Matrix |
| --- | --- | --- |
| VIN | red | 5 V |
| GND | black | GND |
| SDA | yellow | G26 |
| SCL | white | G32 |

Optional passive buzzer: + to G22 and − to GND on the Matrix's header pins.

If the sensor isn't found on first boot, swap `sda` and `scl` in `firmware/dabwrong.yaml`; some cables are wired the other way round.

The I2C bus runs at 100 kHz, the MLX90614's maximum. The sensor's address is 0x5A.
