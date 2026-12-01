# IoT WiFi Car Tracker and Geofencing System

A low-cost vehicle tracker built with an **ESP32** and a **NEO-6M GPS module**. The device sends its position to the cloud every 15 seconds. A hosted web dashboard shows the live location, lets you review **any earlier date and time in Indian Standard Time (IST)**, draws an **interactive path** (click a point to see its time and coordinates) and raises an alarm when the vehicle leaves a **geofence**.

Diploma IT project, Gujarat Technological University (GTU). Built by Vyas Prince.

![Architecture](docs/architecture.png)

## Features

- Live position: latitude and longitude (6 decimals), speed, last update time in IST and data age
- History by date and time: choose From and To in IST, or use Today, Yesterday, Last 1 hour, Last 24 hours
- Interactive path: click the line or a dot for time and coordinates, move along it with a slider, read the table of points
- Trip summary: number of points, duration, path length and top speed
- CSV download of the data on screen
- Geofence: place it on the map, set the radius, red banner and siren with a Stop alarm button
- Works from any laptop or phone through a public link (Firebase Hosting)
- Cost: about Rs. 1,200 using free cloud plans

## How it works

```mermaid
flowchart LR
  GPS[NEO-6M GPS] -- UART --> ESP[ESP32]
  ESP -- WiFi and HTTPS --> DB[(Firebase Realtime Database)]
  DB --> WEB[Web dashboard on Firebase Hosting]
  WEB --> USER[Laptop or phone]
```

1. The GPS sends NMEA data to the ESP32 over UART.
2. The ESP32 decodes it with TinyGPSPlus and every 15 seconds sends JSON over HTTPS: a `PUT` to `car/live` (latest position) and a `POST` to `car/history` (one new entry).
3. Firebase adds a server time stamp (`ts`, milliseconds, UTC), so the ESP32 needs no clock.
4. The dashboard reads the database, converts times to IST (`Asia/Kolkata`, UTC+05:30) and checks the geofence using the Haversine formula.

The ESP32 and the website never talk to each other. The database is the meeting point, so the person watching can be on a different laptop.

## Hardware

| Part | Notes |
|---|---|
| ESP32 DevKit | WiFi 2.4 GHz, 3.3 V logic |
| NEO-6M GPS module with antenna | UART 9600 baud, about 2.5 m accuracy |
| 4 jumper wires, USB data cable | Power and programming |
| Car use: LM2596 buck converter and a fuse | 12 V to 5 V, 1 A to 2 A fuse |

### Wiring

![Wiring](docs/wiring.png)

| GPS | ESP32 | Why |
|---|---|---|
| VCC | 3V3 | Matches the ESP32 logic level |
| GND | GND | Common ground |
| TX | RX2 (GPIO16) | GPS sends, ESP32 receives |
| RX | TX2 (GPIO17) | ESP32 sends, GPS receives |

TX and RX are crossed on purpose. UART2 is used because UART0 is tied to the USB chip, and GPIO6 to GPIO11 are used by the flash memory.

## Project structure

```
firmware/car_tracker/car_tracker.ino   ESP32 code (Arduino)
public/index.html                      Web dashboard (Leaflet map, Firebase)
firebase/database.rules.json           Database rules and the index on ts
firebase.json                          Firebase Hosting settings
docs/                                  Diagrams
```

## Setup

### 1. Firebase

1. Create a project at the Firebase console and add a **Realtime Database** (test mode).
2. Copy the database URL, for example `https://my-project-default-rtdb.firebaseio.com`.
3. Paste the contents of `firebase/database.rules.json` into the **Rules** tab and publish. The `.indexOn: ["ts"]` line makes searching history by time fast.

### 2. ESP32 firmware

1. Install Arduino IDE 2.x, the **esp32 by Espressif Systems** board package and the **TinyGPSPlus** library.
2. Open `firmware/car_tracker/car_tracker.ino` and set `ssid`, `pass` and `BASE` (your Firebase URL, no slash at the end). Use a 2.4 GHz network.
3. Board: **ESP32 Dev Module**, upload speed **115200**. Remove the GPS wires while uploading, then reconnect them.
4. If upload stalls at `Connecting....`, hold **BOOT**, tap **EN**, and keep holding BOOT until the percentage appears.
5. Open the Serial Monitor at 115200 outdoors. You should see `WiFi connected`, then JSON lines and `HTTP 200`.

### 3. Website

1. In `public/index.html` set the three values in the SETTINGS block: `FIREBASE_URL`, `MAP_STYLE` and `START_CENTER`.
2. For the map background, either put a free CARTO basemap style URL with your key in `MAP_STYLE`, or set it to `""` to use OpenStreetMap.
3. Deploy:

```
npm install -g firebase-tools
firebase login
firebase init hosting     (public directory: public, single-page app: N, do not overwrite index.html)
firebase deploy --only hosting
```

OpenStreetMap blocks pages opened as local files, so use the hosted link.

## Using the dashboard

- **Live tab:** cards with latitude, longitude, speed, last update (IST), data age, fence status. Click the line or a dot for a point's time and coordinates.
- **History tab:** pick a period (IST) and press Show path, or press Yesterday. Drag the slider to move along the path.
- **Fence:** press Place fence by tapping map, tap once, then set the radius. The alarm sounds while the vehicle is outside. Press Stop alarm to silence it.

## Problems met and solved

| Problem | Solution |
|---|---|
| Board not detected | Use a USB data cable, not a charge-only one |
| No COM port | The CH9102 chip needs the WCH CH343 driver |
| Upload hangs or fails | Upload speed 115200, hold BOOT and tap EN, remove GPS wires during upload |
| WiFi endless dots | Use 2.4 GHz and WPA2, with exact name and password |
| Map blocked (403) | Host the page online and keep an OpenStreetMap backup |
| Hosted page shows the Firebase welcome page | The public folder held the sample index.html, so replace it and deploy again |

## Limitations and future scope

- GPS needs a clear view of the sky and is unreliable indoors
- One entry every 15 seconds means about 170 m between points at 40 km/h
- The alarm sounds only while the dashboard is open
- Demo database rules are open and the HTTPS client skips certificate checking

Next steps: 4G (SIM800L or A7670), push notifications or SMS with Firebase Cloud Functions, Firebase Authentication with secure rules, a relay for engine cut-off, polygon geofences and a hardware buzzer.

## Security and privacy

Location data is personal. The demo rules allow anyone with the database URL to read and write, so do not publish your real URL, and add Firebase Authentication before real use. Track only your own vehicle or one you have permission to track.

## Tech stack

ESP32 (Arduino C++), TinyGPSPlus, Firebase Realtime Database and Hosting, Leaflet 1.9.4, MapLibre GL 4.7.1, CARTO and OpenStreetMap, Firebase JS SDK 10.12.0.
