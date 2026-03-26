#include <HardwareSerial.h>

// Gebruik een hardware serial poort
HardwareSerial GPSSerial(1);

// Pin definities (pas aan naar jouw verbinding)
#define RX_PIN 16  // GPS TX -> ESP32 RX
#define TX_PIN 17  // GPS RX -> ESP32 TX (optioneel)

void setup() {
  Serial.begin(115200);  // Seriële monitor
  GPSSerial.begin(9600, SERIAL_8N1, RX_PIN, TX_PIN);  // GPS baudrate
  Serial.println("GPS UART Monitor gestart...");
}

void loop() {
  // Lees alle beschikbare karakters van de GPS
  while (GPSSerial.available() > 0) {
    char c = GPSSerial.read();
    Serial.print(c);  // stuur het door naar de seriële monitor
  }
}