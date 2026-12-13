#include <SPI.h>
#include <LoRa.h>

// ===============================
// ULTRASONIC SENSOR PINS
// ===============================
#define TRIG_LEFT  27
#define ECHO_LEFT  33

#define TRIG_RIGHT 25
#define ECHO_RIGHT 32

// ===============================
// LORA PINS
// ===============================
#define LORA_SCK   18
#define LORA_MISO  19
#define LORA_MOSI  23
#define LORA_SS    15
#define LORA_RST   14
#define LORA_DIO0  26

#define LORA_FREQUENCY 433E6

// Warning distance
#define WARNING_DISTANCE 10.0

// ===============================
// READ DISTANCE
// ===============================
float readDistance(int trigPin, int echoPin)
{
  digitalWrite(trigPin, LOW);
  delayMicroseconds(5);

  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);

  digitalWrite(trigPin, LOW);

  unsigned long duration = pulseIn(echoPin, HIGH, 30000);

  if (duration == 0)
  {
    return -1;
  }

  float distance = duration * 0.0343 / 2.0;

  return distance;
}

// ===============================
// SEND LORA MESSAGE
// ===============================
void sendLoRaMessage(String message)
{
  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();

  Serial.print("LoRa Sent: ");
  Serial.println(message);
}

// ===============================
// CHECK HELMET CONNECTION
// ===============================
bool checkHelmetConnection()
{
  Serial.println();
  Serial.println("Checking helmet LoRa connection...");

  for (int attempt = 1; attempt <= 3; attempt++)
  {
    Serial.print("Sending HELLO... Attempt ");
    Serial.println(attempt);

    LoRa.beginPacket();
    LoRa.print("HELLO");
    LoRa.endPacket();

    unsigned long startTime = millis();

    while (millis() - startTime < 1000)
    {
      int packetSize = LoRa.parsePacket();

      if (packetSize)
      {
        String message = "";

        while (LoRa.available())
        {
          message += (char)LoRa.read();
        }

        Serial.print("Received: ");
        Serial.println(message);

        if (message == "ACK")
        {
          Serial.println();
          Serial.println("==============================");
          Serial.println("TWO LORA LINKED");
          Serial.println("HELMET CONNECTION: CONNECTED");
          Serial.println("==============================");
          Serial.println();

          return true;
        }
      }
    }
  }

  Serial.println();
  Serial.println("==============================");
  Serial.println("HELMET CONNECTION: NOT FOUND");
  Serial.println("==============================");
  Serial.println();

  return false;
}

// ===============================
// SETUP
// ===============================
void setup()
{
  Serial.begin(115200);

  pinMode(TRIG_LEFT, OUTPUT);
  pinMode(ECHO_LEFT, INPUT);

  pinMode(TRIG_RIGHT, OUTPUT);
  pinMode(ECHO_RIGHT, INPUT);

  digitalWrite(TRIG_LEFT, LOW);
  digitalWrite(TRIG_RIGHT, LOW);

  // Start LoRa
  SPI.begin(LORA_SCK, LORA_MISO, LORA_MOSI, LORA_SS);

  LoRa.setPins(LORA_SS, LORA_RST, LORA_DIO0);

  if (!LoRa.begin(LORA_FREQUENCY))
  {
    Serial.println("LoRa initialization FAILED!");
    while (1)
    {
      delay(1000);
    }
  }

  // LoRa settings
  LoRa.setSpreadingFactor(9);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setSyncWord(0x12);

  Serial.println("================================");
  Serial.println("SAFE CURVE ROADSIDE UNIT");
  Serial.println("2 ULTRASONIC SENSOR SYSTEM");
  Serial.println("================================");

  Serial.println("LoRa initialized.");

  delay(1000);

  checkHelmetConnection();
}

// ===============================
// MAIN LOOP
// ===============================
void loop()
{
  float leftDistance = readDistance(TRIG_LEFT, ECHO_LEFT);

  delay(60);

  float rightDistance = readDistance(TRIG_RIGHT, ECHO_RIGHT);

  bool leftDetected =
      leftDistance > 0 &&
      leftDistance < WARNING_DISTANCE;

  bool rightDetected =
      rightDistance > 0 &&
      rightDistance < WARNING_DISTANCE;

  // Display distances
  Serial.print("LEFT: ");

  if (leftDistance < 0)
    Serial.print("No reading");
  else
  {
    Serial.print(leftDistance, 1);
    Serial.print(" cm");
  }

  Serial.print("   RIGHT: ");

  if (rightDistance < 0)
    Serial.print("No reading");
  else
  {
    Serial.print(rightDistance, 1);
    Serial.print(" cm");
  }

  Serial.println();

  // ===============================
  // WARNING LOGIC
  // ===============================

  if (leftDetected && rightDetected)
  {
    Serial.println("WARNING: VEHICLES ON BOTH SIDES!");

    sendLoRaMessage("VEHICLE_BOTH");

    delay(1000);
  }

  else if (leftDetected)
  {
    Serial.println("WARNING: VEHICLE ON LEFT!");

    sendLoRaMessage("VEHICLE_LEFT");

    delay(1000);
  }

  else if (rightDetected)
  {
    Serial.println("WARNING: VEHICLE ON RIGHT!");

    sendLoRaMessage("VEHICLE_RIGHT");

    delay(1000);
  }

  else
  {
    Serial.println("ROAD CLEAR");

    sendLoRaMessage("CLEAR");

    delay(500);
  }

  Serial.println("-----------------------------");

  delay(100);
}
