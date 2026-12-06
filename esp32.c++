#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <ESP32Servo.h>
#include "time.h"

const char* ssid = "Wokwi-GUEST";
const char* password = "";

String callback = "http://64.23.131.178:3000";

// Hardware Pines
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

// Log structure to httpWorkerTask
struct LogPayload {
  int light_level;
  bool windows_status;
  bool day_status;
};
QueueHandle_t logQueue; // Here logs are saved

void setup () {
  Serial.begin( 115200 );

  // servos
  leftServo.attach( PIN_SERVO_IZQ );
  rightServo.attach( PIN_SERVO_DER );

  // Initial position
  leftServo.write( 180 );
  rightServo.write( 0 );

  // Wifi
  connectWifi();

  // Real time (To get is_day)
  configTime( gmtOffset_sec, daylightOffset_sec, ntpServer );

  // Max 5 logs queue
  logQueue = xQueueCreate( 5, sizeof( LogPayload ) );

  // Enable core 0 (To handle data sending)
  xTaskCreatePinnedToCore(
    httpWorkerTask, // Callback
    "HTTPWorker", // Task name
    16384, // stack memory (16KB)
    NULL, // Params
    1, // Priority
    NULL, // Handle
    1 // Core 1
  );

  Serial.println( "Sensor activo!" );
  Serial.println( "Después de las 6pm las ventanas no se van a abrir así pase el umbral de luz, solo de día (6am - 6pm)." );
  Serial.println( "Las ventanas se abren por encima de los 380 lux y cierran por debajo del mismo valor." );
}

void loop () {
  // Read light sensor
  int light_read = analogRead( PIN_LDR );
  int percent_light = constrain( map( light_read, 4095, 32, 0, 100 ), 0, 100 );
  bool is_day = isDay();

  // For test or working at night set first validation (is_day <-> true)
  bool windows_status = ( true && percent_light > 72 ); // min 380 lux

  // If change, move
  if ( windows_status != last_windows_status || first_execution ) {
    moveWindows( windows_status );

    // Enqueue data to send
    LogPayload payload = { percent_light, windows_status, is_day };
    xQueueSend( logQueue, &payload, 0 );

    last_windows_status = windows_status;
    first_execution = false;
  }

  // Every 1 second
  delay( 1000 );
}

// -------------------------- Methods

// Connect to Wifi
void connectWifi () {
  Serial.print( "Levantando Red Wi-Fi..." );
  delay( 2000 );

  // Connect Wokwi Wi-Fi
  WiFi.begin( ssid, password, 6 );
  Serial.print( "\nConectando a Wi-Fi" );

  while ( WiFi.status() != WL_CONNECTED ) {
    delay( 800 );
    Serial.print( "." );
  }
  Serial.println( "\nConectado a Internet!" );
}

// Send data
void sendToGoogle( int light_level, bool windows_status, bool day_status ) {
  if ( WiFi.status() == WL_CONNECTED ) {
    // http
    WiFiClient client;

    // https
    // WiFiClientSecure client;
    // client.setInsecure();

    HTTPClient http;
    http.setTimeout( 15000 );
    http.setFollowRedirects( HTTPC_STRICT_FOLLOW_REDIRECTS );

    if ( http.begin( client, callback ) ) {
      Serial.println( "Enviando datos a Google..." );
      http.addHeader( "Content-Type", "application/json" );
      http.addHeader( "client", "esp32-wokwi" );

      // Build data
      JsonDocument doc;
      doc[ "client" ] = "esp32-wokwi";
      doc[ "light_level" ] = light_level;
      doc[ "windows_status" ] = windows_status;
      doc[ "day_status" ] = day_status;
      doc[ "left_servo_angle" ] = windows_status ? 90 : 180;
      doc[ "right_servo_angle" ] = windows_status ? 90 : 0;

      String jsonData;
      serializeJson( doc, jsonData );

      // Send
      int httpCode = http.POST( jsonData );

      if ( httpCode > 0 ) {
        String response = http.getString();
        // Serial.println( "Respuesta del servidor: " + response );
      } else {
        Serial.println( "Error en el envío. Código: " + String( httpCode ) );
        Serial.println( http.errorToString( httpCode ) );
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
  int moveSpeed = 10;

  if ( open ) {
    // Open: Left 180° to 90°, Right 0° to 90°
    for ( int pos = 0; pos <= 90; pos++ ) {
      leftServo.write( 180 - pos );
      rightServo.write( 0 + pos );
      delay( moveSpeed );
    }
  } else {
    // Close: Left 90° to 180°, Right 90° to 0°
    for ( int pos = 0; pos <= 90; pos++ ) {
      leftServo.write( 90 + pos );
      rightServo.write( 90 - pos );
      delay( moveSpeed );
    }
  }
}

// Async task in core 0: Send data via HTTPS
void httpWorkerTask ( void* parameter ) {
  LogPayload item;

  for ( ;; ) {
    if ( xQueueReceive( logQueue, &item, portMAX_DELAY ) == pdTRUE ) {
      sendToGoogle( item.light_level, item.windows_status, item.day_status );
    }
  }
}
