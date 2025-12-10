#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>

#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"   // from ESP32 core

// ------------- WiFi -------------
const char* ssid     = "AA";        // CHANGE
const char* password = "12345678";  // CHANGE

// ------------- LED + Buzzer pins -------------
#define LED_PIN    12      // LED via 220 Ω resistor to anode
#define BUZZER_PIN 4       // Active buzzer +

WebServer ctrlServer(80);

// From CameraWebServer example – starts MJPEG on :81/stream
void startCameraServer();

// ---------- HTTP handlers ----------
void handle_root() {
  ctrlServer.send(
    200, "text/plain",
    "ESP32-CAM OK\n"
    "Stream:  http://<ip>:81/stream\n"
    "Control: /alertOn , /alertOff\n");
}

void handle_alert_on() {
  // 3 quick flashes like police light
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);  // ON 200 ms
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    delay(200);  // OFF 200 ms
  }

  // Then keep ON continuously until /alertOff
  digitalWrite(LED_PIN, HIGH);
  digitalWrite(BUZZER_PIN, HIGH);

  ctrlServer.send(200, "text/plain", "ALERT ON (flash x3 then steady)");
  Serial.println("HTTP /alertOn -> LED+BUZZER flash x3 then ON");
}

void handle_alert_off() {
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  ctrlServer.send(200, "text/plain", "ALERT OFF");
  Serial.println("HTTP /alertOff -> LED+BUZZER OFF");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  // --- Camera config (CameraWebServer default) ---
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size   = FRAMESIZE_UXGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location  = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count     = 1;

  if (psramFound()) {
    config.jpeg_quality = 10;
    config.fb_count     = 2;
    config.grab_mode    = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size   = FRAMESIZE_SVGA;
    config.fb_location  = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed 0x%x\n", err);
    return;
  }

  // Lower frame size for better FPS
  sensor_t* s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_QVGA);

  // --- WiFi ---
  WiFi.begin(ssid, password);
  WiFi.setSleep(false);
  Serial.print("WiFi connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // --- LED + Buzzer ---
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // --- Control HTTP server (port 80) ---
  ctrlServer.on("/",        handle_root);
  ctrlServer.on("/alertOn", handle_alert_on);
  ctrlServer.on("/alertOff",handle_alert_off);
  ctrlServer.begin();
  Serial.println("Control: /alertOn , /alertOff");

  // --- Camera streaming server on :81/stream ---
  startCameraServer();
  Serial.print("Stream: http://");
  Serial.print(WiFi.localIP());
  Serial.println(":81/stream");
}

// ---------- LOOP ----------
void loop() {
  ctrlServer.handleClient();
  delay(10);
}
