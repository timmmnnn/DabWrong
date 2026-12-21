# Home Assistant setup

Everything is set from Home Assistant. The device keeps its settings in flash, so it works the same away from Wi-Fi.

## Settings

| Setting | Range | Default | What it does |
| --- | --- | --- | --- |
| Target temperature | 90 to 370 °C | 250 °C | the temperature you want to dab at |
| Ready window (plus or minus) | 2 to 30 °C | 8 °C | how close counts as ready |
| Hold at target before ready | 0 to 15 s | 3 s | how long the reading has to stay in the ready window before it counts as Ready and the alert sounds, so a quick pass through doesn't count; 0 counts it at once |
| Alert when | Cooling down, Heating up, Both | Cooling down | which direction triggers the ready alert |
| Heat soak coach | on or off | on | says when to stop the torch once the banger has soaked long enough; see [usage](usage.md#heat-soak-coach) |
| Soak above target | 0 to 100 °C | 40 °C | the soak line: how far past the target the banger has to be heated (never above 360 °C) |
| Soak time | 0 to 60 s | 10 s | how long it has to stay over the soak line before the stop-torch cue; 0 cues as soon as it gets there |
| Emissivity | 0.50 to 1.00 | 0.95 | surface correction for quartz; see calibration |
| Temperature offset | −40 to 40 °C | 0 | added to every reading; see calibration |
| Dunk alarm | on or off | off | alarm when the banger cools to cleaning temperature |
| Dunk alarm temperature | 60 to 200 °C | 120 °C | when the dunk alarm fires |
| LED brightness | 10 to 100 % | 60 % | grid brightness |
| Low profile, Medium profile, High profile | 90 to 370 °C | 230, 260 and 300 °C | the temperatures the button on the device picks from, also editable on the device by holding the button; see [usage](usage.md#the-button) |
| LED alerts | on or off | on | the grid at all |
| Buzzer | on or off | on | sound on the device, if a buzzer is fitted |
| Buzzer volume | 10 to 100 % | 80 % | how loud the buzzer is |
| Try a sound | select | | plays one of the device's sounds; see [usage](usage.md#sounds) |
| Test alert | button | | plays the ready alert to check the grid, buzzer and automation |
| Demo mode | on or off | off, and off after every restart | plays a simulated session in place of the sensor; see [usage](usage.md#demo-mode) |
| Reset sensor | button | | resets the sensor by hand, the same way the device does by itself when the sensor stops answering (diagnostic); see [troubleshooting](troubleshooting.md#the-sensor-stops-answering) |

## Readouts

| Entity | What it shows |
| --- | --- |
| Surface temperature | corrected banger temperature, once a second |
| State | Idle, Below target, Ready or Too hot |
| At target | on while Ready: inside the ready window, after the hold |
| Heat soak | Idle, Heating, Soaking, Stop torch, Soaked or Short soak (cooled before the soak time was up) |
| Time over soak line | seconds over the soak line in this heat-up, or the last one |
| Sensor head too hot | on when the sensor body passes 70 °C |
| Raw sensor reading | the uncorrected reading, for calibration (diagnostic) |
| Sensor not answering | on when the sensor hasn't given a reading for 3 seconds; the device resets it by itself, and this turns off once it answers again |
| Sensor resets | how many times the device has reset the sensor since it started (diagnostic) |

## Events

| Event | When | Data |
| --- | --- | --- |
| `esphome.dab_ready` | the banger reaches the ready window in the chosen direction | `temperature`, `demo` |
| `esphome.dab_dunk` | the banger cools to the dunk temperature after a session, once | `temperature`, `demo` |
| `esphome.dab_sensor` | the sensor still isn't answering 30 seconds after it stopped, once each time | `resets` (how many resets it has tried so far) |
| `esphome.dab_soaked` | the heat soak coach's stop-torch cue, once per heat-up | `temperature`, `seconds` (time over the soak line), `demo` |
| `esphome.dab_profile` | a profile is picked, on the device or with Profile in Home Assistant, and sets the target | `profile` (Low, Medium or High), `target` |

`demo` is `"true"` when the event came from [demo mode](usage.md#demo-mode), otherwise `"false"`. Add a condition on it to keep demo runs out of an automation.

## Session log

[homeassistant/packages/dabwrong_sessions.yaml](../homeassistant/packages/dabwrong_sessions.yaml) records each session from the entities above, so the device needs no changes. It's made from Home Assistant's own helpers, automations and template sensors, so nothing needs installing from outside, and it never changes a setting on DabWrong.

| Recorded | What it means |
| --- | --- |
| Start | when the banger passed 60 °C and State left Idle |
| Time to ready | from the start to the moment it entered the ready window in your *Alert when* direction, the same moment the grid flashes green. A quick pass through the window the other way, such as while torching, doesn't count. Empty if it never got there. |
| Peak | the highest surface temperature. The sensor reads up to 380 °C, so a freshly torched banger often shows about that. |
| Time in window | the total time it spent inside the ready window |
| Length | from the start until it cooled back below 60 °C |
| Target | the target temperature when the session ended |

A session ends when State has been Idle for 30 seconds, or when DabWrong has been unavailable for 15 minutes (unplugged mid-session). Sessions shorter than a minute are dropped, so a stray warm reading isn't logged. Demo mode runs are never logged, and turning Demo mode on during a real session ends and logs that session at that moment. Home Assistant only sees sessions while DabWrong is connected to it; away from Wi-Fi the grid still works but nothing is logged.

| Entity | What it shows |
| --- | --- |
| `sensor.dabwrong_last_session` | when the last session started, with its values and the 20 most recent sessions as attributes |
| `sensor.dabwrong_last_session_time_to_ready`, `_peak`, `_time_in_window`, `_length` | one number per session, kept in Home Assistant's long-term statistics for good |
| `sensor.dabwrong_sessions_today`, `sensor.dabwrong_sessions_last_7_days` | counts from the recent sessions list |
| `sensor.dabwrong_average_peak_last_7_days`, `sensor.dabwrong_average_time_to_ready_last_7_days`, `sensor.dabwrong_reached_ready_last_7_days` | the weekly summary: average peak, average time to ready (sessions that never got there left out) and the share of sessions that reached ready, over the same last 7 days as the count |
| `input_boolean.dabwrong_session_active` and the `..._session_` helpers | the session in progress; the automations fill these in |
| `script.dabwrong_session_finish` | ends and logs the session in progress, if one ever doesn't end on its own |
| `script.dabwrong_session_clear_history` | empties the recent sessions list and the count; the long-term statistics stay |

Each finished session also fires a `dabwrong_session_logged` event with the same values, if you want an automation of your own, such as a note to your phone with the session summary.

The dashboard's Sessions section shows a session while it runs, the last session's numbers, a weekly summary (once a session has been logged in the last 7 days), the ten most recent sessions as a table and a 30-day trend of time to ready and time in the window. The trend uses Home Assistant's daily averages, and a day with no session carries the last value forward, so read it as a trend rather than a per-session list.

To install it, once:

1. In `configuration.yaml`, add the line below. If you already have a `homeassistant:` block, add just the `packages:` line to it. If you set this up for another DabWrong package, skip this step.
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
2. Copy the file to `/config/packages/dabwrong_sessions.yaml`, making the `packages` folder if it isn't there.
3. Developer tools > YAML > Check configuration, then restart Home Assistant.

## Alerts

The DabWrong alerts blueprint turns the ready and dunk events into phone notifications, speaker announcements or anything else you like. Press the button to add it to your Home Assistant:

[![Open your Home Assistant instance and show the blueprint import dialog with the DabWrong alerts blueprint](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fraw.githubusercontent.com%2Ftimmmnnn%2FDabWrong%2Fmain%2Fhomeassistant%2Fblueprints%2Fautomation%2Fdabwrong%2Fdabwrong_alerts.yaml)

Then Settings > Automations & scenes > Blueprints > DabWrong alerts > Create automation, pick your DabWrong and where the alerts go, and save. It needs Home Assistant 2024.10 or later.

| Setting | What it does |
| --- | --- |
| DabWrong device | the DabWrong whose alerts this automation sends; only its events count, so two DabWrongs can each have their own |
| Alert on | Ready, Dunk and Sensor not answering (new automations get all three). The dunk alert also needs Dunk alarm turned on for the device. The sensor alert comes when the sensor is still silent 30 seconds after it stopped answering, so the device's own resets haven't fixed it |
| Alert on | Ready, Dunk or both (default both). The dunk alert also needs Dunk alarm turned on for the device |
| Mute switch | optional toggle helper; while it's on, no alerts are sent. Put it on your dashboard to silence the phone without touching the device |
| Alert during demo mode | on (default): demo alerts come through with "(demo)" added. Off: they're skipped |
| Phones | phones and tablets with the Home Assistant Companion app |
| Other notify actions | any other notify action, typed in full, such as `notify.family` for a notify group |
| Speakers and Text-to-speech engine | reads the message out on the speakers you pick; skipped without an engine |
| Ready message, Dunk message | the text sent; `{temperature}` becomes the temperature in °C, `{setting}` the profile and target (such as "Medium profile, 290 °C", or "Target 295 °C" when the target isn't one of the profiles) and `{target}` the target in °C. Defaults: "Banger ready. {setting}, reading {temperature} °C" and "Time to clean the banger at {temperature} °C" |
| Ready message, Dunk message | the text sent; `{temperature}` becomes the temperature in °C. Defaults: "Banger ready at {temperature} °C" and "Time to clean the banger at {temperature} °C" |
| Sensor message | the text sent when the sensor isn't answering. Default: "DabWrong's sensor isn't answering. Check the cable, or turn the device off and on." |
| Phone notification title | optional title on phone and notify alerts |
| More actions | anything else to do on an alert, such as flashing a light. Templates can use `alert` (`ready`, `dunk` or `sensor`), `temperature`, `demo` and `message` |

Phones, notify actions, speakers and more actions run side by side, so if one of them fails, the automation's trace shows the error and the others still go out.

To install it by hand instead, copy [homeassistant/blueprints/automation/dabwrong/dabwrong_alerts.yaml](../homeassistant/blueprints/automation/dabwrong/dabwrong_alerts.yaml) to `/config/blueprints/automation/dabwrong/dabwrong_alerts.yaml`, then Developer tools > YAML > Automations to reload.

### Plain YAML instead

If you'd rather not use a blueprint, [homeassistant/automations.yaml](../homeassistant/automations.yaml) does the same for one phone. Paste it into a new automation in YAML mode and change `notify.mobile_app_your_phone` to your own notify action, or to a TTS or speaker announcement. It alerts for every DabWrong you have, and the ready alert names the profile and target of the one that sent it. To mute it from a dashboard, make a toggle helper named DabWrong mute phone alerts (`input_boolean.dabwrong_mute_phone_alerts`).

The ready alert comes from the device itself, at the moment it beeps and flashes, so it follows the device's Alert when setting (Cooling down sends it after the heat soak, once the banger cools into the ready window) and Hold at target. The device's Test alert button sends one too, which is a quick way to check the phone side.

## Dashboard

[homeassistant/dashboard.yaml](../homeassistant/dashboard.yaml) is a full DabWrong dashboard built from Home Assistant's own cards, so nothing needs installing. It works with every board. The main page is laid out in the order you use it:

- **Now:** gauge, a purple Soaked, stop the torch banner while the heat soak coach says so (newer firmware), a green banner while it's ready, a Ready in countdown while it cools after a heat soak (newer firmware), state and target. A note shows while the device is offline, and a warning while the reading is stuck at the sensor's limit (about 280 °C on a GY-906-DCI at its usual gain; the card works out the figure from your settings).
- **Target and profiles:** the target, the profile the device's button has picked (newer firmware; picking one here sets the target too), the Low, Medium and High temperatures the device's button picks, and Hold at target before ready (newer firmware), with a note when the target is close to what the sensor can read. That note shows above 275 °C; raise its `above` to about 360 if you've lowered the sensor chip's gain.
- **Heat soak:** what the [heat soak coach](usage.md#heat-soak-coach) is doing, the seconds over the soak line, the soak line in °C for your target, and the coach's switch, Soak above target and Soak time (newer firmware; hidden without it).
- **Alerts:** alert direction, ready window, buzzer, test alert and dunk alarm.
- **Device:** a Calibrate button, the sensor chip's own temperature and how fast it's warming (newer firmware), then battery and charging (StickC Plus), brightness, the LEDs or screen, screen timeout, screen layout, flip screen and power off (StickC Plus), a Battery saving group with Dim screen after, Power off when idle, Wi-Fi power saving, the three screen-off savings and the battery and USB draw (StickC Plus, see [stickc-battery.md](stickc-battery.md)), and demo mode.
- **Last hour:** the temperature against the target.
- **Sessions:** needs the [session log package](#session-log).

**Calibrate** opens a page of its own (a subview, with a back arrow), so the whole calibration fits on one phone screen: the shown, raw and sensor head readings at the top, a Still settling or Steady cue (newer firmware), the steps, a Reference and Capture row for each point, the result with what to apply, and the Gain, Offset and Emissivity settings it changes. It needs the [calibration package](#calibration-package). Without it, the page still has the manual controls.

Cards for entities your board or firmware doesn't have stay hidden, so the same file works for an Atom Matrix, an AtomS3 and a StickC Plus. The Gain card and the Apply gain and offset button need firmware with Temperature gain.

![DabWrong dashboard preview](images/dashboard-preview.png)

The preview is a mockup with sample values, made before the guided calibration steps were added.

To add it: Settings > Dashboards > Add dashboard > New dashboard from scratch, name it DabWrong, open it, then the pencil > three dots > Raw configuration editor, and paste the whole file in. If you name the dashboard something else, change the lines marked `dashboard address` to its address.

### Just one card

```yaml
type: entities
title: DabWrong
entities:
  - entity: sensor.dabwrong_surface_temperature
  - entity: sensor.dabwrong_state
  - entity: number.dabwrong_target_temperature
  - entity: number.dabwrong_ready_window_plus_or_minus
  - entity: select.dabwrong_alert_when
  - entity: switch.dabwrong_dunk_alarm
  - entity: switch.dabwrong_buzzer
```

Entity ids follow the device name. The State text sensor shows up as `sensor.dabwrong_state`. Check the ids under the device page if yours differ, and search and replace `dabwrong_` in the dashboard file if they do.

### More than one DabWrong

Give each device its own name when you install it (for example DabWrong StickC, whose entities then start `dabwrong_stickc_`). Then copy both views (the main page and its Calibrate page). In the copies, change the `dabwrong_` prefix to the other device's, change each view's `path` and the Calibrate button's and `back_path` addresses to match, and on the Calibrate page change `device: dabwrong` and the lines marked `this device` to the same prefix without the trailing `_`. In the calibration package, add the second device's Emissivity, Temperature offset and Temperature gain to the sensor's trigger list.

## Calibration package

[homeassistant/packages/dabwrong_calibration.yaml](../homeassistant/packages/dabwrong_calibration.yaml) adds what the dashboard's guided calibration uses. It's made from Home Assistant's own helpers, a template sensor and scripts, so nothing needs installing from outside.

| Entity | What it does |
| --- | --- |
| `input_number.dabwrong_cal_reference_1` to `_3` | the reference readings you type in |
| `input_number.dabwrong_cal_raw_1` to `_3`, `..._head_1` to `_3` | DabWrong's raw reading and sensor head temperature at each capture |
| `input_text.dabwrong_cal_device` | whose points these are: the entity id prefix of the device they came from |
| `sensor.dabwrong_calibration` | the result: Settings match, Offset change suggested, Gain and offset change suggested, Emissivity change suggested or Retake points (a point taken at the sensor's limit), with the suggested values, the device and a row per point as attributes. `has_gain` says whether the device has Temperature gain |
| `script.dabwrong_cal_capture` | stores the current raw reading and head temperature for point 1, 2 or 3 from the device you name (`device`, default `dabwrong`). It refuses a reading at the sensor's limit or, on firmware with Reading steady, one that's still changing, and clears points from another device first |
| `script.dabwrong_cal_apply_gain` | sets the suggested Temperature gain and its matching offset on the points' device |
| `script.dabwrong_cal_apply_offset` | sets the points' device's Temperature offset to the suggestion |
| `script.dabwrong_cal_apply_emissivity` | sets the suggested emissivity and its matching offset on the points' device |
| `script.dabwrong_cal_clear` | empties the three points |

To install it, once:

1. In `configuration.yaml`, add the line below. If you already have a `homeassistant:` block, add just the `packages:` line to it.
   ```yaml
   homeassistant:
     packages: !include_dir_named packages
   ```
2. Copy the file to `/config/packages/dabwrong_calibration.yaml`, making the `packages` folder if it isn't there.
3. Developer tools > YAML > Check configuration, then restart Home Assistant.

[Placement and calibration](placement-and-calibration.md#guided-in-home-assistant) has the steps and how it works out the numbers.
