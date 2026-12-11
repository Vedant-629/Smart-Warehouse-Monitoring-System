\# Communication Protocol



\## 1. Overview



The Smart Warehouse Monitoring System uses Wi-Fi-based communication between ESP8266 monitoring nodes, Firebase Realtime Database, and the web dashboard.



Each ESP8266 communicates directly with Firebase using the Firebase ESP8266 Client library.



Firebase acts as the central communication and synchronization layer, eliminating the requirement for direct communication between shelf-monitoring nodes or a dedicated master controller.



The communication architecture consists of:



\- \*\*ESP8266 to Firebase:\*\* Upload sensor readings and retrieve configuration data.

\- \*\*Web Dashboard to Firebase:\*\* Read monitoring logs and update inventory assignments and environmental thresholds.

\- \*\*Firebase to ESP8266:\*\* Deliver updated configuration data through database polling and a Change flag.



\## 2. Communication Architecture



```mermaid

flowchart TB

&#x20;   ESP\[ESP8266 Monitoring Node]

&#x20;   WIFI\[Wi-Fi Router]

&#x20;   DB\[(Firebase Realtime Database)]

&#x20;   WEB\[Web Dashboard]

&#x20;   USER\[Warehouse Administrator]



&#x20;   ESP <-->|Wi-Fi / Firebase SDK| WIFI

&#x20;   WIFI <-->|Internet| DB

&#x20;   WEB <-->|Firebase Web SDK| DB

&#x20;   USER <-->|Browser| WEB



&#x20;   ESP -->|Sensor Logs| DB

&#x20;   DB -->|Configuration Data| ESP



&#x20;   WEB -->|Update Item and Thresholds| DB

&#x20;   DB -->|Updated Configuration| WEB

```



\## 3. Communication Technology



| Parameter | Technology |

|---|---|

| Wireless connectivity | Wi-Fi (IEEE 802.11) |

| Microcontroller | ESP8266 |

| Cloud communication | Firebase Realtime Database |

| ESP8266 Firebase library | FirebaseESP8266 |

| Web Firebase integration | Firebase Web SDK |

| Database communication | Firebase Realtime Database API |

| Data format | JSON |

| Communication architecture | Client-server |

| Web hosting | Firebase Hosting |



The ESP8266 and website communicate with Firebase independently.



There is no direct ESP8266-to-ESP8266 communication in the current architecture.



\## 4. ESP8266 to Firebase Protocol



The ESP8266 performs two primary communication operations.



\### 4.1 Sensor Data Upload



After collecting five sensor readings at one-second intervals, the ESP8266 calculates their averages and uploads the results to Firebase.



\*\*Database path:\*\*



`/Warehouse/Logs/Shelf1`



\*\*Example payload:\*\*



```json

{

&#x20; "temperature": 14.5,

&#x20; "humidity": 72.0,

&#x20; "gas": 350,

&#x20; "timestamp": 123456

}

```



Each upload creates a new child entry using Firebase's `pushJSON()` operation.



| Field | Data Type | Description |

|---|---|---|

| temperature | Float | Average temperature in °C. |

| humidity | Float | Average relative humidity in %. |

| gas | Number | Average raw MQ-2 analog reading. |

| timestamp | Number | ESP8266 uptime in milliseconds. |



\*\*Upload sequence:\*\*



1\. Read DHT11 temperature and humidity.

2\. Read the MQ-2 analog output.

3\. Repeat the measurement process five times.

4\. Calculate average readings.

5\. Construct a JSON payload.

6\. Upload the payload to Firebase.

7\. Check the upload response for success or failure.



\### 4.2 Configuration Retrieval



The ESP8266 periodically checks Firebase for configuration changes.



The configuration is stored at:



`/Warehouse/Config/Shelf1`



The node first checks:



`/Warehouse/Config/Shelf1/Change`



This field is a Boolean synchronization flag.



\*\*Configuration update sequence:\*\*



1\. ESP8266 requests the `Change` value.

2\. If the value is `false`, the node continues using its existing configuration.

3\. If the value is `true`, the node requests the assigned item.

4\. The node retrieves the environmental thresholds.

5\. The local variables are updated.

6\. The node sets `Change` back to `false` to acknowledge the update.



\*\*Configuration example:\*\*



```json

{

&#x20; "item": "Bananas",

&#x20; "Change": true,

&#x20; "thresholds": {

&#x20;   "temperature": 15.0,

&#x20;   "humidity": 75.0,

&#x20;   "methane": 400.0

&#x20; }

}

```



\## 5. Web Dashboard to Firebase Protocol



The web dashboard uses the Firebase Web SDK to communicate directly with the Realtime Database.



\### 5.1 Reading Sensor Logs



The website listens to the shelf's log path and retrieves sensor readings.



Path:



`/Warehouse/Logs/Shelf1`



The dashboard uses this information to display:



\- Current temperature.

\- Current humidity.

\- Current gas sensor reading.

\- Historical sensor readings.

\- Recorded timestamps.



\### 5.2 Updating Shelf Configuration



When an administrator changes the assigned product or its environmental thresholds, the website updates the configuration in Firebase.



For example, assigning a new product:



```json

{

&#x20; "item": "Apples",

&#x20; "Change": true,

&#x20; "thresholds": {

&#x20;   "temperature": 4.0,

&#x20;   "humidity": 90.0,

&#x20;   "methane": 400.0

&#x20; }

}

```



The website updates the configuration and sets `Change` to `true`.



The ESP8266 detects this flag during its next configuration check and downloads the new values.



After successfully applying the configuration, the ESP8266 resets the flag to `false`.



\## 6. Configuration Synchronization Protocol



The system uses a Boolean flag-based synchronization mechanism rather than continuously downloading configuration data.



\### Synchronization Flow



```mermaid

sequenceDiagram

&#x20;   participant U as Administrator

&#x20;   participant W as Web Dashboard

&#x20;   participant F as Firebase

&#x20;   participant E as ESP8266



&#x20;   U->>W: Modify shelf assignment / thresholds

&#x20;   W->>F: Write updated configuration

&#x20;   W->>F: Set Change = true



&#x20;   Note over E: Next monitoring cycle



&#x20;   E->>F: Read Change flag

&#x20;   F-->>E: Change = true



&#x20;   E->>F: Request assigned item

&#x20;   F-->>E: Return item information



&#x20;   E->>F: Request thresholds

&#x20;   F-->>E: Return threshold values



&#x20;   Note over E: Update local configuration



&#x20;   E->>F: Set Change = false

&#x20;   F-->>E: Acknowledge update



&#x20;   Note over E: Continue monitoring

```



\### Why Use a Change Flag?



Without a synchronization flag, the ESP8266 would need to download the entire configuration repeatedly, even when nothing had changed.



The Change flag provides:



\- Reduced unnecessary database reads.

\- Lower network traffic.

\- Reduced Firebase operations.

\- More efficient configuration synchronization.



\*\*Important:\*\* The current implementation uses a shared Boolean flag per shelf. If multiple ESP8266 nodes or administrators update the same configuration concurrently, a version number or per-node acknowledgment mechanism would be more reliable.



\## 7. Sensor Acquisition and Communication Cycle



The ESP8266 follows a periodic monitoring cycle.



| Stage | Operation |

|---|---|

| 1 | Wake up from light sleep. |

| 2 | Connect to Wi-Fi if required. |

| 3 | Check the Firebase Change flag. |

| 4 | Download updated configuration if required. |

| 5 | Collect five sensor readings at one-second intervals. |

| 6 | Calculate average temperature, humidity, and gas readings. |

| 7 | Upload averaged readings to Firebase. |

| 8 | Compare readings against configured thresholds. |

| 9 | Control the ventilation servo. |

| 10 | Enter the 30-second light-sleep interval. |



```mermaid

flowchart TD

&#x20;   A\[Start Monitoring Cycle] --> B\[Connect to Wi-Fi]

&#x20;   B --> C\[Check Change Flag]

&#x20;   C --> D{Change = true?}

&#x20;   D -->|Yes| E\[Download Item and Thresholds]

&#x20;   E --> F\[Reset Change Flag]

&#x20;   D -->|No| G\[Read Sensors]

&#x20;   F --> G

&#x20;   G --> H\[Collect Five Readings]

&#x20;   H --> I\[Calculate Averages]

&#x20;   I --> J\[Upload to Firebase]

&#x20;   J --> K{Any Threshold Exceeded?}

&#x20;   K -->|Yes| L\[Servo to 90 Degrees]

&#x20;   K -->|No| M\[Servo to 0 Degrees]

&#x20;   L --> N\[Light Sleep - 30 Seconds]

&#x20;   M --> N

&#x20;   N --> A

```



\## 8. Error Handling



The communication protocol includes basic error detection through Firebase operation responses and Wi-Fi connection status.



| Error Condition | Expected Handling |

|---|---|

| Wi-Fi connection failure | LED indicates connection problems while the ESP8266 attempts to reconnect. |

| Firebase upload failure | Display the Firebase error reason in the Serial Monitor. |

| Configuration retrieval failure | Display an error and retain the existing local configuration. |

| Invalid DHT11 reading | Discard the invalid temperature/humidity sample. |

| No valid DHT11 readings | Skip the sensor upload and report an error. |



The system should retain the last successfully downloaded thresholds if Firebase becomes temporarily unavailable.



\## 9. Communication Security



The system uses Firebase as its cloud communication interface.



Recommended security measures:



\- Enable Firebase Authentication.

\- Configure Realtime Database security rules.

\- Restrict each monitoring node to its assigned shelf.

\- Restrict configuration writes to authorized administrators.

\- Avoid embedding privileged database secrets in public firmware repositories.

\- Store credentials outside publicly accessible source files.

\- Use HTTPS for cloud communication.



Firebase Web API keys are identifiers, not authorization credentials. Database access must be protected using authentication and security rules.



\## 10. Current Protocol Limitations



The following limitations apply to the current prototype:



1\. \*\*Polling-based synchronization:\*\* Configuration changes are detected during the next monitoring cycle rather than through an instantaneous push notification.



2\. \*\*MQ-2 measurement:\*\* The current firmware uploads raw analog sensor readings. These values are not calibrated methane concentrations in ppm.



3\. \*\*Timestamp:\*\* The current timestamp uses `millis()`, which represents uptime rather than actual date and time.



4\. \*\*Single-shelf implementation:\*\* The current firmware uses a fixed Shelf1 database path.



5\. \*\*Light sleep:\*\* The ESP8266 uses a 30-second light-sleep interval, not deep sleep. Actual power consumption depends on the connected peripherals and Wi-Fi behavior.



6\. \*\*Shared Change flag:\*\* A Boolean flag is sufficient for the current single-node prototype but may require improvement when the system is expanded to multiple clients.



\## 11. Future Improvements



Potential improvements to the communication protocol include:



\- Dynamic shelf identification for multiple ESP8266 nodes.

\- Server-synchronized timestamps.

\- Calibrated gas concentration measurements.

\- Configuration versioning.

\- Per-node synchronization acknowledgments.

\- Automatic reconnection and retry mechanisms.

\- More detailed device-health monitoring.

\- Authentication and shelf-specific database permissions.



These improvements will help make the communication architecture more reliable as the warehouse monitoring system scales.

