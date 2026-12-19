// Copy this file to "config.h" and fill in your own values.
// config.h is listed in .gitignore and never committed.
#pragma once

// ---- WiFi ----
#define STASSID "your-ssid"
#define STAPSK  "your-password"

// ---- Stations ----
// Each entry: { globalId, label, { destination keywords... }, whitelist? }
//   globalId : https://www.mvg.de/api/bgw-pt/v3/locations?query=<StationName>
//   label    : text shown on the LCD for this direction (max. ~9 chars)
//   keywords : final destinations as the API spells them (end with nullptr
//              if you use fewer than 4)
//   whitelist: true  = show ONLY trains to these destinations
//              false = HIDE trains to these destinations
#define NUM_STATIONS 2
#define STATION_TABLE { \
  { "de:09162:XXXX", "DirectionA", {"Destination1", "Destination2", nullptr, nullptr}, false }, \
  { "de:09162:YYYY", "DirectionB", {"Destination3", "Destination4", nullptr, nullptr}, true  }  \
}