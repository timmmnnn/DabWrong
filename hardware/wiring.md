# Wiring

![Wiring diagram: the Atom's Grove port to the GY-906-DCI board. Yellow from SDA (G26 on the Matrix, G2 on the AtomS3) to the SDA pad, white from SCL (G32 or G1) to SCL, red from 5V to VIN, black from GND to GND](../docs/images/wiring.svg)

| Sensor pad | Grove wire | Atom Matrix | AtomS3 | StickC Plus |
| --- | --- | --- | --- | --- |
| VIN | red | 5 V | 5 V | 5 V |
| GND | black | GND | GND | GND |
| SDA | yellow | G26 | G2 | G32 |
| SCL | white | G32 | G1 | G33 |

On the StickC Plus, the Grove port's 5 V comes from its power chip, and the firmware turns it on at startup (also on battery).

The wires cross over between the plug and the board: the Grove plug runs yellow, white, red, black, and most GY-906 boards are labelled VIN, GND, SCL, SDA. Go by the labels printed on your board.

For the printed shell, cut the Grove cable to about 8 cm and solder the wires straight to the pads, from the side away from the lens. A header and female jumpers add about 12 mm of height and won't fit. The [build guide](../docs/build-guide.md#3-solder-the-cable) has the steps.

Most GY-906 boards have a 3.3 V regulator and take 3 to 5 V on VIN. If your board's listing says 3.3 V only, power it from the Atom's 3V3 header pin instead of the red Grove wire.

Optional passive buzzer: + to G22 (Atom Matrix) or G5 (AtomS3) and − to GND on the header pins. The StickC Plus has one built in, on G2.

If the sensor isn't found on first boot, swap the yellow and white wires, or swap `sda` and `scl` in the firmware YAML if you build it yourself. Some cables and boards are wired the other way round.

The I2C bus runs at 100 kHz, the MLX90614's maximum. The sensor's address is 0x5A.
