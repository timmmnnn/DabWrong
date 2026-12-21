# Making the StickC Plus battery last

The M5StickC Plus has a small battery (about 120 mAh). On 21 December 2026 one ran about 1.5 hours off the charger with the old firmware, from 4.05 V to switching itself off at 3.1 V.

## What it draws

Measured on that StickC Plus 1.1 with the firmware's own USB current and Battery current readings (10-second averages, which move by up to 10 mA either way, so treat these as rough):

| What it's doing | Current |
| --- | --- |
| Screen on, on battery | about 95 mA |
| Screen on, plugged in (USB side) | about 50 to 70 mA |
| Screen off, plugged in, old firmware | about 43 mA |
| Screen off, plugged in, Wi-Fi power saving High | about 44 mA: no real change |
| Screen off, plugged in, Slow CPU while screen is off | about 29 mA: a third less |
| Screen off, on battery, all the savings on | about 34 mA |

So a full charge lasts about 1.2 hours with the screen on the whole time, and about 3.5 hours with the screen off and the savings on. The screen being on is the biggest cost, so a short Screen timeout matters most.

Panel sleep and slower readings weren't measured on their own; they're small and safe, so they're on.

## The settings

All are in Home Assistant under the StickC's configuration.

| Setting | Default | What it does |
| --- | --- | --- |
| Screen timeout | 2 min | the screen goes dark after this long with nothing happening |
| Dim screen after | 30 s | the screen drops to 30% brightness after this long with nothing happening (0 = never) |
| Slow CPU while screen is off | on | 80 MHz instead of 240 MHz while the screen is dark |
| Sleep screen panel when off | on | puts the screen's controller to sleep, not just its light |
| Slower readings while screen is off | on | one reading a second instead of four |
| Wi-Fi power saving | Light | High made no measurable difference and makes Home Assistant slower to reach the device |
| Power off when idle | 0 (never) | after the screen has been dark this many minutes on battery, the StickC turns itself off. Press the power button to turn it on again. Never while plugged in |

None of these apply while the banger is hot, an alert is on or you're using the buttons: heat wakes the screen and puts everything back to full speed, so the ready alert, the countdown and the profiles work as before.

## Readings

- **USB current:** what it draws from USB while plugged in.
- **Battery current:** what it draws from the battery; positive while it drains.
- **Wake screen:** a button that lights the screen from Home Assistant.

For runtime, divide the battery's capacity (about 120 mAh) by Battery current.
