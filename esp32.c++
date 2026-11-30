#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "time.h"

const char* ssid = "Wokwi-GUEST";
const char* password = "";
String callback = "https://eof6qtraflpvl75.m.pipedream.net";

// Pines de hardware
const int PIN_LDR = 34;
const int PIN_SERVO_IZQ = 19;
const int PIN_SERVO_DER = 18;
Servo leftServo;
Servo rightServo;

// Time config (Colombia UTC-5)
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = -5 * 3600;
const int daylightOffset_sec = 0;

bool last_windows_status = false;
bool first_execution = true;

void setup() {
  Serial.begin( 115200 );

  // servos
  leftServo.attach( PIN_SERVO_IZQ );
  rightServo.attach( PIN_SERVO_DER );

  // Initial position
  leftServo.write( 90 );
  rightServo.write( 90 );

  // Wifi
  connectWifi();

  // Sincronizar hora real
  configTime( gmtOffset_sec, daylightOffset_sec, ntpServer );
}

void loop() {
  // Simulation Test
  if ( false ) {
    int nivelLuz = random( 100, 900 );
    bool windows_status = ( nivelLuz > 500 ); // true = abiertas / false = cerradas

    sendToGoogle( nivelLuz, windows_status, true );
    delay( 5000 );
  }

  int light_read = analogRead( PIN_LDR );
  int percent_light = map( light_read, 4095, 0, 0, 100 );
  bool current_day = isDay();

  bool windows_status = ( current_day && percent_light > 50 );

  // If change, move
  if ( windows_status != last_windows_status || first_execution ) {
    moveWindows( windows_status );
    sendToGoogle( percent_light, windows_status, current_day );

    last_windows_status = windows_status;
    first_execution = false;
  }

  delay( 2000 );
}

// -------------------------- Methods

void connectWifi () {
  Serial.print( "Levantando Red Wi-Fi..." );
  delay( 2000 );

  // Connect Wokwi Wi-Fi
  WiFi.begin( ssid, password, 6 );
  Serial.print( "Conectando a Wi-Fi" );

  while ( WiFi.status() != WL_CONNECTED ) {
    delay( 1000 );
    Serial.print( "." );
  }
  Serial.println( "\nConectado a Internet!" );
}

// Send data
void sendToGoogle( int light_level, bool windows_status, bool day_status ) {
  if ( WiFi.status() == WL_CONNECTED ) {
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setFollowRedirects( HTTPC_STRICT_FOLLOW_REDIRECTS );

    if ( http.begin( client, callback ) ) {
      Serial.println( "Enviando datos a Google..." );
      http.addHeader( "Content-Type", "application/json" );

      // Build data
      JsonDocument doc;
      doc[ "light_level" ] = light_level;
      doc[ "windows_status" ] = windows_status;
      doc[ "day_status" ] = day_status;
      // doc[ "left_servo_angle" ] = windows_status ? 0 : 90;
      // doc[ "right_servo_angle" ] = windows_status ? 180 : 90;

      String jsonData;
      serializeJson( doc, jsonData );

      // Send
      int httpCode = http.POST( jsonData );

      if ( httpCode > 0 ) {
        String response = http.getString();
        Serial.println( "Respuesta del servidor: " + response );
      } else {
        Serial.println( "Error en el envío. Código: " + String( httpCode ) );
      }

      http.end();
    } else {
      Serial.println( "No se pudo iniciar la conexión HTTPS." );
    }
  }
}

// Is day
bool isDay () {
  struct tm timeinfo;

  if ( !getLocalTime( &timeinfo ) ) {
    return false;
  }
  return ( timeinfo.tm_hour >= 6 && timeinfo.tm_hour < 18 );
}

// Move Windows
void moveWindows ( bool open ) {
  int moveSpeed = 15;

  if ( open ) {
    // Open: Left 90° to 0°, Right 90° to 180°
    for ( int pos = 0; pos <= 90; pos++ ) {
      leftServo.write( 90 - pos );
      rightServo.write( 90 + pos );
      delay( moveSpeed );
    }
  } else {
    // Close: Left 0° to 90°, Right 180° to 90°
    for ( int pos = 0; pos <= 90; pos++ ) {
      leftServo.write( pos );
      rightServo.write( 180 - pos );
      delay( moveSpeed );
    }
  }
}