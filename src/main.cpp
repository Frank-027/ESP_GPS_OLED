// =====================================================
// Program to write GPS data as CSV-Record 
// - Print the record on the serial monitor
// - Send the CSV-record to MQTT Broker on TOPIC
// - Print data to OLED Display
//
// F.Demonie 17/03/26
// ===================================================
#include <Arduino.h>
#include <stdbool.h>
#include <WiFi.h>
#include <ArduinoMqttClient.h>
#include <TinyGPSPlus.h>
#include <HardwareSerial.h>
#include <U8g2lib.h>

// WiFi and MQTT Broker params
#define SECRET_SSID "E109-E110"
#define SECRET_PASS "DBHaacht24"
#define BROKER  "192.168.0.35"
#define PORT  1883
// #define TOPIC "GPS/BEITIAN220"
#define TOPIC "GPS/ADAFRUIT"

// Setup pins GPS Module (GPIO16 = RX, GPIO17 = TX)
// Note that RX from GPS module connects to TX from ESP32
//      and  TX from GPS module connects to RX from ESP32
#define RXD2 16
#define TXD2 17

#define DELIMETER ";"
#define READ_INTERVAL_TIME 2000  // ms

struct GPSData {  // Structure to hold GPS data
  String rec_count;
  String nr_sat;
  String hdop;
  String lon;
  String lat;
  String datetime;
  String alt;
};

// Define WiFi and MQTT objects
WiFiClient wifiClient;
MqttClient mqttClient(wifiClient);

// Create GPS and Serial objects
HardwareSerial gpsSerial(2); // Use UART2 (Serial2 on ESP32)
TinyGPSPlus gps; // The TinyGPSPlus object

// Create OLED Object
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// Declare functions
boolean readGPS( GPSData &data );
String  formatCSV( GPSData data );
void    send_GPS_to_OLED( GPSData data );
void    u8g2Prepare();
static void smartDelay(unsigned long ms);

// Global record counter 
unsigned long record_count = 0;

// -------------------------
// SETUP() Function
// -------------------------
void setup(){
  // Initialize Serial Monitor
  Serial.begin(115200);
  while( !Serial )
    delay( 10 );

  Serial.println( "Start of Program" );
  Serial.println( "----------------" );

  // Initialize OLED Display
  u8g2.begin(); // OLED Connected
  u8g2Prepare();

  // Initialize GPS Serial
  gpsSerial.begin(9600, SERIAL_8N1, RXD2, TXD2); // GPS serial
  Serial.println("(1) GPS Module Serial Reading Started");

   // Connect to WiFi
  WiFi.begin( SECRET_SSID, SECRET_PASS );
  while (WiFi.status() != WL_CONNECTED ){
    delay( 1000 );
    Serial.print( "." );
  }
 
  Serial.println();
  Serial.print( "(2) WIFI Connected: IP-adres =  " );
  Serial.println( WiFi.localIP());

  // Connect to MQTT broker
  while (!mqttClient.connect(BROKER, PORT)) {
    Serial.println();
    Serial.print("MQTT connectie mislukt! Error code = ");
    Serial.println(mqttClient.connectError());
    delay( 1000 );
  }

  Serial.println("(3) Verbinding met MQTT broker gelukt!");
  Serial.println( "++++++++++++++++++++++++++++++++++++++++++++++++");
}

// -------------------------
// LOOP() Function
// -------------------------
void loop(){
  GPSData data;
  String  CSVRecord = "";

  readGPS( data );
  CSVRecord = formatCSV( data );
  Serial.printf( "GPS-Record:     %5d\t%s\n", record_count, CSVRecord.c_str() );
  
  send_GPS_to_OLED( data );

  // MQTT poll() zodat verbinding blijft bestaan
  mqttClient.poll();

  // Stuur DHT_11 data naar MQTT Broker op topic
  mqttClient.beginMessage( TOPIC );
  mqttClient.print( CSVRecord.c_str() );
  mqttClient.endMessage();
  
  smartDelay(READ_INTERVAL_TIME);

  if (millis() > 5000 && gps.charsProcessed() < 10) {
    Serial.println(F("No GPS data received: check wiring"));
  }
}

// This function formats the GPS readings into a string
// You can modify this function dependig on the GPS values
// you want to print / pass on
boolean readGPS( GPSData &data ) {
  bool GPSDataReceived = false;

  // Update record counter
  data.rec_count = String( record_count);
  record_count++;

  // Number of satelites in view
  if ( gps.satellites.isValid() ) {
    data.nr_sat = String( gps.satellites.value() );
  } else {
    data.nr_sat = "****";
  }

  // Quality of horizontal gps data
  if ( gps.hdop.isValid() ) {
    data.hdop = String( gps.hdop.hdop(), 2 );
  } else {
    data.hdop = "****";
  }

  // GPS coordinates
  if ( gps.location.isValid() ) {
    data.lon = String( gps.location.lng(), 6 );
    data.lat = String( gps.location.lat(), 6 );
    GPSDataReceived = true;
  } else {
    data.lon = "********";
    data.lat = "********";
  }

  // GPS date & time in GMT Time
  if (gps.date.isValid() && gps.time.isValid() ) {
    TinyGPSDate d = gps.date;
    TinyGPSTime t = gps.time;
    data.datetime = String( String( d.month() ) + "/" + String( d.day() ) + "/" + String( d.year() ) + "-" +
                            String( t.hour() ) + ":" + String( t.minute() ) + ":" + String( t.second() ) );
  } else {
    data.datetime = "**/**/****-**:**:**";
  } 
  
  // GPS altitude
  if ( gps.altitude.isValid() ) {
    data.alt = String( gps.altitude.meters(), 2 );
  } else {
    data.alt = "******.**";
  }
  return( GPSDataReceived );
}

String formatCSV(GPSData data) {
  return data.rec_count + DELIMETER +
         data.nr_sat    + DELIMETER +
         data.hdop      + DELIMETER +
         data.lat       + DELIMETER +
         data.lon       + DELIMETER +
         data.datetime  + DELIMETER +
         data.alt;
}

void send_GPS_to_OLED( GPSData data ) {
  // Stuur naar display
  u8g2.clearBuffer(); 
    u8g2.drawFrame(0,0,128,20);
    u8g2.setFont( u8g2_font_squeezed_b6_tr ); 
    u8g2.drawStr(  5,  2, ( "Nr Sat:  " + data.nr_sat ).c_str() );
    u8g2.drawStr( 64,  2, ( "Hdop:   " + data.hdop   ).c_str() );
    u8g2.drawStr(  5, 11, data.datetime.c_str() );
    
    u8g2.drawFrame(0,22,128,42);
    u8g2.setFont( u8g2_font_6x12_tf );
    u8g2.drawStr( 5, 24, ( "  Lon:  " + data.lon ).c_str() ); 
    u8g2.drawStr( 5, 34, ( "  Lat: " + data.lat ).c_str() );
    u8g2.drawStr( 5, 44, ( "  Alt: " + data.alt +" m" ).c_str() );
    u8g2.drawStr( 5, 54, ( "Count: " + data.rec_count ).c_str() );
  u8g2.sendBuffer(); 
}

void u8g2Prepare() {
  u8g2.setFont( u8g2_font_10x20_tf );
  u8g2.setFontRefHeightExtendedText(); 
  u8g2.setDrawColor(1); 
  u8g2.setFontPosTop(); 
  u8g2.setFontDirection(0);
}

// This custom version of delay() ensures that the gps object
// is being "fed".
static void smartDelay(unsigned long ms) {
	unsigned long start = millis();
	do {
		while (gpsSerial.available()) {
			gps.encode(gpsSerial.read());
		}
	} while (millis() - start < ms);
}