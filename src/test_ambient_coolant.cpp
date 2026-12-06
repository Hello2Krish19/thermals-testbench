#include <Arduino.h>
#include <SD.h>


// test pins (real)
const int PIN_COOLANT_TEMP_1 = 18; // A4 (J14 pin 2, net *54)
const int PIN_AIR_TEMP       = 19; // A5 (J15 pin 2, net *57)
//surprise 2nd coolant temp!
const int PIN_COOLANT_TEMP_2 = 17; // A6 (J13 pin 2, net *52)




// --- TIMING & LOGGING VARIABLES ---
const unsigned long SAMPLE_INTERVAL_MS   = 100;  // 10 Hz logging rate
const unsigned long SD_RETRY_INTERVAL_MS = 500; // Check for hot-plugged SD every 500ms
const char* CSV_HEADER = "Time(ms),Coolant1_Raw,Coolant1_V,Coolant2_Raw,Coolant2_V,Air_Raw,Air_V";
const char* LOG_FILENAME = "testlog.csv";


unsigned long lastSampleTime = 0;
unsigned long lastSdRetryTime = 0;
int flushCounter = 0;
File dataFile;
bool sdReady = false;


bool initSDCard() {
  if (!SD.begin(BUILTIN_SDCARD)) {
    return false;
  }

  dataFile = SD.open(LOG_FILENAME, FILE_WRITE);
  if (!dataFile) {
    return false;
  }

  // Explicitly seek to EOF so existing data is never truncated or overwritten
  dataFile.seek(dataFile.size());

  // Only write the CSV header if the file is brand new / empty
  if (dataFile.size() == 0) {
    dataFile.println(CSV_HEADER);
  }

  dataFile.flush();
  //for some reason doing this is illegal
  //Serial.println("SD card ready: appending to " + LOG_FILENAME);
  
  Serial.print("SD card ready: appending to ");
  Serial.println(LOG_FILENAME);
  return true;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12); // 0 - 4095 resolution


  pinMode(PIN_COOLANT_TEMP_1, INPUT);
  pinMode(PIN_COOLANT_TEMP_2, INPUT);
  pinMode(PIN_AIR_TEMP, INPUT);

  
  sdReady = initSDCard();
  if (!sdReady) {
    Serial.println("WARNING: No SD card detected. Streaming over USB Serial and retrying SD...");
  }

  Serial.println(CSV_HEADER);
}

void loop() {
  // Retry SD initialization every SD_RETRY_INTERVAL_MS if card was not present at boot
  if (!sdReady && (millis() - lastSdRetryTime >= SD_RETRY_INTERVAL_MS)) {
    lastSdRetryTime = millis();
    sdReady = initSDCard();
  }

  if (millis() - lastSampleTime >= SAMPLE_INTERVAL_MS) {
    lastSampleTime += SAMPLE_INTERVAL_MS;

    // 1. Read sensors
    int coolant1Raw = analogRead(PIN_COOLANT_TEMP_1);
    float coolant1V = coolant1Raw * (3.3f / 4095.0f);

    int coolant2Raw = analogRead(PIN_COOLANT_TEMP_2);
    float coolant2V = coolant2Raw * (3.3f / 4095.0f);

    // Read air temp (same conversion)
    int airRaw = analogRead(PIN_AIR_TEMP);
    float airV = airRaw * (3.3f / 4095.0f);
    



    // 4. Format CSV row
    String row = String(millis()) + "," +
                 String(coolant1Raw) + "," +
                 String(coolant1V, 3) + "," +
                 String(coolant2Raw) + "," +
                 String(coolant2V, 3) + "," +
                 String(airRaw) + "," +
                 String(airV, 3);

    // 5. Append to SD card (flushing to flash every 1 second / 10 samples)
    if (sdReady) {
      size_t written = dataFile.println(row);
      if (written == 0) {
        // Card was removed mid-run; fall back to retry mode
        dataFile.close();
        sdReady = false;
        Serial.println("WARNING: SD write failed (card removed?). Retrying...");
      } else {
        flushCounter++;
        if (flushCounter >= 10) {
          dataFile.flush();
          flushCounter = 0;
        }
      }
    }

    // 6. Stream live over USB Serial
    Serial.println(row);
  }
}