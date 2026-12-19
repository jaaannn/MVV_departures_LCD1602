# Next trip display in MVV Network(Munich)

A small D1 mini project that shows the next departures of the Munich S-Bahn
(MVV network) on an LCD1602 display. It watches several stop/direction
combinations and alternates between them every few seconds. Each screen shows
the next two trains with their line and the minutes until departure.

![DEMO](Demo.png) 

# Hardware required:
* LCD1602 display
* D1 mini microcontroller
* Soldering 
* Potentiometer (50kΩ)* 1

# Setup

## Wiring instructions
[https://www.instructables.com/LCD-1602-With-Arduino-Uno-R3/](https://www.instructables.com/LCD-1602-With-Arduino-Uno-R3/)

## Software setup
1. Install the ESP8266 board package in the Arduino IDE
   (Boards Manager URL: `http://arduino.esp8266.com/stable/package_esp8266com_index.json`).
2. Select the board **LOLIN(WEMOS) D1 R2 & mini**.
3. Install **ArduinoJson 6.x** via the Library Manager.
4. Create your local config file and enter your WiFi credentials and stations
   (see below), then upload:
   ```bash
   cp MVV_departures_LCD1602-config.example.h MVV_departures_LCD1602-config.h
   ```

## Configuring WiFi and stations

### WiFi credentials
Set the name and password of your 2.4 GHz network:

```cpp
#define STASSID "your-ssid"
#define STAPSK  "your-password"
```

### Stations
Each entry in `STATION_TABLE` is one screen:

```cpp
#define NUM_STATIONS 2
#define STATION_TABLE { \
  { "de:09162:XXXX", "DirectionA", {"Destination1", "Destination2", nullptr, nullptr}, false }, \
  { "de:09162:YYYY", "DirectionB", {"Destination3", "Destination4", nullptr, nullptr}, true } \
}
```

* **globalId**: the stop's ID. Look it up with
  `https://www.mvg.de/api/bgw-pt/v3/locations?query=<StationName>`
* **label**: the text shown on the display for that direction
* **keywords**: final destinations of trains, spelled as the API returns them
  (at most 4; end the list with `nullptr` if you use fewer)
* **whitelist**: `true` shows only trains to these destinations,
  `false` hides trains to these destinations

If you add or remove a station, update `NUM_STATIONS` to match the number of entries.

### Finding the destination names
The keywords must match the destination exactly as the API spells it
(for example `Weßling(Oberbay)`). To see them, query the API directly:

```bash
curl -s "https://www.mvg.de/api/bgw-pt/v3/departures?globalId=<ID>&limit=15&transportTypes=SBAHN"
```

The `destination` field of each entry is the value to use.

## Timing
* `FETCH_INTERVAL`: how often the data is refreshed
* `SWITCH_INTERVAL`: how long each screen stays visible

# Known limitations
* The MVG API is **unofficial** and can change or stop working without notice.
* TLS certificates are not verified (`setInsecure()`), which is acceptable for
  public timetable data but should not be reused for anything sensitive.
