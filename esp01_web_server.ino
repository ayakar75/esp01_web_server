#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <DHT.h>

#define DHTPIN 2
#define DHTTYPE DHT11

const char* ssid = "yakar-redmi";
const char* password = "Zynp5791**";

WiFiServer server(80);
DHT dht(DHTPIN, DHTTYPE);

// API adresi
const char* post_url = "http://www.abdurrahmanyakar.com/api-iot-location/";

// Başlangıç konum (örnek: Ankara)
float latitude = 39.9208;
float longitude = 32.8541;

unsigned long lastPostTime = 0;

// 15 dakika = 900.000 ms
const unsigned long postInterval = 900000;  // 15 dakika

void setup() {
  Serial.begin(9600);
  dht.begin();

  WiFi.hostname("ykr_IoT");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  server.begin();
  Serial.println("IP Adresi: " + WiFi.localIP().toString());

  randomSeed(analogRead(0));
}

void loop() {
  // --- Web sunucu işlevi ---
  WiFiClient client = server.available();
  if (client) {
    while (!client.available()) delay(1);

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html; charset=utf-8");
    client.println();

    String html = "<!DOCTYPE html><html><head><meta charset=\"utf-8\"></head><body>";
    html += "<h2>ykr_IoT Konum Takip Paneli</h2>";
    html += "Cihaz Sıcaklığı: " + String(temp) + " °C<br>";
    html += "Ortam Nemi: " + String(hum) + " %<br>";
    html += "Son Konum: " + String(latitude, 6) + ", " + String(longitude, 6) + "<br>";
    html += "Gönderim Durumu: Başarılı<br>";
    html += "</body></html>";


    client.println(html);
  }
  // --- 15 saniyede bir konum gönder ---
  if (millis() - lastPostTime >= postInterval) {
    lastPostTime = millis();

    float temp = dht.readTemperature();
    float hum = dht.readHumidity();

    float latOffset = random(-90, 90) / 1000000.0;
    float lonOffset = random(-90, 90) / 1000000.0;
    latitude += latOffset;
    longitude += lonOffset;

    WiFiClient client;  // <-- BU YENİ
    HTTPClient http;
    http.begin(client, post_url);  // <-- ESKİ OLAN: http.begin(post_url);

    http.addHeader("Content-Type", "application/json");

    String json = "{";
    json += "\"device_id\":\"ykr_IoT\",";
    json += "\"latitude\":" + String(latitude, 6) + ",";
    json += "\"longitude\":" + String(longitude, 6);
    json += "}";

    int httpCode = http.POST(json);

    if (httpCode > 0) {
      Serial.println("✔️ Konum gönderildi: " + http.getString());
    } else {
      Serial.println("❌ HTTP Hatası: " + String(httpCode));
    }

    http.end();
  }
}
