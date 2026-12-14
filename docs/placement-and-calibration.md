# Placement and calibration

## How competitor devices do it

- Competitor devices sit 0.5 to 1.5 inches below the banger floor, centred with an aiming LED.
- They aim at the banger floor. The side wall can read 30 to 60 °F off, because it's thinner and cools faster.
- They use an emissivity of 0.95 for quartz and quote about ±2 % accuracy.
- Users calibrate them with an offset against a known reading, and clean the lens with isopropyl alcohol.

## Your setup

- Put the sensor 5 to 7 cm directly below the banger floor. At 6 cm the 5° sensor sees a spot about 1 cm across.
- Centre it by moving it slowly while the banger is warm and leaving it where the reading peaks.
- Tilt it 10 to 15° so drips and vapour fall past the lens, not onto it.
- Use the aluminium tube as a hood, and keep the sensor body below 70 °C. The grid's top corners blink purple when it's too hot.
- Mount it so it returns to the same spot every time. One calibration holds only for that position and that banger.

## Calibrate once per banger

You need a reference: a decent IR gun set to emissivity 0.95, or a thermocouple probe touching the banger floor.

1. Heat the banger and let it cool. Take paired readings (DabWrong and the reference) at three points: around 300, 250 and 200 °C.
2. **If the gap is the same at every point**, set Temperature offset to the reference minus DabWrong.
3. **If the gap grows as it gets hotter**, change Emissivity first. Lower emissivity makes DabWrong read higher. Adjust in 0.02 steps, then fix any remaining constant gap with the offset.
4. Repeat one session to confirm.

Use Raw sensor reading to see what the sensor reports before any correction.

## Things that throw readings off

- Reclaim or residue on the banger floor (clean quartz reads truest).
- A dirty lens: wipe it with isopropyl alcohol.
- Moving the sensor or changing bangers: recalibrate.
- Opaque or frosted quartz: may need a different emissivity than clear.
