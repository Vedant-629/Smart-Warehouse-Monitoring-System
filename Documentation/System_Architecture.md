\# System Architecture



\## 1. Project Overview



The \*\*IoT-Based Smart Warehouse Monitoring and Management System\*\* is designed to monitor and manage the environmental conditions of individual warehouse storage shelves.



The system uses distributed ESP8266-based monitoring nodes to collect environmental data, detect potentially harmful storage conditions, and automatically control ventilation using servo motors.



A centralized Firebase Realtime Database stores sensor readings, inventory information, and configurable environmental thresholds. A web-based dashboard hosted on Firebase Hosting allows users to monitor warehouse conditions, manage inventory assignments, and modify storage thresholds remotely.



The architecture is designed to be scalable, allowing additional monitoring nodes and shelves to be integrated into the system.



\## 2. System Architecture Diagram



```mermaid

flowchart TB

&#x20;   USER\[Warehouse Administrator]



&#x20;   subgraph CLOUD\["Cloud Infrastructure"]

&#x20;       WEB\[Web Dashboard]

&#x20;       FB\[Firebase Realtime Database]

&#x20;       HOST\[Firebase Hosting]



&#x20;       HOST --> WEB

&#x20;       WEB <-->|Read / Write| FB

&#x20;   end



&#x20;   subgraph SHELF\["Shelf 1 - Monitoring Node"]

&#x20;       ESP\[ESP8266]

&#x20;       DHT\[DHT11 Sensor]

&#x20;       MQ\[MQ-2 Gas Sensor]

&#x20;       SERVO\[Servo Motor - Vent Control]

&#x20;       LED\[Status LED]



&#x20;       DHT --> ESP

&#x20;       MQ --> ESP

&#x20;       ESP --> SERVO

&#x20;       ESP --> LED

&#x20;   end



&#x20;   WIFI\[Wi-Fi Router]



&#x20;   USER <-->|Browser| WEB

&#x20;   ESP <-->|Wi-Fi / Internet| WIFI

&#x20;   WIFI <-->|Internet| FB

```



\## 3. Hardware Components



| Component | Purpose |

|---|---|

| ESP8266 | Main processing and wireless communication unit for each shelf. |

| DHT11 | Measures temperature and relative humidity. |

| MQ-2 | Detects combustible gases and provides an analog sensor reading. |

| Servo Motor | Controls the ventilation flap above the storage shelf. |

| LED | Indicates the node's connection status. |

| Wi-Fi Router | Provides wireless connectivity between ESP8266 nodes and Firebase. |



\### Hardware Allocation



Each shelf has its own dedicated ESP8266 monitoring node.



For the current implementation, Shelf 1 contains:



\- 1 × ESP8266

\- 1 × DHT11 temperature and humidity sensor

\- 1 × MQ-2 gas sensor

\- 1 × Servo motor

\- 1 × Status LED



This distributed arrangement allows each shelf to monitor and regulate its own environment independently.



\## 4. Software Architecture



The software consists of three primary layers.



\### 4.1 Edge Layer – ESP8266



The ESP8266 acts as the local monitoring and control unit.



Its responsibilities include:



1\. Connecting to the warehouse Wi-Fi network.

2\. Reading temperature and humidity from the DHT11.

3\. Reading the analog output of the MQ-2 sensor.

4\. Collecting five sensor readings at one-second intervals.

5\. Calculating average sensor readings.

6\. Uploading the averaged readings to Firebase.

7\. Comparing readings against configured environmental thresholds.

8\. Controlling the servo motor based on threshold violations.

9\. Checking Firebase for updated inventory assignments and thresholds.

10\. Entering a 30-second light-sleep interval between monitoring cycles.



\### 4.2 Cloud Layer – Firebase



Firebase Realtime Database serves as the central data storage and synchronization layer.



It maintains two major categories of information:



\- \*\*Configuration Data:\*\* Stores shelf assignments, item information, and environmental thresholds.

\- \*\*Monitoring Logs:\*\* Stores historical sensor readings collected by the ESP8266 nodes.



Firebase also enables communication between the web dashboard and the ESP8266 nodes without requiring a dedicated master microcontroller.



\### 4.3 Application Layer – Web Dashboard



The web dashboard provides a user interface for warehouse management.



Its primary responsibilities include:



\- Displaying current environmental readings.

\- Displaying historical sensor logs.

\- Showing the item assigned to each shelf.

\- Displaying configured environmental thresholds.

\- Allowing users to update shelf assignments.

\- Allowing users to modify temperature, humidity, and gas thresholds.

\- Triggering configuration synchronization through the Firebase Change flag.



The website is deployed using Firebase Hosting.



\## 5. Database Architecture



The system uses Firebase Realtime Database with the following logical structure:



```json

{

&#x20; "Warehouse": {

&#x20;   "Config": {

&#x20;     "Shelf1": {

&#x20;       "item": "Bananas",

&#x20;       "Change": false,

&#x20;       "thresholds": {

&#x20;         "temperature": 15.0,

&#x20;         "humidity": 75.0,

&#x20;         "methane": 400.0

&#x20;       }

&#x20;     }

&#x20;   },

&#x20;   "Logs": {

&#x20;     "Shelf1": {

&#x20;       "log\_id\_1": {

&#x20;         "temperature": 14.5,

&#x20;         "humidity": 72.0,

&#x20;         "gas": 350,

&#x20;         "timestamp": 123456

&#x20;       }

&#x20;     }

&#x20;   }

&#x20; }

}

```



\### Configuration Data



Path:



`/Warehouse/Config/Shelf1`



| Field | Description |

|---|---|

| item | Name of the product stored on the shelf. |

| Change | Boolean flag indicating whether the ESP8266 should refresh its configuration. |

| thresholds/temperature | Maximum configured temperature. |

| thresholds/humidity | Maximum configured humidity. |

| thresholds/methane | Configured gas sensor threshold. |



\### Monitoring Logs



Logical path:



`/Warehouse/Logs/Shelf1`



Each log entry contains:



\- Temperature

\- Humidity

\- Gas sensor reading

\- Timestamp



The timestamp in the current firmware is based on `millis()`, representing the ESP8266's uptime rather than actual calendar time.



\## 6. System Operation



The monitoring process follows this sequence:



1\. The ESP8266 starts and initializes its sensors and servo motor.

2\. It connects to the configured Wi-Fi network.

3\. It initializes Firebase communication.

4\. It checks the `Change` flag in Firebase.

5\. If `Change` is true, it downloads the assigned item and updated environmental thresholds.

6\. It collects five sensor readings at one-second intervals.

7\. It calculates the average temperature, humidity, and gas readings.

8\. It uploads the averaged readings to Firebase.

9\. It compares the readings against the configured thresholds.

10\. If any reading exceeds its threshold, the servo moves to 90 degrees.

11\. Otherwise, the servo remains at 0 degrees.

12\. The ESP8266 enters its 30-second light-sleep interval.

13\. The monitoring cycle repeats.



\## 7. Automatic Ventilation Control



The system uses threshold-based ventilation control.



| Condition | Servo Position |

|---|---|

| All readings within configured thresholds | 0° |

| Temperature exceeds threshold | 90° |

| Humidity exceeds threshold | 90° |

| Gas reading exceeds threshold | 90° |



The servo controls a physical ventilation flap, allowing increased airflow when environmental conditions exceed the configured limits.



The control logic is implemented locally on the ESP8266, so ventilation decisions do not depend on the availability of Firebase after the sensor readings have been collected.



\## 8. Scalability



The architecture supports multiple independent shelf-monitoring nodes.



For example:



```text

Warehouse

│

├── Shelf 1

│   └── ESP8266\_1

│       ├── DHT11

│       ├── MQ-2

│       └── Servo

│

├── Shelf 2

│   └── ESP8266\_2

│       ├── DHT11

│       ├── MQ-2

│       └── Servo

│

└── Shelf 3

&#x20;   └── ESP8266\_3

&#x20;       ├── DHT11

&#x20;       ├── MQ-2

&#x20;       └── Servo

```



Each node communicates directly with Firebase over Wi-Fi. No dedicated master ESP32 is required in this architecture.



New shelves can be integrated by adding their configuration and log paths to Firebase and assigning the corresponding shelf identifier in the node firmware.



\## 9. Current Implementation Scope



The current prototype implements:



\- Single-shelf monitoring using ESP8266.

\- Temperature and humidity monitoring using DHT11.

\- Analog gas sensing using MQ-2.

\- Firebase Realtime Database integration.

\- Remote configuration updates using a Change flag.

\- Automatic servo-based ventilation.

\- Periodic sensor acquisition and light-sleep operation.

\- Firebase-hosted web dashboard.



The architecture is intended to support expansion to multiple shelves and additional warehouse-management features.

