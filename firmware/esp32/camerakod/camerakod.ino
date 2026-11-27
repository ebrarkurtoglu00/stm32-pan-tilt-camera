#include "esp_camera.h"         // ESP32-CAM kamera kütüphanesi
#include <WiFi.h>               // WiFi bağlantısı için gerekli kütüphane
#include "esp_http_server.h"    // HTTP sunucusu için gerekli kütüphane

// ====== Wi-Fi bilgilerinizi girin ======
const char* ssid = "wifiad";         // WiFi ağ adı
const char* password = "wifisifre";  // WiFi şifresi

// ====== Kamera modeli pin ayarları (AI Thinker) ======
// ESP32-CAM AI-Thinker modeline özgü pin bağlantı tanımlamaları
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

WiFiServer server(80);             // WiFi üzerinden HTTP sunucu başlatılıyor (port 80)
httpd_handle_t stream_httpd = NULL;  // Stream sunucusu tanımlanıyor

// === MJPEG Stream Handler ===
// Kamera görüntüsünü parça parça (MJPEG) aktaracak fonksiyon
esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t * fb = NULL;          // Kamera framebuffer değişkeni (görüntü tutulacak yer)
  char * part_buf[64];              // Her JPEG parçası için buffer
  static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=frame";
  static const char* _STREAM_BOUNDARY = "\r\n--frame\r\n";
  static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

  httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);  // HTTP cevabı MJPEG olacak şekilde ayarlanıyor

  while (true) {
    fb = esp_camera_fb_get();   // Kameradan bir kare (frame) alınıyor
    if (!fb) {                  // Eğer kare alınamazsa hata basılır
      Serial.println("Kamera buffer alınamadı");
      return ESP_FAIL;
    }

    // Her kare için HTTP yanıtı parça parça gönderiliyor (boundary ayrımıyla)
    httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    snprintf((char *)part_buf, 64, _STREAM_PART, fb->len); // JPEG verisinin uzunluğu hesaplanıyor
    httpd_resp_send_chunk(req, (const char *)part_buf, strlen((char *)part_buf));
    httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len); // JPEG verisi gönderiliyor
    esp_camera_fb_return(fb); // Bellek iade ediliyor
  }

  httpd_resp_send_chunk(req, NULL, 0); // Yayın bitince null gönderilir (teorik olarak buraya ulaşılmaz)
  return ESP_OK;
}

// === HTTP Sunucu Başlatıcı ===
// Kamera sunucusunu başlatan fonksiyon
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();  // Sunucu yapılandırması varsayılan olarak ayarlanıyor

  // /stream URI'si MJPEG stream için ayarlanıyor
  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };

  // Ana sayfa URI'si, sadece HTML sayfası döner (görüntü <img> etiketi ile gösterilir)
  httpd_uri_t index_uri = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = [](httpd_req_t *req){
      const char* resp_str =
        "<html><body><h1>ESP32-CAM</h1><img src='/stream'></body></html>"; // Basit HTML arayüzü
      httpd_resp_send(req, resp_str, strlen(resp_str));
      return ESP_OK;
    },
    .user_ctx  = NULL
  };

  // HTTP sunucu başlatılıyor ve URI'ler kayıt ediliyor
  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
    httpd_register_uri_handler(stream_httpd, &index_uri);
  }
}

void setup() {
  Serial.begin(115200);           // Seri haberleşme başlatılıyor
  Serial.setDebugOutput(false);   // Debug çıktısı kapatılıyor (istenirse açılabilir)

  // === Kamera yapılandırması ===
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0; // PWM zamanlayıcı ayarı
  config.ledc_timer = LEDC_TIMER_0;

  // Veri pinleri atanıyor
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;

  // Diğer kamera kontrol pinleri atanıyor
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;

  config.xclk_freq_hz = 20000000;      // Kamera clock frekansı (20 MHz)
  config.pixel_format = PIXFORMAT_JPEG; // Görüntü formatı JPEG

  config.frame_size = FRAMESIZE_QVGA;  // Görüntü çözünürlüğü (QVGA: 320x240)
  config.jpeg_quality = 12;           // JPEG kalite seviyesi (0-63, daha düşük = daha iyi kalite)
  config.fb_count = 2;                // Frame buffer sayısı (belirli bir akıcılık için en az 2)

  // === Kamera başlat ===
  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Kamera baslatilamadi"); // Başarısız olursa hata yazdırılır
    return;
  }

  // === Wi-Fi bağlan ===
  WiFi.begin(ssid, password);      // WiFi ağına bağlanma işlemi başlatılır
  Serial.print("WiFi baglaniyor");
  while (WiFi.status() != WL_CONNECTED) { // Bağlanana kadar beklenir
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi baglandi!");
  Serial.print("IP adresi: ");         // IP adresi yazdırılır
  Serial.println(WiFi.localIP());

  // Kamera sunucusu başlatılır
  startCameraServer();
}

void loop() {
  // Kamera yayını ayrı bir thread olarak çalıştığı için loop fonksiyonuna gerek yok
}
