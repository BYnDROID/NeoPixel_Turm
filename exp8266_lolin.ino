#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>

const char* ssid = "XXX";
const char* password = "XXX";
const char* mqtt_server = "192.168.1.5";
const char* mqttUser = "xxxxxx";
const char* mqttPassword = "xxxxxx";

#define PIN_WS2812B  D4 
#define NUM_PIXELS   60 
Adafruit_NeoPixel strip(NUM_PIXELS, PIN_WS2812B, NEO_GRB + NEO_KHZ800);

WiFiClient espClient;
PubSubClient client(espClient);

int currentMode = 0; 
int animationSpeed = 50; 
int r1 = 0, g1 = 255, b1 = 0;
int r2 = 255, g2 = 0, b2 = 0;
unsigned long lastUpdate = 0;
uint16_t rainbowHue = 0; // Für flüssigen Regenbogen
long patternStep = 0;
int scannerPos = 0;
int scannerDir = 1;

void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); }
}

void callback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<512> doc;
  deserializeJson(doc, payload, length);
  
  if (doc.containsKey("mode")) currentMode = doc["mode"];
  if (doc.containsKey("speed")) animationSpeed = doc["speed"];
  if (doc.containsKey("r")) { r1 = doc["r"]; g1 = doc["g"]; b1 = doc["b"]; }
  if (doc.containsKey("r2")) { r2 = doc["r2"]; g2 = doc["g2"]; b2 = doc["b2"]; }
  
  // Bei Modus-Wechsel alles zurücksetzen
  patternStep = 0; 
  scannerPos = 0;
  if (currentMode == 99) { // AUS-Modus
    strip.clear();
    strip.show();
  }
}

// --- ANIMATIONEN ---

void modeRainbow() {
  if (millis() - lastUpdate > animationSpeed) {
    lastUpdate = millis();
    rainbowHue += 256; 
    strip.rainbow(rainbowHue);
    strip.show();
  }
}

void modeStandardPuls() {
  if (millis() - lastUpdate > animationSpeed) {
    lastUpdate = millis();
    static float angle = 0;
    float intensity = (sin(angle) + 1) / 2; 
    for(int i=0; i<NUM_PIXELS; i++) {
      strip.setPixelColor(i, r1 * intensity + r2 * (1-intensity), g1 * intensity + g2 * (1-intensity), b1 * intensity + b2 * (1-intensity));
    }
    strip.show();
    angle += 0.1;
  }
}

void modeScanner() {
  if (millis() - lastUpdate > animationSpeed) {
    lastUpdate = millis();
    strip.clear();
    uint32_t color = (scannerDir > 0) ? strip.Color(r1, g1, b1) : strip.Color(r2, g2, b2);
    strip.setPixelColor(scannerPos, color);
    strip.show();
    scannerPos += scannerDir;
    if (scannerPos >= NUM_PIXELS - 1 || scannerPos <= 0) scannerDir *= -1;
  }
}

void setup() {
  strip.begin();
  strip.setBrightness(150);
  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    if (client.connect("LED_TURM", mqttUser, mqttPassword)) client.subscribe("LED_TURM/control");
  }
  client.loop();

  if (currentMode == 99) return; // Wenn aus, dann nichts tun

  switch (currentMode) {
    case 0: modeStandardPuls(); break;
    case 1: for(int i=0; i<NUM_PIXELS; i++) strip.setPixelColor(i, r1, g1, b1); strip.show(); break;
    case 2: modeRainbow(); break;
    case 3: // Color Wipe
        if (millis() - lastUpdate > animationSpeed) {
          lastUpdate = millis();
          uint32_t c = (patternStep < NUM_PIXELS) ? strip.Color(r1, g1, b1) : strip.Color(r2, g2, b2);
          strip.setPixelColor(patternStep % NUM_PIXELS, c);
          strip.show();
          patternStep = (patternStep + 1) % (NUM_PIXELS * 2);
        }
        break;
    case 5: modeScanner(); break;
    case 7: // Duo Chase
        if (millis() - lastUpdate > animationSpeed) {
          lastUpdate = millis();
          for (int i = 0; i < NUM_PIXELS; i++) {
            if (((i + (int)patternStep) % 10) < 5) strip.setPixelColor(i, r1, g1, b1);
            else strip.setPixelColor(i, r2, g2, b2);
          }
          strip.show();
          patternStep++;
        }
        break;
  }
}