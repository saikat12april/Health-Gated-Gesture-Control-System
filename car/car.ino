#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

// ============================================================
// WIFI
// ============================================================

const char* ssid = "your_ssid";
const char* password = "your_password";


// ============================================================
// MOTOR DRIVER PINS
// ============================================================

// RIGHT MOTOR
#define IN1 D1
#define IN2 D2
#define ENA D5

// LEFT MOTOR
#define IN3 D6
#define IN4 D7
#define ENB D0


// ============================================================
// UDP
// ============================================================

WiFiUDP udp;

const unsigned int localUdpPort = 1234;

char incomingPacket[255];


// ============================================================
// SAFETY
// ============================================================

// Robot stops only if communication is completely lost.
// This is NOT a movement timer.
//
// Dashboard/controller sends commands every 100 ms.
// 2000 ms gives plenty of margin.

unsigned long lastCommandTime = 0;

const unsigned long COMMUNICATION_TIMEOUT = 2000;


// ============================================================
// MOTOR CONTROL
// ============================================================

void setMotor(
  int in1,
  int in2,
  int en,
  int speed
)
{
  speed = constrain(
    speed,
    -255,
    255
  );


  // ----------------------------------------------------------
  // FORWARD
  // ----------------------------------------------------------

  if (speed > 0)
  {
    digitalWrite(
      in1,
      HIGH
    );

    digitalWrite(
      in2,
      LOW
    );

    analogWrite(
      en,
      speed
    );
  }


  // ----------------------------------------------------------
  // BACKWARD
  // ----------------------------------------------------------

  else if (speed < 0)
  {
    digitalWrite(
      in1,
      LOW
    );

    digitalWrite(
      in2,
      HIGH
    );

    analogWrite(
      en,
      -speed
    );
  }


  // ----------------------------------------------------------
  // STOP
  // ----------------------------------------------------------

  else
  {
    analogWrite(
      en,
      0
    );

    digitalWrite(
      in1,
      LOW
    );

    digitalWrite(
      in2,
      LOW
    );
  }
}


// ============================================================
// STOP BOTH MOTORS
// ============================================================

void stopMotors()
{
  setMotor(
    IN1,
    IN2,
    ENA,
    0
  );

  setMotor(
    IN3,
    IN4,
    ENB,
    0
  );
}


// ============================================================
// FORWARD / BACKWARD
// ============================================================

void moveNormal(int speed)
{
  setMotor(
    IN1,
    IN2,
    ENA,
    speed
  );

  setMotor(
    IN3,
    IN4,
    ENB,
    speed
  );
}


// ============================================================
// TURN LEFT
// ============================================================

void turnLeft(int speed)
{
  speed = abs(speed);

  // Right motor backward
  setMotor(
    IN1,
    IN2,
    ENA,
    -speed
  );

  // Left motor forward
  setMotor(
    IN3,
    IN4,
    ENB,
    speed
  );
}


// ============================================================
// TURN RIGHT
// ============================================================

void turnRight(int speed)
{
  speed = abs(speed);

  // Right motor forward
  setMotor(
    IN1,
    IN2,
    ENA,
    speed
  );

  // Left motor backward
  setMotor(
    IN3,
    IN4,
    ENB,
    -speed
  );
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
  Serial.begin(115200);

  delay(500);


  Serial.println();
  Serial.println("======================================");
  Serial.println("       ESP8266 ROBOT CONTROLLER");
  Serial.println("======================================");


  // ==========================================================
  // MOTOR PINS
  // ==========================================================

  pinMode(
    IN1,
    OUTPUT
  );

  pinMode(
    IN2,
    OUTPUT
  );

  pinMode(
    ENA,
    OUTPUT
  );


  pinMode(
    IN3,
    OUTPUT
  );

  pinMode(
    IN4,
    OUTPUT
  );

  pinMode(
    ENB,
    OUTPUT
  );


  // ==========================================================
  // INITIAL STOP
  // ==========================================================

  stopMotors();


  // ==========================================================
  // WIFI
  // ==========================================================

  WiFi.begin(
    ssid,
    password
  );


  Serial.print(
    "Connecting to WiFi"
  );


  while (
    WiFi.status() != WL_CONNECTED
  )
  {
    delay(500);

    Serial.print(".");
  }


  Serial.println();

  Serial.println(
    "WiFi connected!"
  );


  Serial.print(
    "Robot IP: "
  );

  Serial.println(
    WiFi.localIP()
  );


  // ==========================================================
  // UDP
  // ==========================================================

  udp.begin(
    localUdpPort
  );


  Serial.print(
    "Listening UDP on port: "
  );

  Serial.println(
    localUdpPort
  );


  // Start timeout timer
  lastCommandTime = millis();


  Serial.println();
  Serial.println(
    "Robot READY"
  );

  Serial.println(
    "Waiting for commands..."
  );

  Serial.println(
    "======================================");
}


// ============================================================
// LOOP
// ============================================================

void loop()
{
  // ==========================================================
  // CHECK UDP PACKET
  // ==========================================================

  int packetSize = udp.parsePacket();


  if (packetSize > 0)
  {
    int len = udp.read(
      incomingPacket,
      sizeof(incomingPacket) - 1
    );


    if (len > 0)
    {
      incomingPacket[len] = '\0';
    }
    else
    {
      return;
    }


    // --------------------------------------------------------
    // UPDATE COMMUNICATION TIMER
    // --------------------------------------------------------

    lastCommandTime = millis();


    // --------------------------------------------------------
    // DISPLAY RECEIVED COMMAND
    // --------------------------------------------------------

    Serial.print(
      "Received: "
    );

    Serial.println(
      incomingPacket
    );


    // ========================================================
    // PARSE COMMAND
    // ========================================================

    String input =
      String(incomingPacket);

    input.trim();


    int colonIndex =
      input.indexOf(':');


    if (colonIndex > 0)
    {
      String mode =
        input.substring(
          0,
          colonIndex
        );


      int speed =
        input.substring(
          colonIndex + 1
        ).toInt();


      speed = constrain(
        speed,
        -255,
        255
      );


      // ======================================================
      // NORMAL
      // ======================================================

      if (mode == "normal")
      {
        moveNormal(
          speed
        );
      }


      // ======================================================
      // LEFT
      // ======================================================

      else if (mode == "left")
      {
        turnLeft(
          speed
        );
      }


      // ======================================================
      // RIGHT
      // ======================================================

      else if (mode == "right")
      {
        turnRight(
          speed
        );
      }


      // ======================================================
      // STOP
      // ======================================================

      else if (mode == "stop")
      {
        stopMotors();
      }


      // ======================================================
      // UNKNOWN COMMAND
      // ======================================================

      else
      {
        Serial.print(
          "Unknown mode: "
        );

        Serial.println(
          mode
        );
      }
    }
  }


  // ==========================================================
  // COMMUNICATION SAFETY
  // ==========================================================

  if (
    millis() - lastCommandTime >
    COMMUNICATION_TIMEOUT
  )
  {
    stopMotors();
  }
}