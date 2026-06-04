#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include "Adafruit_SGP30.h"
#include "Adafruit_TCS34725.h"
#include "DHT.h"

const char* ssid = "";       
const char* password = "";   

#define DHTPIN 4
#define DHTTYPE DHT22

Adafruit_SGP30 sgp30;
Adafruit_TCS34725 tcs = Adafruit_TCS34725(TCS34725_INTEGRATIONTIME_50MS, TCS34725_GAIN_4X);
DHT dht(DHTPIN, DHTTYPE);
AsyncWebServer server(80);

struct SensorData {
  float temperature = 0;
  float humidity = 0;
  uint16_t tvoc = 0;
  uint16_t eco2 = 0;
  uint16_t red = 0;
  uint16_t green = 0;
  uint16_t blue = 0;
  uint16_t clear = 0;
  uint16_t lux = 0;
  String ripeness = "Не определено";
};
SensorData data;

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Умный датчик спелости фруктов</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #1e3c2c, #2a4a35);
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            padding: 20px;
        }
        .container {
            max-width: 650px;
            width: 100%;
            background: rgba(255,255,255,0.95);
            border-radius: 32px;
            box-shadow: 0 20px 35px rgba(0,0,0,0.3);
            overflow: hidden;
            backdrop-filter: blur(2px);
            transition: all 0.3s;
        }
        .header {
            background: #f5a623;
            padding: 25px 20px;
            text-align: center;
            color: #2d2d2d;
        }
        .header h1 {
            font-size: 1.8rem;
            letter-spacing: 1px;
        }
        .header p {
            font-size: 0.9rem;
            opacity: 0.85;
        }
        .content {
            padding: 25px;
        }
        .card {
            background: #fef9e6;
            border-radius: 24px;
            padding: 20px;
            margin-bottom: 20px;
            box-shadow: 0 5px 10px rgba(0,0,0,0.1);
            transition: 0.2s;
        }
        .card h3 {
            border-left: 8px solid #f5a623;
            padding-left: 15px;
            margin-bottom: 15px;
            color: #2d5e3b;
        }
        .sensor-grid {
            display: flex;
            flex-wrap: wrap;
            gap: 15px;
            justify-content: space-between;
        }
        .sensor-item {
            background: white;
            border-radius: 20px;
            padding: 12px;
            flex: 1;
            min-width: 110px;
            text-align: center;
            box-shadow: 0 2px 5px rgba(0,0,0,0.05);
        }
        .sensor-value {
            font-size: 1.9rem;
            font-weight: bold;
            color: #f5a623;
        }
        .sensor-unit {
            font-size: 0.8rem;
            color: #7f8c8d;
        }
        .ripeness-box {
            background: #2e7d32;
            color: white;
            border-radius: 40px;
            padding: 18px;
            text-align: center;
            margin-top: 10px;
        }
        .ripeness-text {
            font-size: 1.8rem;
            font-weight: bold;
            letter-spacing: 1px;
        }
        .bad {
            background: #c62828;
        }
        .warning {
            background: #f57c00;
        }
        .good {
            background: #2e7d32;
        }
        .footer {
            background: #e9ecef;
            padding: 12px;
            text-align: center;
            font-size: 0.75rem;
            color: #5d6d7e;
        }
        @media (max-width: 550px) {
            .sensor-value { font-size: 1.4rem; }
            .ripeness-text { font-size: 1.2rem; }
        }
    </style>
</head>
<body>
<div class="container">
    <div class="header">
        <h1>Smart Ripeness Sensor</h1>
        <p>Следи за свежестью фруктов в реальном времени</p>
    </div>
    <div class="content">
        <div class="card">
            <h3>Стадия спелости</h3>
            <div id="ripenessCard" class="ripeness-box good">
                <div class="ripeness-text" id="ripenessText">Загрузка...</div>
            </div>
        </div>

        <div class="card">
            <h3>Анализ цвета</h3>
            <div class="sensor-grid">
                <div class="sensor-item"><span style="color:#e63946;">Красный</span><div class="sensor-value" id="redVal">-</div><div class="sensor-unit">RAW</div></div>
                <div class="sensor-item"><span style="color:#2e7d32;">Зелёный</span><div class="sensor-value" id="greenVal">-</div><div class="sensor-unit">RAW</div></div>
                <div class="sensor-item"><span style="color:#1e88e5;">Синий</span><div class="sensor-value" id="blueVal">-</div><div class="sensor-unit">RAW</div></div>
            </div>
        </div>

        <div class="card">
            <h3>Микроклимат</h3>
            <div class="sensor-grid">
                <div class="sensor-item">Темп.<div class="sensor-value" id="tempVal">-</div><div class="sensor-unit">°C</div></div>
                <div class="sensor-item">Влаж.<div class="sensor-value" id="humVal">-</div><div class="sensor-unit">%</div></div>
                <div class="sensor-item">TVOC<div class="sensor-value" id="tvocVal">-</div><div class="sensor-unit">ppb</div></div>
                <div class="sensor-item">eCO₂<div class="sensor-value" id="eco2Val">-</div><div class="sensor-unit">ppm</div></div>
            </div>
        </div>
        <div class="card">
            <h3>Освещенность</h3>
            <div class="sensor-grid">
                <div class="sensor-item"> Люкс<div class="sensor-value" id="luxVal">-</div><div class="sensor-unit">lux</div></div>
            </div>
        </div>
    </div>
    <div class="footer">
         Обновление каждые 3 секунды | IoT проект
    </div>
</div>
<script>
    function fetchData() {
        fetch('/data')
            .then(response => response.json())
            .then(data => {
                document.getElementById('redVal').innerText = data.red;
                document.getElementById('greenVal').innerText = data.green;
                document.getElementById('blueVal').innerText = data.blue;
                document.getElementById('tempVal').innerText = data.temp;
                document.getElementById('humVal').innerText = data.hum;
                document.getElementById('tvocVal').innerText = data.tvoc;
                document.getElementById('eco2Val').innerText = data.eco2;
                document.getElementById('luxVal').innerText = data.lux;
                document.getElementById('ripenessText').innerText = data.ripeness;
                
                let card = document.getElementById('ripenessCard');
                card.classList.remove('good', 'warning', 'bad');
                if (data.ripeness.includes('СПЕЛЫЙ')) card.classList.add('good');
                else if (data.ripeness.includes('Портится') || data.ripeness.includes('Переспелый')) card.classList.add('bad');
                else if (data.ripeness.includes('Неспелый')) card.classList.add('warning');
                else card.classList.add('good');
            })
            .catch(err => console.log('Ошибка загрузки:', err));
    }
    setInterval(fetchData, 3000);
    window.onload = fetchData;
</script>
</body>
</html>
)rawliteral";

String computeRipeness(uint16_t r, uint16_t g, uint16_t b, uint16_t tvoc, float temp, float hum) {
  
  if (g > r && g > b && (g > r + 30)) {
    if (tvoc < 400) return "Неспелый (зелёный)";
    else return "Начало созревания";
  }
  else if (r > b && g > b && (abs(r - g) < 100)) {
    if (tvoc < 600) return "Спелый, но ещё плотный";
    else if (tvoc < 1200) return "СПЕЛЫЙ! Идеально";
    else return "СПЕЛЫЙ, скоро перезреет";
  }
  else if ((b > r && b > g) || tvoc > 1800 || hum > 85) {
    return "Переспелый / Портится";
  }
  else {
    return "Уточняется...";
  }
}

void readSensors() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (!isnan(h) && !isnan(t)) {
    data.humidity = h;
    data.temperature = t;
  } else {
    data.humidity = -1;
    data.temperature = -1;
  }

  if (sgp30.IAQmeasure()) {
    data.tvoc = sgp30.TVOC;
    data.eco2 = sgp30.eCO2;
  } else {
    data.tvoc = 0;
    data.eco2 = 0;
  }

  uint16_t r, g, b, c;
  tcs.getRawData(&r, &g, &b, &c);
  data.red = r;
  data.green = g;
  data.blue = b;
  data.clear = c;
  data.lux = tcs.calculateLux(r, g, b);

  data.ripeness = computeRipeness(data.red, data.green, data.blue, data.tvoc, data.temperature, data.humidity);
}

void handleDataRequest(AsyncWebServerRequest *request) {
  readSensors(); 
  String json = "{";
  json += "\"red\":" + String(data.red) + ",";
  json += "\"green\":" + String(data.green) + ",";
  json += "\"blue\":" + String(data.blue) + ",";
  json += "\"temp\":" + String(data.temperature) + ",";
  json += "\"hum\":" + String(data.humidity) + ",";
  json += "\"tvoc\":" + String(data.tvoc) + ",";
  json += "\"eco2\":" + String(data.eco2) + ",";
  json += "\"lux\":" + String(data.lux) + ",";
  json += "\"ripeness\":\"" + data.ripeness + "\"";
  json += "}";
  request->send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  Wire.begin();

  dht.begin();

  if (!sgp30.begin()) {
    Serial.println("SGP30 ошибка!");
    while (1);
  }
  if (!tcs.begin()) {
    Serial.println("TCS34725 ошибка!");
    while (1);
  }
  tcs.setInterrupt(false);

  WiFi.begin(ssid, password);
  Serial.print("Подключение к Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi подключён");
  Serial.print("IP-адрес: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });
  server.on("/data", HTTP_GET, handleDataRequest);
  server.begin();
  Serial.println("Веб-сервер запущен");
}

void loop() {
}