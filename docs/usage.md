# Everyday use

1. Heat the banger as usual.
2. Watch the grid or the screen, or wait for your phone.
3. Dab when the Atom Matrix's grid flashes green, or the AtomS3 or StickC Plus screen flashes white (green in the AtomS3's Classic layout).
4. With the dunk alarm on, clean the banger when the grid or the screen turns cyan.

## The LED grid

This is the Atom Matrix. The README shows the [AtomS3](../README.md#prefer-a-screen-use-an-atoms3) and [StickC Plus](../README.md#got-an-m5stickc-plus) screens.

| Grid | Meaning |
| --- | --- |
| Dim centre dot | powered and idle (below 60 °C) |
| Blue bar filling from the bottom | heating toward the ready window |
| Red bar emptying | too hot, cooling down |
| Amber bar | less than 15 °C above the ready window |
| Solid green | inside the ready window |
| Flashing green | just became ready (the alert) |
| Flashing cyan | dunk alarm: time to clean |
| Top corners blinking purple | sensor body above 70 °C; move it further away or shade it |
| Top centre LED blinking white every 2 seconds | Demo mode is on: the readings are simulated |
| Numbers scrolling across | the temperature of the profile you just picked with the button, in its colour: green Low, orange Medium, red High |
| 1, 2 or 3 dots across the middle row | which profile that is, in the same colour |
| A white house outline | you picked the Household profile |
| White numbers scrolling past, over and over | the Household profile's live reading, in whole degrees |
| The same number again and again | edit mode: tap to add 5 °C, double-tap to take 5 °C off |

## The button

Press the whole face of the Atom Matrix.

- **Single click:** picks the next profile: Low, then Medium, then High, then [Household](#household-profile), then Low again. A dab profile's temperature becomes your Target temperature straight away. There's nothing to start: DabWrong always watches for the target, so the ready alert comes as soon as the banger reaches it (on the way down after the heat soak, with Alert when on Cooling down). The temperature shows at once and scrolls across the grid (about a second), then 1, 2 or 3 dots across the middle row show which profile it is for 2 more seconds. Low is green, Medium orange and High red. The buzzer gives one short beep that is higher for each step up: Low, Medium, High, Household.
- **Double click:** the same as two clicks, so it moves on two profiles.
- **Hold 1 to 3 seconds:** edits the profile on show. Its temperature keeps showing in its colour. Tap to add 5 °C, double-tap to take 5 °C off, and hold again for a second or more to finish (or leave it 20 seconds). The new temperature is saved straight away, the same as changing the setting in Home Assistant. If it's the profile that's picked, your Target temperature changes with it.
- **Single click during an alert:** stops the ready flash, the dunk flash and the buzzer, and leaves the profile alone.
- **Hold about 5 seconds:** turns the buzzer on or off (while editing, it finishes editing instead).

| Profile | Starts at | Setting in Home Assistant |
| --- | --- | --- |
| Low | 230 °C | Low profile |
| Medium | 260 °C | Medium profile |
| High | 300 °C | High profile |
| Household | no target | Household emissivity |

Change the three temperatures on the device (hold the button) or in Home Assistant (on the device page under Configuration) to suit your banger and your calibration. The ready window and alerts stay as you set them. Picking a profile is the same as typing its temperature into Target temperature, so Home Assistant and the dashboard follow it. Profile in Home Assistant shows the one picked on the device, and choosing one there picks it on the device too. After a restart the target goes back to the picked profile's temperature.

On the M5StickC Plus, button A (the big one under the screen) does all of this. Button B on the side turns the buzzer on or off straight away, and the screen shows Muted along the bottom while it's off. Every click of button A acts as soon as you let go, so each click moves on one profile with its own beep however fast you press; there's no double click. While you edit a profile, tap button A to add 5 °C and press button B to take 5 °C off. Hold button B for one to five seconds to turn the screen 180°, so it reads the right way up when the stick is mounted upside down; it stays that way after a restart. Flip screen in Home Assistant does the same.

On the M5StickC Plus and the AtomS3, the first click only shows the profile in use, with "Press again to change", and changes nothing. Clicks while it's on show (4 seconds) pick the next profile. Clicks that stop an alert, and taps while editing, work as above.

While you calibrate, the StickC and the AtomS3 say "Steady" on the screen once the reading has held within 3 °C for 30 seconds, which is the moment to take a point.

On the Atoms, a single click waits a moment before it acts, to tell it apart from a double tap in edit mode. The profile dots need LED alerts on; the beep needs the buzzer.

## Sounds

With a buzzer (built into the StickC Plus, optional on the Atoms), each sound is short and means one thing:

| Sound | When |
| --- | --- |
| One beep, higher for each profile | you pick Low, Medium, High or Household |
| A quick rising chirp | a heat-up starts (the reading climbs past the idle point) |
| Three short high beeps | stop the torch, from the heat soak coach |
| A rising jingle with a high finish | ready |
| A soft falling three-note tone | it has cooled out of the bottom of the ready window |
| Two falling "bloops" | the dunk alarm, if it's on |
| A low, wobbling double buzz | the sensor stops answering (once each time, about 3 seconds in, while it resets itself) |
| A tiny click | the StickC's screen layout changes |
| Two notes up, or two down | the buzzer goes on, or off (StickC button B) |

**Buzzer** in Home Assistant turns them all off, **Buzzer volume** (10 to 100 %, 80 % to start) sets how loud, and **Try a sound** plays any of them so you can hear them. Something you press always plays at once; the heating and cooled sounds don't cut off an alert that's still playing.

## The Ready in countdown

After the heat soak, while the banger cools down toward the ready window, the AtomS3 and StickC Plus screens show "Ready in 20 s" and the Ready in sensor in Home Assistant gives the same. It counts to the ready alert itself: the time to cool into the window plus the Hold at target.

A hot banger cools fast at first and slower as it gets closer to room temperature, following Newton's law of cooling. Each second the device fits that curve to the readings it has just taken, so the countdown gets sharper as the banger cools. Right at the peak, before there are enough readings, it uses your banger's cooling time, which it learns by itself: every cool-down that reaches the ready window (8 seconds or longer, not in demo mode) updates the Banger cooling time setting. The first one replaces the starting guess of 125 s, and later ones move it part of the way, so one odd session doesn't throw it off.

- **Banger cooling time** (Home Assistant, Configuration): what it has learned, in seconds. A bigger, thicker banger cools more slowly and has a longer time. You can set it by hand.
- **Relearn banger cooling**: starts the learning over, for a new banger or a new spot for the sensor.

How close it is: replayed on four cool-downs from a real StickC Plus, the countdown was typically within a second (0.8 s) and within 4 seconds 9 times in 10, against 1.4 s and 9 s for the straight-line estimate the firmware used before. Those were short stretches, so expect it to improve as it learns your banger. The countdown shows whole seconds up to a minute and steps of 5 seconds further off, and never ticks up by a second from noise.

## Heat soak coach

If you heat the banger well past your target and let it cool down to it (Alert when on Cooling down), the coach tells you when it has soaked long enough to stop the torch. Heating past the target and holding it there warms the whole piece of quartz, not just the surface the sensor sees, so it then cools slowly and evenly and stays at the target longer.

1. Torch the banger. On the AtomS3 and StickC Plus the top line reads Soaking once it's over the soak line (your target plus **Soak above target**, 40 °C to start), and the line under the temperature counts the seconds, "Soak 6 of 10 s".
2. Once it has been over the line for **Soak time** (10 seconds to start), the screen flashes purple with STOP TORCH, the buzzer plays the stop-torch sound and Home Assistant gets an `esphome.dab_soaked` event. The Atom Matrix grid flashes purple.
3. Take the torch away. As soon as it starts to cool the cue gives way to the usual countdown, "Ready in 30 s", and the ready alert comes when it reaches the target.

A second only counts when two readings in a row are over the line, so the torch's flame drifting into view for a moment doesn't count. If you stop early, Heat soak in Home Assistant reads Short soak; put the torch back on and the seconds already soaked still count. The next heat-up starts afresh once it has cooled below the ready window. The soak line never goes above 360 °C, so a sensor that tops out near 370 °C can still reach it.

The starting values come from the first heat-ups on a StickC Plus with a 5° GY-906-DCI at lowered gain, aimed at a quartz banger with a 290 °C target: a well-soaked heat-up stayed over 330 °C for close to a minute and cooled at about 2 °C a second, and a 37 second test that only reached 334 °C cooled at about 5 °C a second. Change Soak above target and Soak time to suit your banger and torch. Turn Heat soak coach off if you dab on the way up.

## Household profile

Household is the fourth profile, after High: a plain thermometer for things around the house, such as a baby's bath, a pan of oil, the fridge, a radiator or a sore knee. Click to it as you would any profile (or pick Household under Profile in Home Assistant).

- **What it shows:** the live reading and nothing else. The StickC Plus and the AtomS3 show it to a tenth of a degree up to 99.9 °C ("36.6°") and in whole degrees past that, with HOUSEHOLD at the top, the Household emissivity underneath and "Steady" once it holds still. Any screen layout gives the same plain screen. The Atom Matrix scrolls the reading past in white, over and over.
- **What it leaves out:** no target, ready window, Hold at target, alerts, heat soak coach, Ready in countdown, dunk alarm or heating and cooling sounds. State reads Household, so the phone alert never fires and the [session log](home-assistant.md#session-log) doesn't count it (picking Household during a session ends that session). The banger cooling time isn't learned from it.
- **What it keeps:** your Target temperature and the three dab profiles, untouched for when you click back to Low. The calibration (Temperature gain and offset) still applies, and so do the sensor reset, Sensor hot and the "+" at the sensor's limit.
- **Emissivity:** set **Household emissivity** in Home Assistant (Configuration, or the dashboard while Household is picked) to the surface you point it at. 0.95 suits skin, food, water, paint, wood, fabric, paper and plastic. Shiny metal (a stainless pan, foil) reflects the room and reads far too low on any IR thermometer: stick a strip of masking tape to it and read the tape. Household emissivity scales your banger's Emissivity, which was calibrated on quartz, so a DCI sensor with its gain lowered (its Emissivity near 0.53) still reads true: it uses Emissivity x Household emissivity / 0.95.
- **Aim:** the 5° sensor reads a spot about a twelfth of the distance across (1 cm at 12 cm), so hold it close to small things. It reads the surface, not the inside: stir a drink or a bath first.
- **Not a medical thermometer:** use it for a rough idea, not to check a fever.

Hold the button on Household to edit its emissivity, the same way as a profile's temperature: tap to add 0.01, double-tap (StickC Plus: button B) to take 0.01 off, and hold again to finish (or leave it 20 seconds). The StickC Plus and the AtomS3 show EMISSIVITY and the value; the Atom Matrix scrolls it in hundredths in white (95 for 0.95). It stays between 0.50 and 1.00 and is saved straight away, the same as changing Household emissivity in Home Assistant. Calibrate in a dab profile, as before.

## Demo mode

Demo mode lets you try DabWrong before the sensor is fitted, or show someone how it works without a torch. Turn on **Demo mode** in Home Assistant (on the device page under Configuration, or in the dashboard's Settings). The device then plays a simulated session through the same logic as a real one, so the grid, the State, the ready and dunk alerts, the buzzer and the dashboard all behave as they would with a real banger.

One cycle takes about 3 minutes and repeats until you turn it off:

1. Heat-up from room temperature to well past the ready window (about 20 seconds): blue bar, a moment of green, then red.
2. A few seconds at the peak (with the heat soak coach on, until its stop-torch cue, up to 30 seconds), then cooling toward your target: red, amber, then the ready alert.
3. 20 seconds holding in the ready window: solid green.
4. Cooling back to room temperature (about 1.5 minutes): blue, the dunk alarm if it's on, then idle.
5. 10 seconds idle, then the next cycle.

The curve follows your Target temperature and Ready window, so change them while it runs to see the effect. Emissivity and Temperature offset don't apply to simulated readings, and Raw sensor reading isn't updated, so don't calibrate in demo mode.

Demo readings are marked so they're never mistaken for real ones:

- The top centre LED of the grid blinks white every 2 seconds. On the AtomS3 the line under the temperature reads "Demo target" in cyan.
- The dashboard shows a "Demo mode, readings are simulated" banner.
- The `esphome.dab_ready` and `esphome.dab_dunk` events carry `demo: "true"`. The [alerts blueprint](home-assistant.md#alerts) adds "(demo)" to their message, or skips them if you turn off Alert during demo mode, and the plain YAML automation adds "(demo)".

Demo mode is always off after a restart. It needs no sensor; if one is fitted, its readings are ignored until you turn demo off. The simulated temperatures do go into Home Assistant's history like real ones, but the [session log](home-assistant.md#session-log) skips them.

## Care

- Wipe the lens with isopropyl alcohol on a cotton bud when readings drift.
- Cap the sensor tube between sessions.
- Keep the board itself away from the torch and the rig.
