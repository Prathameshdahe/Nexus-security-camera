#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

#define RED_LED    D5
#define YELLOW_LED D7
#define BUZZER     D1

const char* ssid     = "vivo Y75 5G";
const char* password = "oneforall";
ESP8266WebServer server(80);

unsigned long lastAlert = 0;
int currentState = 0; // 0=IDLE, 1=WARNING(Motion), 2=DANGER(Unknown)

void setup() {
  Serial.begin(115200);
  pinMode(RED_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  
  digitalWrite(RED_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(BUZZER, LOW); 
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); }
  
  Serial.println("Connected!");
  Serial.println(WiFi.localIP());

  server.on("/alert/danger", HTTP_GET, []() {
    currentState = 2;
    lastAlert = millis();
    server.send(200, "text/plain", "DANGER");
  });
  
  server.on("/alert/warning", HTTP_GET, []() {
    currentState = 1;
    lastAlert = millis();
    server.send(200, "text/plain", "WARNING");
  });
  
  server.on("/alert/clear", HTTP_GET, []() {
    currentState = 0;
    server.send(200, "text/plain", "CLEAR");
  });
  
  // Ignore success (Known persons) to keep it simple and avoid hardware crashes
  server.on("/alert/success", HTTP_GET, []() {
    server.send(200, "text/plain", "IGNORED");
  });

  server.begin();
}

void loop() {
  server.handleClient();
  
  // Timeout after 10 seconds
  if (currentState != 0 && (millis() - lastAlert > 10000)) {
    currentState = 0;
    digitalWrite(RED_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(BUZZER, LOW);
  }
  
  // Barebones Blocking Logic (Extremely crash-resistant)
  if (currentState == 2) {
    // Red Light + Long Beep
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER, HIGH);
    delay(800);
    digitalWrite(RED_LED, LOW);
    digitalWrite(BUZZER, LOW);
    delay(200);
  } 
  else if (currentState == 1) {
    // Yellow Light + Short Beep
    digitalWrite(YELLOW_LED, HIGH);
    digitalWrite(BUZZER, HIGH);
    delay(100);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(BUZZER, LOW);
    delay(900);
  }
}
