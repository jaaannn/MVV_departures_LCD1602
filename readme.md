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
4. Enter your WiFi credentials (`STASSID` / `STAPSK`).
5. Configure your stations (see below), then upload.

## Configuring your stations
Each entry in the `stations[]` table is one screen:

```cpp
{ "de:09162:XXXX", "DirectionA", {"Destination1", "Destination2", nullptr, nullptr}, false },
```

* **globalId**: the stop's ID. Look it up with
  `https://www.mvg.de/api/bgw-pt/v3/locations?query=<StationName>`
* **label**: the text shown on the display for that direction
* **keywords**: final destinations of trains, spelled as the API returns them
* **whitelist**: `true` shows only trains to these destinations,
  `false` hides trains to these destinations

To see the exact destination names, open the serial monitor (115200 baud).
The sketch prints what it receives.

## Timing
* `FETCH_INTERVAL`: how often the data is refreshed
* `SWITCH_INTERVAL`: how long each screen stays visible

# Known limitations
* The MVG API is **unofficial** and can change or stop working without notice.
* TLS certificates are not verified (`setInsecure()`), which is acceptable for
  public timetable data but should not be reused for anything sensitive.
