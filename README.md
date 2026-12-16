# Matrixinator

Firmware that turns a **Guition ESP32-S3-4848S040** (4" 480×480 touch screen, the board openHASP calls
`esp32-s3-4848s040_16MB`) into a screen that shows an LED matrix.

It looks like WLED to Signinator: `/json/info` reports a 2D matrix (32×32 by default), `/json/state` takes `on`/`bri`,
and pixels arrive as **DDP on UDP 4048**. Each LED is drawn as a round dot; the backlight follows the brightness.

- **Wi-Fi setup**: right after flashing from Lickety Split (Improv over USB), or join the `Matrixinator-XXXX` hotspot and open http://192.168.4.1.
- **Settings page** at `http://<ip>/`: matrix size, unlit-LED dots, backlight range, Wi-Fi, host name.
- **Updates**: `POST /update` (multipart, same as WLED), from the settings page or Lickety Split.
- **Tap the screen**: shows the song Signinator is playing, the IP and the frame rate.
- Extra endpoint: `POST /api/overlay {"title","artist"}` (Signinator sends it).

## Clock

**Screen mode** on the settings page:

- **Auto**: Signinator's pictures; dark when it sends nothing.
- **Auto (with clock)** (default): Signinator's pictures; when it sends nothing, an art deco analog clock during the
  clock's hours (default 5:00 to 22:30). At night: off or dimmed (see below).
- **Clock only**: the clock during its hours, pictures ignored.

Faces: **Gatsby** (black and gold sunburst), **Skyline** (steel, a crown of stepped triangles), **Ivory** (cream,
black chapter ring, jade), **Midnight** (navy and silver, quiet at night), **Grandfather** (silvered chapter ring
with Roman numerals, brass corners with scrollwork); holiday faces that count down to their day: **New Year**
(fireworks, confetti, gold stars), **Valentine's** (hearts, heart-tipped hands), **St. Patrick's** (shamrocks, gold
coins), **Easter** (painted eggs, daisies, a pastel bezel), **July 4th** (stars, fireworks, a red and white bezel),
**Halloween** (jack-o'-lanterns, bats, a pumpkin glow), **Thanksgiving** (autumn leaves, copper), **Christmas**
(candy-cane hands, ornaments), **Advent** (24 doors that open through December, the time as digits) and
**12 Days** (the song from Christmas Day to January 5: each day adds its gift, drawn with its count); and three
digital ones with the date, weather and moon: **Digital** (seven segments in any colour: a 70s stereo's green-blue
by default, or red for an old alarm clock), **Nixie** (glowing tubes) and **Flip** (flip-clock cards).
The **Flip** face flips: when the minute turns, the top half of each changed card folds down and the new bottom
half falls into place. **Chimes** (off, on the hour, or on the hour and the quarters; day hours only): rings of
light from the middle in the face's colour, one at :15, two at :30, three at :45, and on the hour four then one
strong ring for each hour. Test buttons on the settings page (or `POST /api/clock {"test":"chime15"}`, `chime30`,
`chime45`, `chime00`, `flip`) show them on the screen.
**Holiday faces by themselves** (on by default): each holiday has a face and a length ending on its day (Christmas
and Advent end on Christmas Eve, the 12 Days on Jan 5): *just the holiday* (Advent Dec 1-24, 12 Days Dec 25 to
Jan 5, New Year's Eve and Day, the others the day itself), 1-3 weeks or 1-3 months before, or right after the
holiday before. By default 2 weeks, Christmas right after Thanksgiving, Advent, 12 Days and New Year just the
holiday. One inside another wins (Advent in Christmas, New Year in the 12 Days); other overlaps: the one whose day
comes first, then the next from the day after (Easter after St. Patrick's). Easter and Thanksgiving are worked
out for each year. The settings page lists the coming holidays with their dates, a face picker (or *Your face* to
skip one) and the length for each. `GET /api/clock` gives `faceNow` and `holidays`; `POST /api/clock` takes
`{"autoFaces":false}`, `{"holidayFaces":[...]}` (a face number per holiday in that order, -1 = your face) and
`{"holidayLengths":[...]}` (each holiday's `lengthCode`).
Options: second hand, moon phase, clock brightness, time zone (time comes from NTP), and **at night**: screen off
(a tap shows the clock for 30 s) or the clock dimmed to its own brightness.

**Home Assistant weather**: the URL, a long-lived access token (HA: Profile > Security) and up to five sensor
entity ids: inside and outside temperature, inside and outside humidity, air pressure (any can be left empty).
The screen reads `GET /api/states/<entity>` every minute. Temperatures and humidity sit in IN / OUT windows
either side of the centre; pressure (with HA's unit, e.g. 983 HPA or 29.03 INHG) in a window below 12.

Digital faces (Digital, Nixie, Flip) have a **digit colour** (picker, swatches, hue / saturation / brightness sliders
in single steps, or a hex code), **glow** (0-200 %) and **unlit segments** level (0-300 %, Digital) on the settings
page, each face its own; the preview follows as you change them. Or
`POST /api/clock {"color":"#00ffe0","glow":150,"unlit":50}` for the current face.
`GET /api/clock.jpg?face=N` is a 240x240 picture of face N with sample weather (the settings page shows it as a preview). The pictures are made ahead of time and built into the firmware: after changing a face, run `tools/preview/make_previews.py` (needs Pillow) to make them again (digital faces also get `&layer=base` and `&layer=mask`, which the page tints with the chosen colour).
The pressure window shows a barometer word (Stormy, Rain, Change, Fair, Very dry) from the sea-level pressure
(the reading corrected with Home Assistant's elevation, unless it's switched off) and a rising / falling arrow
for the last 3 hours. `GET /api/clock` gives the clock's status; `POST /api/clock?preview=30` shows it for 30 s; `POST /api/clock`
with `{"face":1}` or `{"mode":1}` changes the face or mode.

`tools/preview` draws every face to image files on a PC (the clock code is plain C++):
`g++ -O2 -Isrc tools/preview/preview.cpp src/clock.cpp -o preview && ./preview /tmp`

Display setup (pins, panel timing, ST7701 init) comes from openHASP's working configuration for this board.

## Build

GitHub Actions builds every push (`.github/workflows/build.yml`). Tag `vX.Y.Z` to make a release with
`matrixinator-4848s040-factory.bin` (USB, offset 0) and `matrixinator-4848s040-ota.bin` (Wi-Fi update).

Locally: `pio run` (PlatformIO, espressif32 6.5.0 / Arduino core 2.0.x, Arduino_GFX 1.4.7).
