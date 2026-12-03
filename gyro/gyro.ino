#include <Wire.h>
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

#include "MAX30105.h"
#include "heartRate.h"
#include "spo2_algorithm.h"

// ============================================================
// WIFI
// ============================================================

const char* ssid = "SAIKAT 3114";
const char* password = "sss12345";

IPAddress robotIP(192, 168, 137, 104);

const unsigned int ROBOT_PORT = 1234;
const unsigned int LOCAL_PORT = 1235;

WiFiUDP udp;

// ============================================================
// MAX30102
//
// D2 = SDA
// D1 = SCL
// ============================================================

#define MAX_SDA D2
#define MAX_SCL D1

MAX30105 sensor;

// ============================================================
// MAX30102 BUFFER
// ============================================================

#define BUFFER_SIZE 100

uint32_t irBuffer[BUFFER_SIZE];
uint32_t redBuffer[BUFFER_SIZE];

int sampleCount = 0;

// ============================================================
// HEALTH VALUES
// ============================================================

int32_t spo2 = 0;
int8_t validSpO2 = 0;

int32_t heartRate = 0;
int8_t validHeartRate = 0;

// ============================================================
// HEALTH LIMITS
// ============================================================

const int MIN_SPO2 = 95;
const int MIN_HEART_RATE = 50;
const int MAX_HEART_RATE = 200;
const uint32_t IR_FINGER_THRESHOLD = 50000; // Threshold to detect finger

// ============================================================
// HEALTH STATE
// ============================================================

bool healthOK = true;
bool healthResultAvailable = false;

// ============================================================
// MPU6500
//
// D6 = SDA
// D5 = SCL
// ============================================================

#define MPU_SDA D6
#define MPU_SCL D5
#define MPU_ADDRESS 0x68

// ============================================================
// MPU DATA
// ============================================================

int16_t ax, ay, az;
int16_t gx, gy, gz;

float pitch = 0.0;
float roll = 0.0;

const float TILT_LIMIT = 20.0;

// ============================================================
// MOVEMENT
// ============================================================

String currentMode = "stop";
int currentSpeed = 0;

// ============================================================
// TIMING
// ============================================================

const unsigned long MPU_INTERVAL = 10;
const unsigned long UDP_INTERVAL = 20;
const unsigned long SERIAL_INTERVAL = 500;

unsigned long lastMPUTime = 0;
unsigned long lastUDPSendTime = 0;
unsigned long lastSerialTime = 0;

String lastSentMode = "";
int lastSentSpeed = 9999;

// ============================================================
// SOFTWARE I2C DELAY & PINS
// ============================================================

void mpuI2CDelay() { delayMicroseconds(4); }
void mpuSDAHigh() { pinMode(MPU_SDA, INPUT_PULLUP); }
void mpuSDALow() { pinMode(MPU_SDA, OUTPUT); digitalWrite(MPU_SDA, LOW); }
void mpuSCLHigh() { pinMode(MPU_SCL, INPUT_PULLUP); }
void mpuSCLLow() { pinMode(MPU_SCL, OUTPUT); digitalWrite(MPU_SCL, LOW); }

// ============================================================
// I2C START / STOP
// ============================================================

void mpuI2CStart()
{
  mpuSDAHigh();
  mpuSCLHigh();
  mpuI2CDelay();
  mpuSDALow();
  mpuI2CDelay();
  mpuSCLLow();
  mpuI2CDelay();
}

void mpuI2CStop()
{
  mpuSDALow();
  mpuI2CDelay();
  mpuSCLHigh();
  mpuI2CDelay();
  mpuSDAHigh();
  mpuI2CDelay();
}

// ============================================================
// WRITE / READ BYTE
// ============================================================

bool mpuI2CWriteByte(uint8_t data)
{
  for (int i = 0; i < 8; i++)
  {
    if (data & 0x80) mpuSDAHigh();
    else mpuSDALow();

    mpuI2CDelay();
    mpuSCLHigh();
    mpuI2CDelay();
    mpuSCLLow();
    mpuI2CDelay();
    data <<= 1;
  }

  mpuSDAHigh();
  mpuI2CDelay();
  mpuSCLHigh();
  mpuI2CDelay();
  bool ack = (digitalRead(MPU_SDA) == LOW);
  mpuSCLLow();
  mpuI2CDelay();
  return ack;
}

uint8_t mpuI2CReadByte(bool sendACK)
{
  uint8_t data = 0;
  mpuSDAHigh();

  for (int i = 0; i < 8; i++)
  {
    data <<= 1;
    mpuSCLHigh();
    mpuI2CDelay();
    if (digitalRead(MPU_SDA)) data |= 1;
    mpuSCLLow();
    mpuI2CDelay();
  }

  if (sendACK) mpuSDALow();
  else mpuSDAHigh();

  mpuSCLHigh();
  mpuI2CDelay();
  mpuSCLLow();
  mpuI2CDelay();
  mpuSDAHigh();

  return data;
}

// ============================================================
// MPU REGISTERS
// ============================================================

bool writeMPURegister(uint8_t reg, uint8_t value)
{
  mpuI2CStart();
  if (!mpuI2CWriteByte((MPU_ADDRESS << 1) | 0)) { mpuI2CStop(); return false; }
  if (!mpuI2CWriteByte(reg)) { mpuI2CStop(); return false; }
  if (!mpuI2CWriteByte(value)) { mpuI2CStop(); return false; }
  mpuI2CStop();
  return true;
}

bool readMPURegisters(uint8_t reg, uint8_t* data, uint8_t length)
{
  mpuI2CStart();
  if (!mpuI2CWriteByte((MPU_ADDRESS << 1) | 0)) { mpuI2CStop(); return false; }
  if (!mpuI2CWriteByte(reg)) { mpuI2CStop(); return false; }
  mpuI2CStart();
  if (!mpuI2CWriteByte((MPU_ADDRESS << 1) | 1)) { mpuI2CStop(); return false; }

  for (uint8_t i = 0; i < length; i++)
  {
    data[i] = mpuI2CReadByte(i < length - 1);
  }
  mpuI2CStop();
  return true;
}

bool mpuDeviceExists()
{
  mpuI2CStart();
  bool ack = mpuI2CWriteByte((MPU_ADDRESS << 1) | 0);
  mpuI2CStop();
  return ack;
}

bool initializeMPU()
{
  Serial.println("\nInitializing MPU6500...");
  if (!mpuDeviceExists())
  {
    Serial.println("MPU6500 NOT FOUND!");
    return false;
  }
  Serial.println("MPU6500 FOUND at 0x68");

  if (!writeMPURegister(0x6B, 0x00)) { Serial.println("MPU wake failed!"); return false; }
  writeMPURegister(0x1C, 0x00); // Accelerometer ±2g
  writeMPURegister(0x1B, 0x00); // Gyroscope ±250 deg/s
  writeMPURegister(0x1A, 0x03); // Low pass filter
  
  Serial.println("MPU6500 initialized.");
  return true;
}

bool readMPU()
{
  uint8_t data[14];
  if (!readMPURegisters(0x3B, data, 14)) return false;

  ax = (int16_t)((data[0] << 8) | data[1]);
  ay = (int16_t)((data[2] << 8) | data[3]);
  az = (int16_t)((data[4] << 8) | data[5]);
  gx = (int16_t)((data[8] << 8) | data[9]);
  gy = (int16_t)((data[10] << 8) | data[11]);
  gz = (int16_t)((data[12] << 8) | data[13]);
  return true;
}

void calculateTilt()
{
  float axg = ax / 16384.0;
  float ayg = ay / 16384.0;
  float azg = az / 16384.0;

  pitch = atan2(axg, sqrt(ayg * ayg + azg * azg)) * 180.0 / PI;
  roll = atan2(ayg, sqrt(axg * axg + azg * azg)) * 180.0 / PI;
}

// ============================================================
// UPDATE MOVEMENT
// ============================================================

void updateMovementFromTilt()
{
  if (healthResultAvailable && !healthOK)
  {
    currentMode = "stop";
    currentSpeed = 0;
    return;
  }

  if (roll > TILT_LIMIT) { currentMode = "normal"; currentSpeed = 180; }
  else if (roll < -TILT_LIMIT) { currentMode = "normal"; currentSpeed = -180; }
  else if (pitch > TILT_LIMIT) { currentMode = "left"; currentSpeed = 150; }
  else if (pitch < -TILT_LIMIT) { currentMode = "right"; currentSpeed = 150; }
  else { currentMode = "stop"; currentSpeed = 0; }
}

void sendMovement()
{
  unsigned long now = millis();

  if (healthResultAvailable && !healthOK)
  {
    currentMode = "stop";
    currentSpeed = 0;
  }

  bool changed = (currentMode != lastSentMode || currentSpeed != lastSentSpeed);
  bool refresh = (now - lastUDPSendTime >= UDP_INTERVAL);

  if (!changed && !refresh) return;

  String command = currentMode + ":" + String(currentSpeed);
  udp.beginPacket(robotIP, ROBOT_PORT);
  udp.print(command);
  udp.endPacket();

  lastSentMode = currentMode;
  lastSentSpeed = currentSpeed;
  lastUDPSendTime = now;
}

void emergencyStop()
{
  currentMode = "stop";
  currentSpeed = 0;
  udp.beginPacket(robotIP, ROBOT_PORT);
  udp.print("stop:0");
  udp.endPacket();

  lastSentMode = "stop";
  lastSentSpeed = 0;
  lastUDPSendTime = millis();

  Serial.println("\n********************************");
  Serial.println("HEALTH BAD -> CAR STOPPED");
  Serial.println("********************************");
}

// ============================================================
// PROCESS MAX30102
// ============================================================

void processMAX30102()
{
  sensor.check();

  while (sensor.available())
  {
    uint32_t irValue = sensor.getIR();
    uint32_t redValue = sensor.getRed();
    sensor.nextSample();

    // --------------------------------------------------------
    // FINGER DETECTION THRESHOLD
    // --------------------------------------------------------
    if (irValue < IR_FINGER_THRESHOLD)
    {
      // No finger detected. Reset buffer immediately.
      // This prevents mixing empty air readings with finger readings,
      // which causes the SpO2 algorithm to return "invalid".
      sampleCount = 0; 
      yield();
      continue; 
    }

    // --------------------------------------------------------
    // GET DATA
    // --------------------------------------------------------
    redBuffer[sampleCount] = redValue;
    irBuffer[sampleCount] = irValue;
    sampleCount++;

    // --------------------------------------------------------
    // 100 CONTIGUOUS SAMPLES REACHED
    // --------------------------------------------------------
    if (sampleCount >= BUFFER_SIZE)
    {
      calculateHealth();
      sampleCount = 0; // Start filling the next batch from index 0
    }

    yield();
  }
}

// ============================================================
// CALCULATE HEALTH
// ============================================================

void calculateHealth()
{
  int32_t newSpO2;
  int8_t newValidSpO2;
  int32_t newHeartRate;
  int8_t newValidHeartRate;

  maxim_heart_rate_and_oxygen_saturation(
    irBuffer, BUFFER_SIZE, redBuffer,
    &newSpO2, &newValidSpO2,
    &newHeartRate, &newValidHeartRate
  );

  bool validResult = newValidHeartRate && newValidSpO2 && 
                     newHeartRate > 0 && newSpO2 >= 70 && newSpO2 <= 100;

  if (!validResult)
  {
    Serial.println("\nMAX30102: Invalid reading - Keep finger still...");
    return;
  }

  heartRate = newHeartRate;
  spo2 = newSpO2;
  validHeartRate = newValidHeartRate;
  validSpO2 = newValidSpO2;

  bool newHealthOK = heartRate >= MIN_HEART_RATE && 
                     heartRate <= MAX_HEART_RATE && 
                     spo2 >= MIN_SPO2;

  bool previousHealthOK = healthOK;
  healthOK = newHealthOK;
  healthResultAvailable = true;

  Serial.println("\n======================================");
  Serial.print("Heart Rate : "); Serial.print(heartRate); Serial.println(" BPM");
  Serial.print("SpO2       : "); Serial.print(spo2); Serial.println(" %");

  if (healthOK)
  {
    Serial.println("HEALTH     : GOOD");
    Serial.println("GYRO       : ENABLED");
  }
  else
  {
    Serial.println("HEALTH     : NOT GOOD");
    Serial.println("GYRO       : BLOCKED");
  }
  Serial.println("======================================");

  if (previousHealthOK && !healthOK)
  {
    emergencyStop();
    return;
  }

  if (!previousHealthOK && healthOK)
  {
    Serial.println("HEALTH RECOVERED\nGYRO CONTROL RESUMED");
    updateMovementFromTilt();
    sendMovement();
  }
}

// ============================================================
// INITIALIZE SENSORS & WIFI
// ============================================================

bool initializeMAX30102()
{
  Serial.println("\nInitializing MAX30102...");
  Wire.begin(MAX_SDA, MAX_SCL);

  if (!sensor.begin(Wire, I2C_SPEED_FAST))
  {
    Serial.println("MAX30102 NOT FOUND!");
    return false;
  }
  Serial.println("MAX30102 FOUND!");

  byte ledBrightness = 60;
  byte sampleAverage = 4;
  byte ledMode = 2;
  int sampleRate = 100;
  int pulseWidth = 411;
  int adcRange = 4096;

  sensor.setup(ledBrightness, sampleAverage, ledMode, sampleRate, pulseWidth, adcRange);
  sensor.setPulseAmplitudeRed(0x1F);
  sensor.setPulseAmplitudeIR(0x1F);
  sensor.setPulseAmplitudeGreen(0);

  Serial.println("Sensor ready.");
  return true;
}

void connectWiFi()
{
  Serial.println("\nConnecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(200);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("Controller IP: "); Serial.println(WiFi.localIP());
  Serial.print("Robot IP: "); Serial.println(robotIP);
  udp.begin(LOCAL_PORT);
}

void setup()
{
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n==========================================");
  Serial.println(" REAL-TIME GYRO + HEALTH CONTROLLER");
  Serial.println("==========================================");

  pinMode(MPU_SDA, INPUT_PULLUP);
  pinMode(MPU_SCL, INPUT_PULLUP);

  connectWiFi();

  if (!initializeMAX30102()) Serial.println("MAX30102 init failed!");
  if (!initializeMPU()) Serial.println("MPU6500 init failed!");

  healthOK = true;
  healthResultAvailable = false;
  currentMode = "stop";
  currentSpeed = 0;

  udp.beginPacket(robotIP, ROBOT_PORT);
  udp.print("stop:0");
  udp.endPacket();
  lastSentMode = "stop";
  lastSentSpeed = 0;

  Serial.println("\n==========================================");
  Serial.println("SYSTEM READY");
  Serial.println("MAX30102: BACKGROUND");
  Serial.println("MPU6500 : REAL-TIME");
  Serial.println("==========================================");
}

void loop()
{
  unsigned long now = millis();

  processMAX30102();

  if (now - lastMPUTime >= MPU_INTERVAL)
  {
    lastMPUTime = now;
    if (readMPU())
    {
      calculateTilt();
      updateMovementFromTilt();
    }
  }

  sendMovement();

  if (now - lastSerialTime >= SERIAL_INTERVAL)
  {
    lastSerialTime = now;
    Serial.print("HR: ");
    if (validHeartRate && heartRate > 0) { Serial.print(heartRate); Serial.print(" BPM"); }
    else Serial.print("--");

    Serial.print(" | SpO2: ");
    if (validSpO2 && spo2 > 0) { Serial.print(spo2); Serial.print(" %"); }
    else Serial.print("--");

    Serial.print(" | Health: ");
    if (!healthResultAvailable) Serial.print("WAITING");
    else if (healthOK) Serial.print("GOOD");
    else Serial.print("BAD");

    Serial.print(" | Pitch: "); Serial.print(pitch, 1);
    Serial.print(" | Roll: "); Serial.print(roll, 1);
    Serial.print(" | CMD: "); Serial.print(currentMode); Serial.print(":"); Serial.println(currentSpeed);
  }

  yield();
}