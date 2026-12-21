# Everyday use

1. Heat the banger as usual.
2. Watch the grid, or wait for your phone.
3. Dab when the grid flashes green.
4. With the dunk alarm on, clean the banger when the grid flashes cyan.

## The LED grid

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
| The same number again and again | edit mode: tap to add 5 °C, double-tap to take 5 °C off |

## The button

Press the whole face of the Atom Matrix.

- **Single click:** picks the next temperature profile: Low, then Medium, then High, then Low again, and makes its temperature your Target temperature straight away. There's nothing to start: DabWrong always watches for the target, so the ready alert comes as soon as the banger reaches it (on the way down after the heat soak, with Alert when on Cooling down). The temperature shows at once and scrolls across the grid (about a second), then 1, 2 or 3 dots across the middle row show which profile it is for 2 more seconds. Low is green, Medium orange and High red. The buzzer gives one short beep that is higher for each step up: Low, Medium, High.
- **Double click:** the same as two clicks, so it moves on two profiles.
- **Hold 1 to 3 seconds:** edits the profile on show. Its temperature keeps showing in its colour. Tap to add 5 °C, double-tap to take 5 °C off, and hold again for a second or more to finish (or leave it 20 seconds). The new temperature is saved straight away, the same as changing the setting in Home Assistant. If it's the profile that's picked, your Target temperature changes with it.
- **Single click during an alert:** stops the ready flash, the dunk flash and the buzzer, and leaves the profile alone.
- **Hold about 5 seconds:** turns the buzzer on or off (while editing, it finishes editing instead).

| Profile | Starts at | Setting in Home Assistant |
| --- | --- | --- |
| Low | 230 °C | Low profile |
| Medium | 260 °C | Medium profile |
| High | 300 °C | High profile |

Change the three temperatures on the device (hold the button) or in Home Assistant (on the device page under Configuration) to suit your banger and your calibration. The ready window and alerts stay as you set them. Picking a profile is the same as typing its temperature into Target temperature, so Home Assistant and the dashboard follow it. Profile in Home Assistant shows the one picked on the device, and choosing one there picks it on the device too. After a restart the target goes back to the picked profile's temperature.

On the M5StickC Plus, button A (the big one under the screen) does all of this. Button B on the side turns the buzzer on or off straight away, and the screen shows Muted along the bottom while it's off. Hold button B for one to five seconds to turn the screen 180°, so it reads the right way up when the stick is mounted upside down; it stays that way after a restart. Flip screen in Home Assistant does the same.

While you calibrate, the StickC says "Steady" near the bottom of the screen once the reading has held within 3 °C for 30 seconds, which is the moment to take a point.

A single click waits a moment before it acts, to tell it apart from a double tap in edit mode. The profile dots need LED alerts on; the beep needs the buzzer.

## Sounds

With a buzzer (built into the StickC Plus, optional on the Atoms), each sound is short and means one thing:

| Sound | When |
| --- | --- |
| One beep, higher for each profile | you pick Low, Medium or High |
| A quick rising chirp | a heat-up starts (the reading climbs past the idle point) |
| Three short high beeps | stop the torch, from the heat soak coach (firmware with the coach) |
| A rising jingle with a high finish | ready |
| A soft falling three-note tone | it has cooled out of the bottom of the ready window |
| Two falling "bloops" | the dunk alarm, if it's on |
| A low, wobbling double buzz | the sensor isn't answering (firmware with the sensor reset) |
| A tiny click | the StickC's screen layout changes |
| Two notes up, or two down | the buzzer goes on, or off (StickC button B) |

**Buzzer** in Home Assistant turns them all off, **Buzzer volume** (10 to 100 %, 80 % to start) sets how loud, and **Try a sound** plays any of them so you can hear them. Something you press always plays at once; the heating and cooled sounds don't cut off an alert that's still playing.

## Demo mode

Demo mode lets you try DabWrong before the sensor is fitted, or show someone how it works without a torch. Turn on **Demo mode** in Home Assistant (on the device page under Configuration, or in the dashboard's Settings). The device then plays a simulated session through the same logic as a real one, so the grid, the State, the ready and dunk alerts, the buzzer and the dashboard all behave as they would with a real banger.

One cycle takes about 3 minutes and repeats until you turn it off:

1. Heat-up from room temperature to well past the ready window (about 20 seconds): blue bar, a moment of green, then red.
2. A few seconds at the peak, then cooling toward your target: red, amber, then the ready alert.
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
- Keep the Atom Matrix itself away from the torch and the rig.
