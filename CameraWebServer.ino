#include "esp_camera.h"
#include <esp_now.h>
#include <WiFi.h>
#include "esp_http_server.h"

#define CAMERA_MODEL_AI_THINKER
#include "camera_pins.h"

// ========================================
const char* ssid      = "AndroidAP_3080";
const char* password  = "abcd@123";
uint8_t receiverMAC[] = {0x40, 0x91, 0x51, 0x67, 0x4d, 0xcf};  // ← use your ESP8266 MAC from Step B1

// ========================================

typedef struct { char command; } Message;
Message msg;
esp_now_peer_info_t peerInfo;

void onSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
  Serial.printf("[ESP-NOW] Send: %s\n",
    status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

void sendCommand(char cmd) {
  msg.command = cmd;
  esp_err_t result = esp_now_send(receiverMAC, (uint8_t *)&msg, sizeof(msg));
  Serial.printf("[ESP-NOW] Sending '%c' → %s\n", cmd,
    result == ESP_OK ? "queued" : "error");
}

// ---- HTTP /jpg handler ----
esp_err_t jpg_handler(httpd_req_t *req) {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { httpd_resp_send_500(req); return ESP_FAIL; }

  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  if (fb->format == PIXFORMAT_JPEG) {
    httpd_resp_send(req, (const char *)fb->buf, fb->len);
  } else {
    uint8_t *jpg_buf = NULL; size_t jpg_len = 0;
    frame2jpg(fb, 80, &jpg_buf, &jpg_len);
    httpd_resp_send(req, (const char *)jpg_buf, jpg_len);
    free(jpg_buf);
  }
  esp_camera_fb_return(fb);
  return ESP_OK;
}

void startWebServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  httpd_handle_t server = NULL;
  if (httpd_start(&server, &config) == ESP_OK) {
    httpd_uri_t uri = {
      .uri = "/jpg", .method = HTTP_GET,
      .handler = jpg_handler, .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &uri);
    Serial.println("[HTTP] /jpg endpoint ready");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\n\n=== ESP32-CAM Starting ===");

  // ---- Camera init ----
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size   = FRAMESIZE_QVGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode    = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location  = CAMERA_FB_IN_DRAM;
  config.jpeg_quality = 12;
  config.fb_count     = 1;

  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("[CAM] Init FAILED");
    return;
  }
  Serial.println("[CAM] Ready");

  // ---- WiFi connect ---- (DO NOT disconnect after this!)
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.printf("[WiFi] Connecting to '%s'", ssid);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500); Serial.print("."); attempts++;
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("\n[WiFi] FAILED");
    return;
  }
  Serial.printf("\n[WiFi] Connected! IP: %s  Channel: %d\n",
    WiFi.localIP().toString().c_str(),
    WiFi.channel());   // ✅ printed AFTER connecting

  // ---- ESP-NOW init ----
  if (esp_now_init() != ESP_OK) {
    Serial.println("[ESP-NOW] Init FAILED");
    return;
  }
  esp_now_register_send_cb(onSent);  // ✅ correct callback signature

  // ---- Register receiver as peer ----
  memcpy(peerInfo.peer_addr, receiverMAC, 6);
  peerInfo.channel = 0;   // ✅ 0 = use same channel as current WiFi automatically
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("[ESP-NOW] Add peer FAILED");
    return;
  }
  Serial.printf("[ESP-NOW] Peer added: %02X:%02X:%02X:%02X:%02X:%02X\n",
    receiverMAC[0], receiverMAC[1], receiverMAC[2],
    receiverMAC[3], receiverMAC[4], receiverMAC[5]);

  // ---- Start web server ----
  startWebServer();

  Serial.println("=== System Ready ===");
  Serial.printf("Stream URL: http://%s/jpg\n",
    WiFi.localIP().toString().c_str());
}

void loop() {
  // ✅ Bridge: Serial → ESP-NOW
  if (Serial.available() > 0) {
    char cmd = Serial.read();
    if (cmd == 'G' || cmd == 'S') {
      sendCommand(cmd);
    }
  }
  delay(10);
}