# IoT-Based Smart Warehouse Monitoring System
An ESP8266-based warehouse monitoring prototype for temperature, humidity, and gas-sensor monitoring, Firebase logging, remote threshold configuration, and servo-operated ventilation. The architecture can be extended to multiple shelf nodes.

An IoT-based warehouse monitoring system that monitors environmental conditions such as temperature, humidity, and gas levels using sensors connected to an ESP8266. The collected data is sent to Firebase Realtime Database, where it can be monitored through a web dashboard. The system also controls a servo-operated ventilation flap when environmental readings cross configured thresholds.

<!-- PROJECT BANNER -->
<p align="center">
  <img src="Images/PCB_3D_1.png" alt="Smart Warehouse Monitoring System Banner" width="100%">
</p>

<p align="center">
  <b>Real-Time Monitoring | IoT | ESP8266 | Firebase | Web Dashboard</b>
</p>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [System Architecture](#system-architecture)
- [Hardware Components](#hardware-components)
- [Software and Technologies](#software-and-technologies)
- [How the System Works](#how-the-system-works)
- [Firebase Database Structure](#firebase-database-structure)
- [Hardware Connections](#hardware-connections)
- [Project Screenshots](#project-screenshots)
- [Installation and Setup](#installation-and-setup)
- [Configuration](#configuration)
- [Current Implementation](#current-implementation)
- [Limitations](#limitations)
- [Future Improvements](#future-improvements)
- [Project Structure](#project-structure)
- [Documentation](#documentation)
- [Contributing](#contributing)
- [License](#license)

---

## Overview

Warehouses require suitable environmental conditions to maintain the quality and safety of stored products. Temperature, humidity, and harmful gases can affect the condition of certain goods during storage.

Traditional warehouse monitoring often involves manual inspection, which may not provide continuous monitoring or immediate alerts when environmental conditions change.

To address this problem, this project implements an **IoT-Based Smart Warehouse Monitoring System**.

The system uses an ESP8266 microcontroller connected to environmental sensors. It collects sensor readings, processes them, and uploads the data to Firebase Realtime Database through Wi-Fi.

A web dashboard can retrieve this information from Firebase and display the warehouse's environmental conditions. Users can also update the stored item's name and environmental thresholds through the website.

When a monitored value exceeds its configured threshold, the ESP8266 activates a servo motor to operate a ventilation flap.

### Project Objective

The main objectives are:

- Monitor warehouse environmental conditions in real time.
- Measure temperature and relative humidity.
- Detect gas levels using an MQ-2 sensor.
- Store sensor readings in Firebase Realtime Database.
- Display monitoring information through a web dashboard.
- Allow users to update item assignments and sensor thresholds.
- Automatically control a ventilation flap based on configured thresholds.
- Design an architecture that can be extended to multiple warehouse shelves.

---

## Features

| Feature | Description |
|---|---|
| Temperature Monitoring | Measures warehouse temperature using DHT11. |
| Humidity Monitoring | Measures relative humidity using DHT11. |
| Gas Detection | Uses MQ-2 sensor readings to monitor gas levels. |
| Cloud Database | Stores monitoring data in Firebase Realtime Database. |
| Web Dashboard | Displays sensor readings and monitoring information. |
| Dynamic Configuration | Allows users to update item names and thresholds. |
| Automatic Ventilation | Controls a servo-operated ventilation flap. |
| Wi-Fi Connectivity | Connects the ESP8266 directly to Firebase. |
| Multi-Shelf Expansion | Architecture can be extended to additional shelf nodes. |

---

## System Architecture

The project follows a direct ESP8266-to-Firebase communication architecture.

Each shelf monitoring node connects to the Wi-Fi network and communicates directly with Firebase Realtime Database. A separate master microcontroller is not required in the current architecture.

The current prototype uses an ESP8266 shelf node that communicates directly with Firebase Realtime Database. The logical architecture is:

```mermaid
flowchart TD
  A[DHT11 + MQ-2] --> B[ESP8266 Shelf Node]
  B -->|Sensor logs| C[Firebase Realtime Database]
  D[Web Dashboard] -->|Read logs / update thresholds| C
  C -->|Configuration polling| B
  B --> E[Servo-operated Ventilation Flap]
```

The repository currently contains the firmware for one fixed `Shelf1` node. Multi-shelf deployment is an intended extension, not a claim that multiple live nodes are already implemented.

### Architecture Components

1. **Sensor Layer**
   - DHT11 measures temperature and humidity.
   - MQ-2 detects gas-related changes.

2. **Processing Layer**
   - ESP8266 collects sensor readings.
   - Calculates average readings.
   - Compares readings against configured thresholds.
   - Controls the servo motor and status LED.

3. **Communication Layer**
   - ESP8266 connects to Wi-Fi.
   - Firebase ESP8266 Client library handles communication with Firebase.

4. **Cloud Layer**
   - Firebase Realtime Database stores sensor logs and shelf configurations.

5. **Application Layer**
   - Website retrieves sensor data.
   - Users can view readings and update configuration values.

### Data Flow

```text
DHT11 + MQ-2
      |
      v
   ESP8266
      |
      v
  Wi-Fi Network
      |
      v
Firebase Realtime Database
      |
      v
  Web Dashboard
```

The ESP8266 also uses the configured thresholds locally to decide whether to activate the servo-operated ventilation flap.

---

## Hardware Components

| Component | Purpose |
|---|---|
| ESP8266 NodeMCU | Main microcontroller and Wi-Fi communication. |
| DHT11 Sensor | Measures temperature and relative humidity. |
| MQ-2 Gas Sensor | Detects combustible gases and smoke-related changes. |
| Servo Motor | Operates the ventilation flap. |
| LED | Provides a visual status indication. |
| Power Supply | Supplies power to the electronic components. |
| Connecting Wires | Establishes electrical connections. |

### Why These Components Are Used

**ESP8266 NodeMCU:** It provides processing capability and built-in Wi-Fi connectivity, allowing the shelf node to communicate directly with Firebase.

**DHT11:** It provides both temperature and relative humidity readings through a single sensor.

**MQ-2:** It detects changes associated with combustible gases and smoke. In the current implementation, its analog output is used as a raw sensor reading.

**Servo Motor:** It provides controlled angular movement to operate the ventilation flap.

**LED:** It provides a simple visual indication of system status.

---

## Software and Technologies

| Technology | Usage |
|---|---|
| Arduino IDE | Writing and uploading ESP8266 firmware. |
| Embedded C++ | Programming the microcontroller. |
| Firebase Realtime Database | Cloud storage for sensor readings and configurations. |
| Firebase ESP8266 Client | ESP8266-to-Firebase communication. |
| HTML | Website structure. |
| CSS | Website styling. |
| JavaScript | Website functionality and Firebase integration. |
| Firebase Hosting | Hosting the web dashboard (dashboard source is not included in this repository). |
| Git and GitHub | Version control and project documentation. |

---

## How the System Works

The system operates through the following process:

### 1. Initialization

When the ESP8266 starts:

- It initializes the connected sensors.
- It initializes the servo motor and LED.
- It connects to the configured Wi-Fi network.
- It establishes communication with Firebase.

### 2. Configuration Check

The ESP8266 checks the `Change` flag in Firebase.

If the flag is `true`:

- It retrieves the assigned item name.
- It retrieves the updated temperature threshold.
- It retrieves the updated humidity threshold.
- It retrieves the updated gas threshold.
- It updates its local configuration.
- It resets the `Change` flag to `false`.

This mechanism allows the website to communicate configuration changes to the hardware.

### 3. Sensor Data Collection

The ESP8266 collects five sensor readings at one-second intervals.

It calculates average readings for:

- Temperature
- Humidity
- MQ-2 analog output

The readings are then prepared for uploading to Firebase.

### 4. Firebase Data Upload

The ESP8266 uploads the collected information to:

```text
/Warehouse/Logs/Shelf1
```

Each uploaded record contains:

```json
{
  "temperature": 25.5,
  "humidity": 60.0,
  "gas": 250,
  "timestamp": 30000
}
```

The values above are illustrative examples, not measured project results.

### 5. Threshold Comparison

The ESP8266 compares the collected readings against the configured thresholds.

The control logic is:

```cpp
if (temp > TEMP_THRESHOLD ||
    hum > HUM_THRESHOLD ||
    gas > GAS_THRESHOLD) {

    servo.write(90);

} else {

    servo.write(0);

}
```

- If any monitored value exceeds its threshold, the servo moves to 90 degrees.
- Otherwise, the servo moves to 0 degrees.

The actual mechanical ventilation effect depends on the flap mechanism connected to the servo.

### 6. Monitoring Cycle

After completing the monitoring and upload cycle, the ESP8266 enters its configured light-sleep interval before repeating the process.

---

## Firebase Database Structure

Firebase Realtime Database is used to store both shelf configurations and sensor logs.

The database is organized into two main sections:

- `Config`: Stores shelf information and threshold values.
- `Logs`: Stores historical sensor readings.

### Database Structure

```json
{
  "Warehouse": {
    "Config": {
      "Shelf1": {
        "item": "Bananas",
        "Change": false,
        "thresholds": {
          "temperature": 15.0,
          "humidity": 75.0,
          "methane": 400.0
        }
      }
    },
    "Logs": {
      "Shelf1": {
        "log_id": {
          "temperature": 25.5,
          "humidity": 60.0,
          "gas": 250,
          "timestamp": 30000
        }
      }
    }
  }
}
```

### Important Database Paths

| Database Path | Purpose |
|---|---|
| `/Warehouse/Config/Shelf1/item` | Stores the assigned item name. |
| `/Warehouse/Config/Shelf1/Change` | Indicates whether configuration has changed. |
| `/Warehouse/Config/Shelf1/thresholds/temperature` | Temperature threshold. |
| `/Warehouse/Config/Shelf1/thresholds/humidity` | Humidity threshold. |
| `/Warehouse/Config/Shelf1/thresholds/methane` | Configured gas threshold. |
| `/Warehouse/Logs/Shelf1` | Stores sensor monitoring records. |

**Note:** The MQ-2 value is currently a raw analog reading, not a calibrated methane concentration in ppm. The `methane` field is the name of the configured threshold, not proof of a calibrated methane measurement.

---

## Hardware Connections

The following pin configuration is used in the current ESP8266 firmware:

| Component | ESP8266 Pin | GPIO |
|---|---|---|
| DHT11 Data | D5 | GPIO14 |
| MQ-2 Analog Output | A0 | ADC |
| Servo Signal | D6 | GPIO12 |
| LED | D7 | GPIO13 |

![ESP8266 hardware wiring diagram](Hardware/Wiring_Diagram/Wiring_Diagram.png)

**Important:** The servo motor should use a suitable external power supply rather than drawing its operating power directly from the ESP8266 3.3V pin. Connect the external supply ground and ESP8266 ground together.

Check your particular ESP8266 board and MQ-2 module voltage requirements before connecting them.

---

## Project Screenshots

### Prototype

![Warehouse monitoring prototype](Images/Prototype.jpeg)

### PCB design and fabricated board

![PCB 3D render](Images/PCB_3D_1.png)

![Fabricated PCB](Hardware/PCB/PCB.jpeg)

### Schematic and wiring

![Hardware schematic](Hardware/Schematic/Schematic.jpeg)

![ESP8266 wiring diagram](Hardware/Wiring_Diagram/Wiring_Diagram.jpeg)

### Web dashboard

![Warehouse web dashboard](Images/Web_Dashboard.jpeg)

### Etched PCB

![Etched PCB](Images/Etched_PCB.jpeg)

The repository does not currently include a Firebase console screenshot or a separate sensor-readings screenshot.
  
---

## Installation and Setup

Follow these steps to run the project.

### Prerequisites

Install or prepare:

- Arduino IDE
- ESP8266 board support package
- Required sensor and servo libraries
- Firebase project with Realtime Database enabled
- Firebase web app configuration
- Firebase Hosting (if deploying the website)
- Git

### Step 1: Clone the Repository

```bash
git clone https://github.com/Vedant-629/Smart-Warehouse-Monitoring-System.git
```

Navigate into the project:

```bash
cd Warehouse-Monitoring-System
```

### Step 2: Configure Firebase

1. Open the Firebase Console.
2. Create or select your Firebase project.
3. Enable Realtime Database.
4. Create the required database structure.
5. Register a web application for the dashboard.
6. Copy the Firebase web configuration.
7. Configure the required authentication and database security rules.

### Step 3: Configure ESP8266 Firmware

Open `Firmware/Node/Node.ino` in Arduino IDE.

1. Copy `Firmware/Node/secrets.example.h` to `Firmware/Node/secrets.h`.
2. Enter your local Wi-Fi and Firebase values in `secrets.h`.
3. Keep `secrets.h` private. It is excluded by the repository's `.gitignore`.
4. Never commit real Wi-Fi passwords, Firebase tokens, or other credentials.

The local file uses these definitions:

```cpp
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define FIREBASE_HOST "YOUR_FIREBASE_DATABASE_HOST"
#define FIREBASE_AUTH "YOUR_FIREBASE_AUTH_TOKEN"
```

The example file is a template only; replace all placeholders before compiling.

Use the authentication method supported by your firmware and Firebase library version. Do not upload real credentials to GitHub.

### Step 4: Upload Firmware

1. Connect the ESP8266 NodeMCU to your computer.
2. Select the correct ESP8266 board in Arduino IDE.
3. Select the correct COM port.
4. Verify the firmware.
5. Upload the code.
6. Open the Serial Monitor to check the connection and sensor output.

### Step 5: Configure the Website

1. Open the website folder.
2. Add your Firebase web configuration to the appropriate JavaScript file.
3. Verify the database paths.
4. Test sensor data retrieval and configuration updates locally.

### Step 6: Deploy Using Firebase Hosting

Install Firebase CLI if it is not already installed:

```bash
npm install -g firebase-tools
```

Log in:

```bash
firebase login
```

Initialize Firebase Hosting:

```bash
firebase init hosting
```

Select the correct Firebase project and configure the website's public directory.

Deploy:

```bash
firebase deploy
```

Firebase will provide a hosting URL for the deployed website.

---

## Configuration

The project supports configurable environmental thresholds.

Example configuration:

| Parameter | Example Threshold |
|---|---:|
| Temperature | 15°C |
| Humidity | 75% |
| Gas | 400 (raw analog threshold) |

These are example configuration values. Appropriate thresholds depend on the stored product and actual sensor calibration.

The website updates the Firebase configuration. The ESP8266 checks the `Change` flag and applies the updated settings during its monitoring cycle.

---

## Current Implementation

The checked-in firmware implements **one ESP8266 node assigned to Shelf1**. The web dashboard is represented by a screenshot; its source code is not included in this repository.

| Functionality | Current Status |
|---|---|
| ESP8266 Wi-Fi connection | Implemented |
| Firebase communication | Implemented |
| DHT11 temperature monitoring | Implemented |
| DHT11 humidity monitoring | Implemented |
| MQ-2 analog monitoring | Implemented |
| Sensor reading averaging | Implemented |
| Firebase sensor log upload | Implemented |
| Firebase configuration retrieval | Implemented |
| Configuration change flag | Implemented |
| Servo-based threshold response | Implemented |
| Website monitoring interface | Project component |
| Multiple shelf nodes | Planned expansion |

Update this table as you complete and verify each feature.

---

## Limitations

- The current implementation focuses on a single shelf node.
- DHT11 provides basic environmental monitoring and has limited accuracy compared with higher-grade sensors.
- MQ-2 analog readings are not calibrated gas concentration measurements.
- The `millis()` timestamp represents device uptime, not actual calendar date and time.
- Automatic ventilation depends on the physical flap mechanism and suitable power supply.
- Monitoring and cloud uploads depend on Wi-Fi connectivity and Firebase availability.
- The current threshold logic activates ventilation when any one of the configured readings exceeds its threshold.

---

## Future Improvements

The project can be extended with the following features:

- Add multiple ESP8266 shelf monitoring nodes.
- Add real-time alerts through email or notifications.
- Integrate more accurate environmental sensors.
- Calibrate gas readings for quantitative measurements where appropriate.
- Add real date and time using an NTP time source.
- Introduce historical charts and analytics in the dashboard.
- Add product-specific environmental threshold profiles.
- Implement user authentication and role-based access.
- Add inventory quantity tracking using RFID or barcode scanning.
- Improve power management for long-term operation.
- Add a centralized warehouse overview showing the status of all shelves.

---

## Project Structure

```text
Smart-Warehouse-Monitoring-System/
├── CAD/
│   └── pcb edw.step
├── Documentation/
│   ├── Communication_Protocol.md
│   └── System_Architecture.md
├── Firmware/
│   └── Node/
│       ├── Node.ino
│       └── secrets.example.h
├── Hardware/
│   ├── PCB/
│   ├── Schematic/
│   └── Wiring_Diagram/
├── Images/
├── .gitignore
├── LICENSE
└── README.md
```

The web dashboard source is not included; the repository contains a dashboard screenshot in `Images/Web_Dashboard.jpeg`.

---

## Documentation

For a deeper understanding of the system, refer to:

- [System Architecture](Documentation/System_Architecture.md) — Explains the hardware, software layers, system components, and overall architecture.
- [Communication Protocol](Documentation/Communication_Protocol.md) — Explains communication between ESP8266, Firebase, and the website.

---

## Security Notes

- Never upload Wi-Fi passwords, Firebase credentials, or private keys to GitHub.
- Keep local secrets files excluded using `.gitignore`.
- Use Firebase Authentication and appropriate Realtime Database security rules.
- Do not rely on the Firebase web API key as a security mechanism.
- Avoid public database write permissions.

---

## Contributing

Contributions, suggestions, and improvements are welcome.

If you want to contribute:

1. Fork this repository.
2. Create a new branch.
3. Make your changes.
4. Commit your changes.
5. Open a pull request.

---

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for permissions and conditions.

---

<p align="center">
  <b>IoT-Based Smart Warehouse Monitoring System</b>
  <br>
  Built using ESP8266, Firebase Realtime Database, and Web Technologies.
</p>
