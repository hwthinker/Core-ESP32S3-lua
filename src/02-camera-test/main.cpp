// Uji kamera OV2640 (konektor FPC 24-pin J2) di Core-ESP32S3 (chip ESP32-S3R8V).
//
// PENTING: chip ESP32-S3R8V punya PSRAM octal 1,8V di dalam chip yang memakai
// GPIO33..37. Lima pin data kamera (Y2,Y5,Y6,Y7,PCLK) lewat GPIO yang sama,
// jadi PSRAM HARUS dimatikan (env:02-camera-test di platformio.ini tidak
// memakai -DBOARD_HAS_PSRAM / qio_opi). Frame buffer ditaruh di DRAM internal,
// jadi pakai resolusi kecil (QVGA/VGA, maksimal sekitar SVGA).
//
// Perintah lewat Serial Monitor (115200):
//   c  -> ambil 1 foto, kirim sebagai base64 di antara ---JPEG-BEGIN--- / ---JPEG-END---
//   1  -> QVGA 320x240   2 -> VGA 640x480   3 -> SVGA 800x600
// Halaman web: sambung ke WiFi AP "CoreS3-CAM-Test" lalu buka http://192.168.4.1

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "esp_camera.h"
#include "mbedtls/base64.h"

// Pinout kamera board ini (hasil telusur jalur J2 -> ESP32-S3)
#define PWDN_GPIO_NUM   -1
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM   39
#define SIOD_GPIO_NUM   21
#define SIOC_GPIO_NUM   46
#define Y9_GPIO_NUM     40
#define Y8_GPIO_NUM     38
#define Y7_GPIO_NUM     37  // bentrok PSRAM octal
#define Y6_GPIO_NUM     35  // bentrok PSRAM octal
#define Y5_GPIO_NUM     33  // bentrok PSRAM octal
#define Y4_GPIO_NUM     48
#define Y3_GPIO_NUM     47
#define Y2_GPIO_NUM     34  // bentrok PSRAM octal
#define VSYNC_GPIO_NUM  42
#define HREF_GPIO_NUM   41
#define PCLK_GPIO_NUM   36  // bentrok PSRAM octal

static const char *AP_SSID = "CoreS3-CAM-Test";
static const char *AP_PASS = "camtest123";

WebServer server(80);

static bool initCamera() {
  camera_config_t config = {};
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_QVGA;      // mulai kecil
  config.jpeg_quality = 12;                // angka besar = file kecil
  config.fb_count = 1;
  config.fb_location = CAMERA_FB_IN_DRAM;  // tanpa PSRAM
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("[CAM] esp_camera_init GAGAL: 0x%x (%s)\n", err, esp_err_to_name(err));
    return false;
  }
  sensor_t *s = esp_camera_sensor_get();
  Serial.printf("[CAM] Sensor PID=0x%02x VER=0x%02x MIDH=0x%02x MIDL=0x%02x\n",
                s->id.PID, s->id.VER, s->id.MIDH, s->id.MIDL);
  if (s->id.PID == OV2640_PID) Serial.println("[CAM] Terdeteksi: OV2640");
  else if (s->id.PID == OV3660_PID) Serial.println("[CAM] Terdeteksi: OV3660");
  else if (s->id.PID == OV5640_PID) Serial.println("[CAM] Terdeteksi: OV5640");
  return true;
}

static void sendFrameBase64() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { Serial.println("[CAM] capture gagal"); return; }
  size_t outLen = 0;
  mbedtls_base64_encode(nullptr, 0, &outLen, fb->buf, fb->len);
  unsigned char *out = (unsigned char *)malloc(outLen + 1);
  if (!out) {
    Serial.printf("[CAM] malloc %u gagal (heap bebas %u)\n", outLen, ESP.getFreeHeap());
    esp_camera_fb_return(fb);
    return;
  }
  mbedtls_base64_encode(out, outLen + 1, &outLen, fb->buf, fb->len);
  Serial.printf("\n---JPEG-BEGIN--- %ux%u %u bytes\n", fb->width, fb->height, fb->len);
  for (size_t i = 0; i < outLen; i += 76) {
    Serial.write(out + i, min((size_t)76, outLen - i));
    Serial.write('\n');
  }
  Serial.println("---JPEG-END---");
  free(out);
  esp_camera_fb_return(fb);
}

static void handleRoot() {
  server.send(200, "text/html",
    "<html><body style='background:#222;color:#eee;font-family:sans-serif'>"
    "<h3>Core-ESP32S3 OV2640 test (tanpa PSRAM)</h3>"
    "<img id='i' src='/capture'><script>"
    "setInterval(()=>{document.getElementById('i').src='/capture?t='+Date.now()},500)"
    "</script></body></html>");
}

static void handleCapture() {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) { server.send(503, "text/plain", "capture gagal"); return; }
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(fb->len);
  server.send(200, "image/jpeg", "");
  server.client().write(fb->buf, fb->len);
  esp_camera_fb_return(fb);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== Core-ESP32S3 camera test ===");
  Serial.printf("Chip: %s rev %d, flash %u MB\n", ESP.getChipModel(), ESP.getChipRevision(),
                ESP.getFlashChipSize() / (1024 * 1024));
  Serial.printf("PSRAM terdeteksi: %u bytes (harus 0 = PSRAM dimatikan)\n", ESP.getPsramSize());
  Serial.printf("Heap bebas sebelum kamera: %u\n", ESP.getFreeHeap());

  if (!initCamera()) {
    Serial.println("[CAM] Cek kabel FPC (pin 1 & sisi kontak), lalu reset.");
    return;
  }
  Serial.printf("Heap bebas sesudah kamera: %u\n", ESP.getFreeHeap());

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.printf("[WIFI] AP '%s' aktif, buka http://%s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
  server.on("/", handleRoot);
  server.on("/capture", handleCapture);
  server.begin();
  Serial.println("Perintah serial: c=foto base64, 1=QVGA, 2=VGA, 3=SVGA");
}

void loop() {
  static uint32_t lastStat = 0, frames = 0, bytes = 0;
  if (!esp_camera_sensor_get()) { delay(1000); return; }
  server.handleClient();

  if (Serial.available()) {
    char ch = Serial.read();
    sensor_t *s = esp_camera_sensor_get();
    if (ch == 'c') sendFrameBase64();
    else if (ch == '1') { s->set_framesize(s, FRAMESIZE_QVGA); Serial.println("-> QVGA"); }
    else if (ch == '2') { s->set_framesize(s, FRAMESIZE_VGA);  Serial.println("-> VGA"); }
    else if (ch == '3') { s->set_framesize(s, FRAMESIZE_SVGA); Serial.println("-> SVGA"); }
  }

  // Ambil frame terus untuk mengukur FPS
  camera_fb_t *fb = esp_camera_fb_get();
  if (fb) { frames++; bytes += fb->len; esp_camera_fb_return(fb); }
  if (millis() - lastStat >= 3000) {
    if (frames) Serial.printf("[STAT] %.1f fps, rata2 %u bytes/frame, heap %u\n",
                              frames * 1000.0f / (millis() - lastStat), bytes / frames, ESP.getFreeHeap());
    else Serial.println("[STAT] tidak ada frame! (timeout kamera)");
    frames = bytes = 0;
    lastStat = millis();
  }
}
