#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// I2C Pins for ESP32
#define SDA_PIN 21
#define SCL_PIN 22

// OLED setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Sensor Pins
#define SOIL_MOISTURE_PIN 14  // Analog input
#define LDR_PIN 12            // Digital input
#define DHTPIN 27             // DHT11 data pin
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Draw emoji face based on mood
void drawFace(int x, int y, int mood) {
  display.drawCircle(x, y, 20, SSD1306_WHITE);
  display.fillCircle(x - 6, y - 6, 4, SSD1306_WHITE);
  display.fillCircle(x + 6, y - 6, 4, SSD1306_WHITE);

  if (mood == 1) {
    // Happy
    display.drawLine(x - 7, y + 8, x - 3, y + 10, SSD1306_WHITE);
    display.drawLine(x - 3, y + 10, x + 3, y + 10, SSD1306_WHITE);
    display.drawLine(x + 3, y + 10, x + 7, y + 8, SSD1306_WHITE);
  } else if (mood == 0) {
    // Neutral
    display.drawLine(x - 7, y + 10, x + 7, y + 10, SSD1306_WHITE);
  } else {
    // Sad
    display.drawLine(x - 7, y + 10, x - 3, y + 8, SSD1306_WHITE);
    display.drawLine(x - 3, y + 8, x + 3, y + 8, SSD1306_WHITE);
    display.drawLine(x + 3, y + 8, x + 7, y + 10, SSD1306_WHITE);
  }
}

void i2cScanner() {
  Serial.println("Scanning I2C bus...");
  byte error, address;
  int nDevices = 0;

  for (address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("I2C device found at 0x");
      if (address < 16) Serial.print("0");
      Serial.print(address, HEX);
      Serial.println(" !");
      nDevices++;
    }
  }
  if (nDevices == 0) Serial.println("No I2C devices found.");
  else Serial.println("Scan complete.");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN, 100000);
  pinMode(LDR_PIN, INPUT);
  dht.begin();

  i2cScanner();
  delay(1000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found at 0x3C.");
    while (true);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 10);
  display.print("Smart Plant Monitor");
  display.display();
  delay(2000);
}

void loop() {
  // Read soil moisture
  int moistureRaw = analogRead(SOIL_MOISTURE_PIN);
  moistureRaw = constrain(moistureRaw, 1500, 4095);
  int moisturePercent = map(moistureRaw, 4095, 1500, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  // Read DHT sensor
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {
    Serial.println("DHT sensor read failed!");
    temp = 0.0;
    hum = 0.0;
  }

  int ldrValue = digitalRead(LDR_PIN);

  // Condition checks
  bool isMoistureGood = (moisturePercent > 30);
  bool isTempGood = (temp >= 15.0 && temp <= 35.0);
  bool isHumidityGood = (hum >= 30.0 && hum <= 80.0);
  bool isLightGood = (ldrValue == LOW); // LDR LOW means bright

  int mood = 1;
  if (!isMoistureGood) mood = -1;
  else if (!isTempGood || !isHumidityGood || !isLightGood) mood = 0;

  // Display Output
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);

  int faceX = 104;
  int faceY = 26;

  if (mood == 1) {
    display.print("Plant is Healthy");
    faceX = SCREEN_WIDTH / 2;
    faceY = (SCREEN_HEIGHT / 2) + 10; // Add spacing below the text
  } else {
    display.print("Warning:");
    int y = 10;
    if (!isMoistureGood) { display.setCursor(0, y); display.print("Water low!"); y += 10; }
    if (!isTempGood) { display.setCursor(0, y); display.print("Temp abnormal!"); y += 10; }
    if (!isHumidityGood) { display.setCursor(0, y); display.print("Humidity abnormal!"); y += 10; }
    if (!isLightGood) { display.setCursor(0, y); display.print("Light low!"); y += 10; }
  }

  drawFace(faceX, faceY, mood);
  display.display();

  // Serial Debug
  Serial.print("Moisture Raw: ");
  Serial.print(moistureRaw);
  Serial.print(", Moisture %: ");
  Serial.print(moisturePercent);
  Serial.print("%, Temp: ");
  Serial.print(temp);
  Serial.print("°C, Hum: ");
  Serial.print(hum);
  Serial.print("%, LDR Value: ");
  Serial.println(ldrValue == LOW ? "Bright (LOW)" : "Dark (HIGH)");

  delay(3000);
}
