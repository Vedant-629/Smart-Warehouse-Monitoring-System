#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#include <DHT.h>
#include <Servo.h>

// === Pin definitions ===
#define DHTPIN 14       // DHT11 data pin
#define DHTTYPE DHT11
#define MQ2_PIN A0      // MQ2 analog output
#define SERVO_PIN 12    // Servo control pin
#define LED_PIN 13      // LED pin (status indicator)

// === WiFi credentials ===
const char* ssid = "motorola edge 50 pro";
const char* password = "chilling29";

// === Firebase credentials ===
#define FIREBASE_HOST "warehouse-cecf3-default-rtdb.asia-southeast1.firebasedatabase.app"
#define FIREBASE_AUTH "4aFm6dGYIzxDJHDQ3o4uSQZeNtFgFXgpBozRUQee"

// === Thresholds (will be updated from Firebase) ===
float TEMP_THRESHOLD = 15.0;      // Temperature threshold for Bananas
float HUM_THRESHOLD = 75.0;       // Humidity threshold for Bananas
float GAS_THRESHOLD = 400.0;      // Gas threshold for Bananas

DHT dht(DHTPIN, DHTTYPE);
Servo servo;

// Firebase Objects
FirebaseData fbdo;
FirebaseConfig config;
FirebaseAuth auth;

// Current item being monitored
String currentItem = "";  // Stores the currently assigned item name

void connectToWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);

  unsigned long lastBlink = 0;
  bool ledState = LOW;
  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED) {
    unsigned long currentMillis = millis();

    // After 15 seconds of trying, start fast blinking
    if (currentMillis - startTime < 15000) {
      if (currentMillis - lastBlink >= 500) {  // Slow blink while connecting
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
        lastBlink = currentMillis;
      }
    } else {
      if (currentMillis - lastBlink >= 100) {  // Fast blink after 15s (connection issue)
        ledState = !ledState;
        digitalWrite(LED_PIN, ledState);
        lastBlink = currentMillis;
      }
    }

    delay(10);
  }

  // Stay ON when connected
  digitalWrite(LED_PIN, HIGH);
  Serial.println("\n✅ Connected to WiFi!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
}

void uploadToFirebase(float temp, float hum, float gas) {
  String path = "/Warehouse/logs/Shelf1";
  FirebaseJson json;

  json.set("temperature", temp);
  json.set("humidity", hum);
  json.set("gas", gas);
  json.set("timestamp", millis());

  if (Firebase.pushJSON(fbdo, path, json)) {
    Serial.println("✅ Data uploaded to Firebase successfully");
  } else {
    Serial.println("❌ Upload failed: " + fbdo.errorReason());
  }
}

int calculateServoAngle(float temp, float hum, float gas) {
  // If ANY parameter exceeds its threshold → vent opens to 90°
  if (temp > TEMP_THRESHOLD || hum > HUM_THRESHOLD || gas > GAS_THRESHOLD) {
    return 90;   // Critical ventilation
  }

  // Otherwise → vent stays closed at 0°
  return 0;
}

void checkAndUpdateItem() {
  Serial.println("\n--- Checking assigned item (Change flag) ---");

  const String changePath = "/Warehouse/Config/Shelf1/Change";

  // Read the Change flag (expecting a boolean in the DB)
  if (!Firebase.getBool(fbdo, changePath)) {
    // If getBool fails, report reason and exit (no change)
    Serial.print("Could not read Change flag: ");
    Serial.println(fbdo.errorReason());
    return;
  }

  bool changeFlag = fbdo.boolData();
  Serial.print("Change flag value at ");
  Serial.print(changePath);
  Serial.print(": ");
  Serial.println(changeFlag ? "true" : "false");

  if (!changeFlag) {
    Serial.println("✅ No change requested. Continuing with current thresholds/item.");
    return;
  }

  // If Change == true, read item and thresholds and apply them.
  Serial.println("🔄 Change requested — updating item & thresholds from Firebase...");

  // 1) Read item
  String itemPath = "/Warehouse/Config/Shelf1/item";
  if (Firebase.getString(fbdo, itemPath)) {
    String newItem = fbdo.stringData();
    Serial.print("Assigned item from DB: ");
    Serial.println(newItem);
    currentItem = newItem;       // update currentItem
  } else {
    Serial.print("❌ Failed to read item: ");
    Serial.println(fbdo.errorReason());
    // continue to attempt reading thresholds even if item read failed
  }

  // 2) Read thresholds
  String thresholdPath = "/Warehouse/Config/Shelf1/thresholds";
  if (Firebase.getJSON(fbdo, thresholdPath)) {
    FirebaseJson json = fbdo.jsonObject();
    FirebaseJsonData tempData, humData, gasData;

    json.get(tempData, "temperature");
    json.get(humData, "humidity");
    json.get(gasData, "methane");

    if (tempData.success) {
      TEMP_THRESHOLD = tempData.floatValue;
      Serial.print("  Temperature threshold: ");
      Serial.println(TEMP_THRESHOLD);
    } else {
      Serial.println("  Temperature threshold: not found in DB");
    }

    if (humData.success) {
      HUM_THRESHOLD = humData.floatValue;
      Serial.print("  Humidity threshold: ");
      Serial.println(HUM_THRESHOLD);
    } else {
      Serial.println("  Humidity threshold: not found in DB");
    }

    if (gasData.success) {
      GAS_THRESHOLD = gasData.floatValue;
      Serial.print("  Gas threshold: ");
      Serial.println(GAS_THRESHOLD);
    } else {
      Serial.println("  Gas threshold: not found in DB");
    }

    Serial.println("✅ Thresholds updated successfully!");
  } else {
    Serial.print("❌ Failed to read thresholds: ");
    Serial.println(fbdo.errorReason());
  }

  // 3) Acknowledge the change by setting the flag back to false
  if (Firebase.setBool(fbdo, changePath, false)) {
    Serial.print("✅ Acknowledged change at ");
    Serial.println(changePath);
  } else {
    Serial.print("⚠️ Failed to acknowledge change at ");
    Serial.print(changePath);
    Serial.print(": ");
    Serial.println(fbdo.errorReason());
  }
}

void setup() {
  Serial.begin(9600);
  Serial.println("\n=== Warehouse Shelf 1 Monitor ===");
  
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  dht.begin();
  servo.attach(SERVO_PIN);
  servo.write(0);  // Start with vent closed

  // Connect to WiFi
  connectToWiFi();

  // Setup Firebase
  config.host = FIREBASE_HOST;
  config.signer.tokens.legacy_token = FIREBASE_AUTH;
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("✅ Firebase initialized");
}

void loop() {
  // Check if item has changed and update thresholds
  checkAndUpdateItem();
  
  Serial.println("\n--- Taking 5 sensor readings ---");
  
  // Variables for averaging
  float tempSum = 0;
  float humSum = 0;
  float gasSum = 0;
  int validReadings = 0;

  // Take 5 readings with 1 second interval
  for (int i = 0; i < 5; i++) {
    float temp = dht.readTemperature();
    float hum = dht.readHumidity();
    int gas = analogRead(MQ2_PIN);

    // Check if DHT reading is valid
    if (!isnan(temp) && !isnan(hum)) {
      tempSum += temp;
      humSum += hum;
      gasSum += gas;
      validReadings++;
      
      Serial.print("Reading ");
      Serial.print(i + 1);
      Serial.print(": Temp=");
      Serial.print(temp);
      Serial.print("°C, Hum=");
      Serial.print(hum);
      Serial.print("%, Gas=");
      Serial.println(gas);
    } else {
      Serial.print("Reading ");
      Serial.print(i + 1);
      Serial.println(": ⚠️ DHT sensor read failed!");
    }

    delay(1000);  // 1 second between readings
  }

  // Calculate averages if we have valid readings
  if (validReadings > 0) {
    float avgTemp = tempSum / validReadings;
    float avgHum = humSum / validReadings;
    float avgGas = gasSum / validReadings;

    Serial.println("\n=== AVERAGES ===");
    Serial.print("Temperature: ");
    Serial.print(avgTemp);
    Serial.println("°C");
    Serial.print("Humidity: ");
    Serial.print(avgHum);
    Serial.println("%");
    Serial.print("Gas Level: ");
    Serial.println(avgGas);

    // Upload to Firebase
    uploadToFirebase(avgTemp, avgHum, avgGas);

    // Calculate and set servo angle
    int angle = calculateServoAngle(avgTemp, avgHum, avgGas);
    servo.write(angle);
    Serial.print("🔧 Servo angle set to: ");
    Serial.print(angle);
    Serial.println("°");

    // Show alert if thresholds exceeded
    if (avgTemp > TEMP_THRESHOLD || avgHum > HUM_THRESHOLD || avgGas > GAS_THRESHOLD) {
      Serial.println("🚨 ALERT: Threshold exceeded!");
    } else {
      Serial.println("✅ All conditions normal");
    }

  } else {
    Serial.println("❌ No valid sensor readings!");
  }

  Serial.println("\n💤 Entering light sleep for 30 seconds...");
  digitalWrite(LED_PIN, LOW);  // Turn off LED during sleep
  
  wifi_set_sleep_type(LIGHT_SLEEP_T);
  delay(30000);  // Light sleep for 30 seconds
  
  digitalWrite(LED_PIN, HIGH);  // Turn LED back on after waking up
  Serial.println("⏰ Woke up from light sleep!");
}

this is the current code and current data structure in this code make change in the threashold changing part such that if in warehouse/config/shelf1/chnage = true then change the threashold and item value specificaly in this code snippet

void checkAndUpdateItem() {
  Serial.println("\n--- Checking assigned item ---");
  
  // Get the assigned item from Firebase
  String itemPath = "/Warehouse/Config/Shelf1/item";
  
  if (Firebase.getString(fbdo, itemPath)) {
    String newItem = fbdo.stringData();
    Serial.print("Assigned item: ");
    Serial.println(newItem);
    
    // Check if item has changed
    if (newItem != currentItem) {
      Serial.println("🔄 Item changed! Updating thresholds...");
      currentItem = newItem;
      
      // Fetch new thresholds from Firebase
      String thresholdPath = "/Warehouse/Config/Shelf1/thresholds";
      
      if (Firebase.getJSON(fbdo, thresholdPath)) {
        FirebaseJson json = fbdo.jsonObject();
        FirebaseJsonData tempData, humData, gasData;
        
        json.get(tempData, "temperature");
        json.get(humData, "humidity");
        json.get(gasData, "methane");
        
        if (tempData.success) {
          TEMP_THRESHOLD = tempData.floatValue;
          Serial.print("  Temperature threshold: ");
          Serial.println(TEMP_THRESHOLD);
        }
        
        if (humData.success) {
          HUM_THRESHOLD = humData.floatValue;
          Serial.print("  Humidity threshold: ");
          Serial.println(HUM_THRESHOLD);
        }
        
        if (gasData.success) {
          GAS_THRESHOLD = gasData.floatValue;
          Serial.print("  Gas threshold: ");
          Serial.println(GAS_THRESHOLD);
        }
        
        Serial.println("✅ Thresholds updated successfully!");
      } else {
        Serial.println("❌ Failed to read thresholds: " + fbdo.errorReason());
      }
    } else {
      Serial.println("✅ Item unchanged, continuing with current thresholds");
    }
  } else {
    Serial.println("❌ Failed to read assigned item: " + fbdo.errorReason());
  }
}

dont make any other changes in the code