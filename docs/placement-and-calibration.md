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

You need a reference: a decent IR gun set to emissivity 0.95 and °C, or a thermocouple probe touching the banger floor. Use the same spot on the banger floor that DabWrong sees.

### Guided, in Home Assistant

The Calibration section of the [dashboard](../homeassistant/dashboard.yaml) walks you through it and works out the numbers. It needs the calibration package, [homeassistant/packages/dabwrong_calibration.yaml](../homeassistant/packages/dabwrong_calibration.yaml), installed once as [Home Assistant setup](home-assistant.md#calibration-package) describes.

1. Heat the banger past 280 °C and let it cool.
2. At about 270 °C, take a reading with the reference and press **Capture point 1** at the same moment. Capture stores DabWrong's raw reading and sensor head temperature. Type the reference reading into **Reference 1**.
3. Do the same at about 230 °C and 190 °C for points 2 and 3. One point is enough for the offset. Two or three points also check the emissivity.

Keep every point below about 280 °C. A GY-906-DCI can't read higher (its reading stops there, see [troubleshooting](troubleshooting.md)), so Capture refuses a reading at that limit, and a point already taken there makes the card say **Retake points** with nothing to apply.

With more than one DabWrong, each one's Calibration section captures for that device. The points are shared, so capturing on one device clears points taken on another, and the Apply buttons set the device the points came from.
4. The card shows each point, the gap between the reference and DabWrong, and what to change. Press **Apply offset**, or **Apply emissivity and offset** when it suggests an emissivity change. Nothing on DabWrong changes until you press one.
5. Next session, check a reading or two against the reference, then press **Clear points**.

How it works it out:

- It applies the firmware's own emissivity correction to the raw readings you captured, so the result doesn't depend on what the settings were when you took the points.
- With one point, or points whose gap stays the same, it suggests an offset: the average gap, rounded to the firmware's 0.5 °C step.
- With two or three points at least 40 °C apart whose gap changes by more than 3 °C, it tries every emissivity from 0.50 to 1.00 in 0.01 steps, picks the one that makes the gaps most even, and suggests it with its matching offset.
- Between 190 and 270 °C, an emissivity change looks almost the same as an offset: going from 0.95 to 0.90 raises the readings by about 6 °C at 270 °C and 4 °C at 190 °C. So most bangers only need the offset, and the card suggests an emissivity change only when the points clearly need one.

### By hand

1. Heat the banger and let it cool. Take paired readings (DabWrong and the reference) at three points: around 270, 230 and 190 °C, below the GY-906-DCI's 280 °C limit.
2. **If the gap is the same at every point**, set Temperature offset to the reference minus DabWrong.
3. **If the gap grows as it gets hotter**, change Emissivity first. Lower emissivity makes DabWrong read higher. Adjust in 0.02 steps, then fix any remaining constant gap with the offset.
4. Repeat one session to confirm.

Use Raw sensor reading to see what the sensor reports before any correction.

## Things that throw readings off

- Reclaim or residue on the banger floor (clean quartz reads truest).
- A dirty lens: wipe it with isopropyl alcohol.
- Moving the sensor or changing bangers: recalibrate.
- Opaque or frosted quartz: may need a different emissivity than clear.
