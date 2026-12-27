# DabWrong brand

The DabWrong logo, colours, type and voice. Every colour except black and white is an LED colour the firmware already draws, so the brand and the device always match.

## Logo

The tick grid: the Atom Matrix's 5 × 5 face with a green tick lit, beside the wordmark. A thing called Wrong showing a tick is the joke.

| File | Use it for |
| --- | --- |
| `logo/dabwrong-logo.svg` | Light backgrounds: README, docs, print |
| `logo/dabwrong-logo-white.svg` | Dark backgrounds (blue tile, white text) |
| `logo/dabwrong-mark.svg` | Icon, avatar, sticker |
| `logo/dabwrong-mark-blue.svg` | Icon on black or dark grey |
| `logo/dabwrong-mark-512.png`, `-180.png`, `-32.png` | App icon, touch icon, favicon |

The wordmark text is outlined to shapes, so the files need no font installed. Keep clear space around the logo of at least half the tile's width, and don't recolour the tick: it is always ready green.

## Pictures

DabWrong runs on three boards, so a picture of the project as a whole shows all three: Atom Matrix, AtomS3 and M5StickC Plus. One board on its own is fine where the text is about that board. Say when a picture is a render, and which boards have run on real hardware.

## Name

Write it as **DabWrong**: one word, capital D and W. Never "Dab Wrong", "Dabwrong" or "DABWRONG" in text. Use `dabwrong` for the device name, repo, entity ids and file names.

If DabWrong is ever sold rather than shared as a free build, do a trademark check first, since the name plays on a competitor device's name.

## Colour

| Name | Hex | LED (R, G, B) | Means |
| --- | --- | --- | --- |
| Heat blue | `#0A5AFF` | 0, 90, 255 | Heating. The brand colour. |
| Ready green | `#19E05A` | 0, 255, 0 | In the ready window. Nothing else. |
| Nearly amber | `#FF8A00` | 255, 120, 0 | Within 15 °C of the window |
| Too-hot red | `#FF2A1F` | 255, 0, 0 | Above the window |
| Dunk cyan | `#00C8FF` | 0, 200, 255 | Dunk alarm |
| Head purple | `#B400FF` | 180, 0, 255 | The sensor itself is too hot |
| Matrix black | `#121317` | | The Atom body, housing and text |
| Quartz white | `#F4F6F8` | | Page background |

Rough proportions: quartz white 55%, matrix black 25%, heat blue 15%, the signal colours 5%.

- **Green means ready, and nothing else.** No green buttons, links or backgrounds.
- **Signal colours are lights, not text.** Green, amber and cyan fail contrast on white: use them as dots, bars and glows, and write words in black.

## Type

All free from Google Fonts.

- **Unbounded 800:** the wordmark and headings.
- **Figtree:** body text, docs and notifications, 16 to 18 px, sentence case.
- **JetBrains Mono 700:** live readings and settings, so numbers don't jitter as they change.

## Voice

Plain and a little wry, like a mate who built one and is happy to show you. It jokes about itself, never about safety, and always gives the number, with a space before the unit (252 °C).

| Write | Not |
| --- | --- |
| Ready at 252 °C. | Your nail is perfectly primed, legend! |
| The sensor is getting hot. Move it back a centimetre. | ERROR: HEAD_TEMP_EXCEEDED |
| Down to 118 °C. That's your dunk alarm. | Time to dunk, bro. |
| Keep the torch away from the cable and the housing. | Safety jokes, health claims, 420 puns |

## Taglines

- **Named wrong. Reads right.** (main)
- Wait for the green.
- Twenty-five lights. One right temperature.
- Know when it's ready.
