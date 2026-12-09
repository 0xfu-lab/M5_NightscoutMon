# M5Stack Nightscout monitor project Changelog

## Revisions


### Home Assistant data source and Minimed style page (unreleased)

* Host tests in `test/` (`make -C test test`, under AddressSanitizer and UBSan) for the Home Assistant reader, the Minimed page, the
  configuration and the web pages, and a `.gitlab-ci.yml` that runs them. `platformio.ini` builds the firmware for the Core1 and the
  Core2 (not tried yet).

* New data source `data_source = homeassistant`: reads glucose, trend, delta, active insulin, pump battery, reservoir, sensor age
  and time in range from the Home Assistant [Carelink integration](https://github.com/yo-han/Home-Assistant-Carelink) with
  a single request to the Home Assistant template API. Configure `ha_host`, `ha_port` and `ha_token` in M5NS.INI.
  The Home Assistant data has no history, so the mini graph fills up as new readings arrive.
  The Nightscout source is unchanged and stays the default.
* New first page `ui_style = 1` in the style of the [M5 Minimed Monitor](https://github.com/ondrej1024/m5-minimed-monitor):
  pump/sensor icons, clock, big glucose value in a shield, trend arrow, active insulin and time in range.
  Drawn with primitives only, so it needs no extra memory on the M5Stack Core (Basic/Gray). The classic page is still the default.
* M5NS.INI lines can now be up to 255 characters long (needed for the Home Assistant token).
* The web configuration page shows and changes the data source, the Home Assistant host, port and token, and the first page style.
  The token is never displayed (leave the field empty to keep it). Switching the data source reads the new source at once.
  "Save to M5NS.INI" now also writes data_source, ui_style and the Home Assistant settings.
* Home Assistant values are range checked (glucose 20-600 mg/dL, no NaN/infinity, sane time stamps) and the Minimed style
  page uses bounded string formatting.
* All text shown in the web configuration pages is HTML escaped: user name, device name, URL, token, times, WiFi names and
  passwords, the SSIDs found by the scan, the sensor direction and the text of the update server (which is fetched over plain HTTP).
  Before, a value with a quote or a tag could break the page or inject script.
* The web configuration no longer puts secrets in the pages: the Nightscout token, the Home Assistant token and the WiFi passwords
  are not shown in the forms any more. An empty field keeps the current value, a "remove" checkbox deletes it, and a new network
  name starts without the password of the old one. The row number of the WiFi fields is checked (a request with `wlanssid99` or
  `wlanssidabc` used to write outside the list or into row 0).
* The main page shows the Nightscout URL without the token. The link itself still opens the site with the token (it is in the
  link target only). The URL with the token is built without a fixed 128 byte buffer, which a long URL plus token could overflow.
  The news text of the update server keeps its line breaks.
* Home Assistant entities are found with and without the `carelink_<pump>_` prefix (`sensor.last_glucose_level_mg_dl` as well as
  `sensor.carelink_<pump>_last_glucose_level_mg_dl`). Before, only the prefixed form was found.

### 2 October 2022

* Updates for Railway (longer token, accept "trend" in addition to "direction", response count limited to 10).  

### 28 May 2021

* Previous delta (plugins) value display corrected. Nightscount read postponed from 300 to 305 seconds after the last update to allow plugins (delta, iob, cob, ...) to update.  
* Corrected error when "/" character was at the end of Nightscout URL.  
* Redirection for HTTP codes 301 and 302.  
* HTTPClient and WiFiClientSecure returned back to readNightscout() function.  

### 21 April 2021

* setReuse (keep-alive) returned back (removed) as it was causing crashes in HTTPClient library for Sugarmate.

### 20 April 2021

* Stability and server load improvements.  
* Binary built with older versions of M5Stack board 1.0.6 and M5Stack library 0.3.0 as newer versions did not recover after HTTP error.  
* Reusing of http connection disabled (keep-alive).  
* HTTPS GET uses root certificate “DigiCert High Assurance EV Root CA” for herokuapp.com site. It behaves „the old way“ for other servers.  
* Reduce Nightscout connections (NS is queried for update only once every minute and only if time from the last reading is bigger than 5 minutes).  
* Free memory and Up time added to the info page for diagnostic purposes.  
* Date format update (added 0 to days bellow 10).  

### 12 March 2021

* SoftAP mode added for configuration possibility on a new WiFi (hold button A and then click reset on M5Stack models with mechanical buttons, touch button A while you see CONFIG progress during boot on M5Stack Core2). 
* No SD card needed. When you save configuration from the web interface, it is saved to both - SD card and internal flash memory. You can then remove the SD card and reboot. To archive your settings to SD card, insert SD card and save configuration from web interface.  
* If you start blank M5Stack just programmed with M5 Nightscout Monitor firmware, it will enter the SoftAP mode directly for easy web configuration.  
* SSID name length extended to 63 characters.  

### 31 January 2021

* Added SHT30 compatibility, so now temperature and humidity works with newer version of BTC TICKER stand and ENV.II Unit.  

### 6 December 2020

* Mini graph corrected for Sugarmate users.  
* Alarm sound to loop error is now possible.  
* Support for 12-hour AM/PM time format.  
* Vibration motor unit support for hearing impaired.  
* Flexible RGB LED strip or M5Stack Fire internal RGB LEDs support.  
* Micro Dot pHAT support.  
* Core2 online update possibility (on next update, now you have to use M5Burner or build from sources).  

### 24 July 2020

* Delta displayed in correct M5NS.INI units regardles from Nightscout settings. (romkuru)  
* Corrected "bellow->below" typo in web interface. (guydavies)  
* Replacing Unicode TAB character "/u000b" defined by Medtronic by space to correctly parse JSON without enabling Unicode.  
* Added SHT30 compatibility, so now temperature and humidity works with newer version of BTC TICKER stand and ENV.II Unit.  

### 12 May 2020

* Delta displayed in correct M5NS.INI units regardles from Nightscout settings. (romkuru)  
* Corrected "bellow->below" typo in web interface. (guydavies)  

### 12 April 2020

* WiFi passwords are now hidden on all web pages and forms.  
* "snooze" part completely reworked.  
* Possibility to multiply alarm/warning sound snooze time by multiple presses of middle button. The button has to be pressed in less than 2s after the last press. The steps are 1x-2x-3x-4x-OFF and again.  
* Snooze (middle button) from one device works on all devices on the same network subnet with the same user (Nightscout URL). UDP broadcast is distrubuted in local network subnet.  

### 13 February 2020

* Improved time handling when Epoch in milliseconds has decimal places (CGMBLEKit).
* Added version number to the latest (log) page.  
* Some minor diagnostics monitor/log updates.  

### 09 February 2020

* Support for OpenAPS loop (set info_line = 3 in M5NS.INI).  
* Corrected error in token implementation for IOB, COB, Loop, OpenAPS, basal.  
* Corrected an error in shifting SGV history graph buffer.  
* Commented out some unused variables  
* Renamed WiFiMulti to WiFiMultiple. (Dominik Dzienia)  
* Some externals moved to extern.h  (Dominik Dzienia)  
* Sources are now possible to compile in VSCode & Platform.IO, which is about 4 times faster, has better syntax highlighting, ... Just rename .ino to .cpp (Dominik Dzienia)  
* Cleanup of README.md, changelog refactored to CHANGELOG.md (Dominik Dzienia)  

### 26 December 2019

* HTTP Server now supports full configuration edit and save.  
* WebConfig sources moved to separate files.  
* Backup copy of `M5NS.INI` is copied to M5NS.BAK during save.  

### 20 October 2019

This is mostly test release with new "geek" features. Should be mostly for people with specific troubles and early adopters.

* Maximum password length extended to 63 characters.
* Possibility to connect to open WiFi network (without password).  
device_name key added to `M5NS.INI` (default is M5NS).  
* mDNS added, you can connect to M5 Nightscout monitor by device_name.local (default M5NS.local).  
* mDNS name and IP address is displayed on Error log page.  
* Experimental web server added. Display configuration and check the current and the latest firmware version.  
* Online update option from internal web page.  

> Please note, there is no security implemented yet. Internal web page is on unsecured port 80. Updates are going from server port 80, no SLL used currently. Use on your own risk.  

### 10 October 2019

* Key invert_display (default = -1 when key is not present) added to `M5NS.INI`. You should not use it in `M5NS.INI` unless you have a problem with display inversion. Set invert_display = 0 or invert_display = 1 if you have troubles to call M5.Lcd.invertDisplay(0) or M5.Lcd.invertDisplay(1). Under normal circumstances 0 should be normal display and 1 should be inverted display.  

### 23 September 2019

* Key sgv_only (default 0) added to `M5NS.INI`. You should set it to 1 if you use xDrip, Spike or similar to filter out calibrations etc.  
* Explicit M5.Lcd.invertDisplay(0) added to try to prevent inverted display.  

### 21 September 2019

* Added support for Dexcom by using Sugarmate connection workaround. Thanks to Patrick Sonnerat.  
* Only SGV entries are now queried, so no more troubles with calibration. Thanks to Sulka Haro.  
* Fast page switching. No need to wait for NS data (does not work while accessing Nightscout = while blue WiFi icon displayed).  
* New page with analog clock and Temperature/Humidity. Display environment values requires DHT12 - ENV Unit or BTC Standing Base.  
* New key in `M5NS.INI` temperature_unit = 1 for CELSIUS, 2 for KELVIN, 3 for FAHRENHEIT. Can be omitted (default is Celsius).  
* Display rotation possibility added. New key in `M5NS.INI` display_rotation = 1 (buttons down, default, can be omitted), 3 = buttons up, 5 = mirror buttons up, 7 = mirror buttons down.  
* US date format added. New key in `M5NS.INI` date_format = 0 (dd.mm., default, can be omitted), 1 = MM/DD.  
* JSON query update for some Bluetooth Glucose Meters.  

### 20 June 2019

* Split of Nightscout read and display code (this should allow simpler user display code update and more different "faces" from users).  
* New concept of display pages (different display designs, information, faces).  
* Switch page by short press of the right button.  
* Power OFF by the right button long press (4 seconds).  
* Right button works also as power ON after power off by this button.  
* New page added with large simple info (large BG, clock, delta + arrow and  few icons only).  
* New `M5NS.INI` key "default_page" added (default 0).  
* Smaller WiFi symbol (now as blue WiFi icon in 2 sizes for the 2 different Nightscout queries).  
* Buttons do not work during Nightscout communication (blue WiFi symbol displayed).  
* Bigger delta value even with COB+IOB values displayed (COB: and IOB: shortened to C: and I: ).  
* Errors now logged silently (log can be displayed as the last page).  
* Warning triangle icon added to show that errors are in the log (up to 5 errors - grey, more - yellow). Only last 10 errors can be displayed.  
* New `M5NS.INI` key "restart_at_time" added (default no restart) to restart M5Stack regularly at predefined time to reconnect to WiFi access point and clear possible other errors. No startup sound during soft restart, snooze state reapplied, errors cleared.  
* New `M5NS.INI` key "restart_at_logged_errors" added (default no restart) to restart M5Stack after predefined amount of errors logged in error log to reconnect to WiFi access point and clear possible other errors. No startup sound during soft restart, snooze state reapplied, errors cleared.  
* Right button power icon changed to door icon to better express the page change/power off functions.  

### 12 June 2019

* More silent speaker. Found the way how to switch off adc1 after sound play.  
* Added token key in `M5NS.INI` to allow connection to secured Nightscout sites (thanks to Peter Leimbach).  
* Added keys snd_warning_at_startup and snd_alarm_at_startup to play warning/alarm sound test during startup (1 = play, 0 = do not play).  

### 09 June 2019

* More WiFi APs possible. Now you can create section [wlan0], [wlan1], up to [wlan9] in `M5NS.INI`.  
* Added SD card info for better error handling.  
* Added empty Nightscout check. No restarts repeat if Nightscout is empty.  
* Wait for NTP time synchronization.  

### 07 June 2019

* Added check for http/https in Nightscout URL in `M5NS.INI`  
* Increased default warning volume to 50.  
* Added last 2 weeks revisions to README.  

### 02 June 2019

* Large DELTA value displayed if no COB/IOB on display.  
* Sample `M5NS.INI` file now has default values in mg/dL.  
* Corrected volume bug, it did not work at all. Now accepts values from M5NI.INI correctly.  

### 30 May 2019 

* Added battery icon. This feature works only on newer M5Stack units. Removed seconds from time to make more place for possibly more icons.  

### 23 May 2019

* properties were not defined on Nightscout.  

### 18 May 2019

* Added button function icons (set `M5NS.INI` key info_line = 1). This is now default option.  
* Added loop and basal info (set `M5NS.INI` key info_line = 2).  
* Original sensor information available when `M5NS.INI` key info_line = 0  
* Small changes to silence background hiss as much as possible.  

### 12 May 2019

* BG/calibration/unknown entries are now filtered.  
* Missed reading sound alert added. You can adjust it by snd_no_readings key in `M5NS.INI` (default 20 minutes).  
* Added possibility to change warning sound volume by warning_volume key in `M5NS.INI` (0-100, default=20, 0=silent).  
* Added possibility to change alarm sound volume by alarm_volume key in `M5NS.INI` (0-100, default=100, 0=silent).  
* Reorganized left upper part of display to get space for COB and IOB display.  
* Added show_COB_IOB key to `M5NS.INI`. If show_COB_IOB = 1 then carbs and insulin on board are displayed. Set 1 (ON) by default.  
* COB and IOB are grey if 0 and white if any carbs or IU on board.  
* Added key show_current_time to `M5NS.INI`. If show_current_time = 1 (default now) then current clock is displayed instead of last sensor reding time.  

### 2 May 2019

* Snooze alarm function introduced and placed on the middle button.  
* New `M5NS.INI` key snooze_timeout (default 30 min) to specify time for how long should be sound alarm silent after press of the middle button.  
* New `M5NS.INI` key alarm_repeat to specify time (default 5 min) when sound alarm should repeat if its reason remains.  
* Corrected bug with alarm sometimes repeating twice.  
* WiFi symbol moved to the source code. External SD file is no more needed.  
* Configuration file `M5NS.INI` handling moved to separate source files.  

### 27 Apr 2019 - 2

Larger JSONDocument size for xDrip and possibly other Nightscout upload application compatibility.  
A little bit better HTTP error handling and error printing to the M5Stack screen.  

* When `show_mgdl = 1`, then all values in `M5NS.INI` have to be in mg/dL instead of mmol/L.  
* Updated device detection for xDrip.  

### 27 Apr 2019

* Only one query to Nightscout for minigraph as well as the last value. Faster code execution, less traffic.  

### 20 Apr 2019 - 2

* Added the main source code M5_NightscoutMon.ino to GitHub. Sorry I forgot in initial commit ;-)  

### 20 Apr 2019

* Initial GitHub commit  
