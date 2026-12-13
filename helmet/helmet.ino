#include <SPI.h>
#include <LoRa.h>
#include <DFRobotDFPlayerMini.h>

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

// ===============================
// DFPLAYER PINS
// ===============================
#define DF_RX 16
#define DF_TX 17

HardwareSerial dfSerial(2);

DFRobotDFPlayerMini player;

// ===============================
// LED
// ===============================
#define LED_PIN 4

// ===============================
// SETUP
// ===============================
void setup()
{
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // ===============================
  // START DFPLAYER
  // ===============================
  dfSerial.begin(9600, SERIAL_8N1, DF_RX, DF_TX);

  Serial.println("Starting DFPlayer...");

  if (!player.begin(dfSerial))
  {
    Serial.println("DFPlayer initialization FAILED!");

    while (1)
    {
      delay(1000);
    }
  }

  Serial.println("DFPlayer initialized.");

  // Volume: 0 to 30
  player.volume(25);

  // ===============================
  // START LORA
  // ===============================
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

  // Same LoRa settings as roadside
  LoRa.setSpreadingFactor(9);
  LoRa.setSignalBandwidth(125E3);
  LoRa.setCodingRate4(5);
  LoRa.setSyncWord(0x12);

  Serial.println("LoRa initialized.");

  Serial.println("==============================");
  Serial.println("SAFE CURVE HELMET UNIT");
  Serial.println("==============================");
  Serial.println("Waiting for roadside message...");
}

// ===============================
// MAIN LOOP
// ===============================
void loop()
{
  int packetSize = LoRa.parsePacket();

  if (packetSize)
  {
    String message = "";

    while (LoRa.available())
    {
      message += (char)LoRa.read();
    }

    Serial.print("LoRa Received: ");
    Serial.println(message);

    // ===============================
    // HELLO FROM ROADSIDE
    // ===============================
    if (message == "HELLO")
    {
      Serial.println("Roadside HELLO received.");

      LoRa.beginPacket();
      LoRa.print("ACK");
      LoRa.endPacket();

      Serial.println("ACK sent to roadside.");
    }

    // ===============================
    // LEFT VEHICLE
    // ===============================
    else if (message == "VEHICLE_LEFT")
    {
      Serial.println("WARNING: VEHICLE ON LEFT!");

      digitalWrite(LED_PIN, HIGH);

      // Plays 0001.mp3
      player.play(1);
    }

    // ===============================
    // RIGHT VEHICLE
    // ===============================
    else if (message == "VEHICLE_RIGHT")
    {
      Serial.println("WARNING: VEHICLE ON RIGHT!");

      digitalWrite(LED_PIN, HIGH);

      // Plays 0001.mp3
      player.play(1);
    }

    // ===============================
    // BOTH SIDES
    // ===============================
    else if (message == "VEHICLE_BOTH")
    {
      Serial.println("WARNING: VEHICLES ON BOTH SIDES!");

      digitalWrite(LED_PIN, HIGH);

      // Plays 0001.mp3
      player.play(1);
    }

    // ===============================
    // ROAD CLEAR
    // ===============================
    else if (message == "CLEAR")
    {
      Serial.println("ROAD CLEAR.");

      digitalWrite(LED_PIN, LOW);
    }
  }
}
