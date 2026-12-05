// Note all the pinouts below are inaccurate since electrical schematic was updated
//needs to be fixed

//#include <Arduino.h>
// #include <SPI.h>
// #include <SD.h>
// #include <Adafruit_MAX31865.h>

// // --- EXACT PIN DEFINITIONS FROM SCHEMATIC ---
// const int PIN_PRESSURE_1  = A3; // Teensy Pin 17 (J6)
// const int PIN_PRESSURE_2  = A2; // Teensy Pin 16 (J1)
// const int PIN_FLOW_SENSOR = 2;  // Teensy Pin 2  (J8)
// const int PIN_RTD1_CS     = 10; // Teensy Pin 10 (J3 - MAX31865 #1)
// const int PIN_RTD2_CS     = 9;  // Teensy Pin 9  (J2 - MAX31865 #2)

// // Hardware SPI automatically uses Pins 11 (SDI), 12 (SDO), 13 (CLK)
// Adafruit_MAX31865 rtd1 = Adafruit_MAX31865(PIN_RTD1_CS);
// Adafruit_MAX31865 rtd2 = Adafruit_MAX31865(PIN_RTD2_CS);

// // PT100 reference & nominal resistance
// #define RREF      430.0
// #define RNOMINAL  100.0

// // Voltage divider ratio from schematic: 15k / (10k + 15k) = 0.6
// const float DIVIDER_RATIO = 0.6f;

// // --- TIMING & LOGGING VARIABLES ---
// const unsigned long SAMPLE_INTERVAL_MS   = 100;  // 10 Hz logging rate
// const unsigned long SD_RETRY_INTERVAL_MS = 500; // Check for hot-plugged SD every 2s
// const char* CSV_HEADER = "Time(ms),Temp1_C,Temp2_C,Pressure1_V,Pressure2_V,Flow_Pulses_100ms";

// volatile int flowPulseCount = 0;
// unsigned long lastSampleTime = 0;
// unsigned long lastSdRetryTime = 0;
// int flushCounter = 0;
// File dataFile;
// bool sdReady = false;

// void countFlowPulse() {
//   flowPulseCount++;
// }

// bool initSDCard() {
//   if (!SD.begin(BUILTIN_SDCARD)) {
//     return false;
//   }

//   dataFile = SD.open("datalog.csv", FILE_WRITE);
//   if (!dataFile) {
//     return false;
//   }

//   // Explicitly seek to EOF so existing data is never truncated or overwritten
//   dataFile.seek(dataFile.size());

//   // Only write the CSV header if the file is brand new / empty
//   if (dataFile.size() == 0) {
//     dataFile.println(CSV_HEADER);
//   }

//   dataFile.flush();
//   Serial.println("SD card ready: appending to datalog.csv");
//   return true;
// }

// void setup() {
//   Serial.begin(115200);
//   analogReadResolution(12); // 0 - 4095 resolution

//   pinMode(PIN_PRESSURE_1, INPUT);
//   pinMode(PIN_PRESSURE_2, INPUT);

//   // External 2.2k pull-down resistor (R5) is already wired on Pin 2
//   pinMode(PIN_FLOW_SENSOR, INPUT);
//   attachInterrupt(digitalPinToInterrupt(PIN_FLOW_SENSOR), countFlowPulse, RISING);

//   // Initialize both 3-wire PT100 RTD amplifiers
//   rtd1.begin(MAX31865_3WIRE);
//   rtd2.begin(MAX31865_3WIRE);

//   sdReady = initSDCard();
//   if (!sdReady) {
//     Serial.println("WARNING: No SD card detected. Streaming over USB Serial and retrying SD...");
//   }

//   Serial.println(CSV_HEADER);
// }

// void loop() {
//   // Retry SD initialization every 2 seconds if card was not present at boot
//   if (!sdReady && (millis() - lastSdRetryTime >= SD_RETRY_INTERVAL_MS)) {
//     lastSdRetryTime = millis();
//     sdReady = initSDCard();
//   }

//   if (millis() - lastSampleTime >= SAMPLE_INTERVAL_MS) {
//     lastSampleTime += SAMPLE_INTERVAL_MS;

//     // 1. Read both PT100 RTD temperatures (Celsius)
//     float temp1C = rtd1.temperature(RNOMINAL, RREF);
//     float temp2C = rtd2.temperature(RNOMINAL, RREF);

//     // 2. Read both Pressure Sensors and undo the 0.6x voltage divider
//     float pinV1 = analogRead(PIN_PRESSURE_1) * (3.3f / 4095.0f);
//     float sensorV1 = pinV1 / DIVIDER_RATIO;

//     float pinV2 = analogRead(PIN_PRESSURE_2) * (3.3f / 4095.0f);
//     float sensorV2 = pinV2 / DIVIDER_RATIO;

//     // 3. Safely read and reset flow meter pulses
//     noInterrupts();
//     int currentPulses = flowPulseCount;
//     flowPulseCount = 0;
//     interrupts();

//     // 4. Format CSV row
//     String row = String(millis()) + "," +
//                  String(temp1C, 2) + "," +
//                  String(temp2C, 2) + "," +
//                  String(sensorV1, 3) + "," +
//                  String(sensorV2, 3) + "," +
//                  String(currentPulses);

//     // 5. Append to SD card (flushing to flash every 1 second / 10 samples)
//     if (sdReady) {
//       size_t written = dataFile.println(row);
//       if (written == 0) {
//         // Card was removed mid-run; fall back to retry mode
//         dataFile.close();
//         sdReady = false;
//         Serial.println("WARNING: SD write failed (card removed?). Retrying...");
//       } else {
//         flushCounter++;
//         if (flushCounter >= 10) {
//           dataFile.flush();
//           flushCounter = 0;
//         }
//       }
//     }

//     // 6. Stream live over USB Serial
//     Serial.println(row);
//   }
// }