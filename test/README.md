# Host tests

Tests for the parts of the firmware that do not need the hardware. The Arduino and M5Stack APIs are replaced by
the small stand-ins in `mocks/`, so everything builds with a plain `g++` on a PC and in CI.

```bash
cd test
make test      # build and run all programs, under AddressSanitizer and UBSan
make lint      # the new sources (HAClient.cpp, UIMinimed.cpp) with -Wall -Wextra -Werror
make preview   # render the Minimed page to build/*.png (needs python3 and Pillow)
```

`make` clones ArduinoJson v6.21.5 into `deps/` the first time (`ARDUINOJSON_REPO` and `ARDUINOJSON_TAG` can be
overridden, for example for an internal mirror).

| Program | What it tests |
|---|---|
| `test_reader_and_ui.cpp` | The Home Assistant reader (errors, history, the entity list of a real installation, with and without prefix) and the drawing of the Minimed page |
| `test_hardening.cpp` | Absurd values (huge, NaN, infinity, time stamps out of range) must not overflow a buffer or an int |
| `test_web.cpp` | INI parsing (long token line), saving and reloading, the web pages and forms, HTML escaping, secrets (never in a form; empty keeps, a checkbox removes) and the values that come from a request |

What the stand-ins do: the display calls are written to `draw.log` (and rendered by `render_preview.py`), the SD card is a
directory, the flash settings a map, the web server takes request arguments from the test and keeps the last page, and
`HTTPClient` answers with `g_http_code` / `g_http_response`. The existing firmware files are compiled without warnings
(`-w`); they are not strict-clean.

Not covered: the main sketch `M5_NightscoutMon.ino` and everything that needs the real hardware (display timing, sound,
WiFi, the SD card, memory use). Use `pio run` (see `platformio.ini`) or the Arduino IDE to build it.
