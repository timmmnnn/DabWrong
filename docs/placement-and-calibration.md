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

The dashboard's **Calibrate** page (the button in its Device section) walks you through it on one screen and works out the numbers. It needs the calibration package, [homeassistant/packages/dabwrong_calibration.yaml](../homeassistant/packages/dabwrong_calibration.yaml), installed once as [Home Assistant setup](home-assistant.md#calibration-package) describes.

1. **Point 1, cold:** with the banger at room temperature, take a reading with the reference (or use the room temperature), type it into **Reference 1** and press **Capture 1**. Capture stores DabWrong's raw reading and sensor head temperature.
2. **Points 2 and 3, hot:** heat the banger to two temperatures at least 40 °C apart and below the sensor's limit, for example 200 and 260 °C (about 275 °C is the most at a GY-906-DCI's usual gain). Let each settle for about a minute (on newer firmware the page shows Steady when it has, and Capture waits for it), type the reference into **Reference 2** or **3**, and press **Capture**. An e-rig's set temperature is its heater, and the quartz can run a little cooler, so the minute matters.
3. The card shows each point, what DabWrong shows now and what it would show after the change. Press the Apply button it offers. Nothing on DabWrong changes until you press one.
4. Next session, check a reading or two against the reference, then press **Clear points**.

Keep every point below the sensor's limit: about 275 °C on a GY-906-DCI at its usual gain, where its reading stops (see [troubleshooting](troubleshooting.md)). Capture refuses a reading at that limit, and a point already taken there makes the card say **Retake points** with nothing to apply.

With more than one DabWrong, each one's Calibrate page captures for that device. The points are shared, so capturing on one device clears points taken on another, and the Apply buttons set the device the points came from.

How it works it out:

- It applies the firmware's own emissivity correction to the raw readings you captured, so the result doesn't depend on what the settings were when you took the points. That is the Reading before calibration sensor on newer firmware.
- With firmware that has Temperature gain, and two or more points at least 40 °C apart, it fits a straight line through them: shown = reading before calibration × gain + offset. It suggests that gain (rounded to 0.001, within 0.800 to 1.200) and offset (rounded to 0.5 °C) when the line fits better than an offset alone. A cold point and a hot point give the gain the most to go on.
- With one point, or points whose gap stays the same, it suggests an offset: the average gap, rounded to the firmware's 0.5 °C step.
- On firmware without gain, with two or three points whose gap changes by more than 3 °C, it tries every emissivity from 0.50 to 1.00 in 0.01 steps, picks the one that makes the gaps most even, and suggests it with its matching offset.
- If even the best fit leaves the points more than a few degrees apart, the card says so. Retake the odd one out after letting the banger settle.

### By hand

1. Take paired readings (DabWrong and the reference) at room temperature and at two hot points, for example 200 and 260 °C, below the GY-906-DCI's 280 °C limit.
2. **If the gap is the same at every point**, set Temperature offset to the reference minus DabWrong.
3. **If the gap grows as it gets hotter**, change Emissivity first. Lower emissivity makes DabWrong read higher. Adjust in 0.02 steps, then fix any remaining constant gap with the offset.
4. **For a straight-line fit across a cold and a hot point**, use Temperature gain with the offset: Surface temperature = Reading before calibration × gain + offset. With a reading at room temperature and one or more hot ones (skip any taken while Reading at sensor limit is on), the gain is the slope between them and the offset what's left, so it reads right when hot without pushing room temperature below zero. Gain 1.000 changes nothing.
4. Repeat one session to confirm.

Use Raw sensor reading to see what the sensor reports before any correction.

## Things that throw readings off

- Reclaim or residue on the banger floor (clean quartz reads truest).
- A dirty lens: wipe it with isopropyl alcohol.
- Moving the sensor or changing bangers: recalibrate.
- Opaque or frosted quartz: may need a different emissivity than clear.
