// #include <Wire.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_SSD1306.h>
// #include "Starting_screen.h"

// /* OLED */
// #define SCREEN_WIDTH 128
// #define SCREEN_HEIGHT 64
// #define OLED_ADDR 0x3C
// Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// /* pins */
// #define SDA_PIN 6
// #define SCL_PIN 7
// #define POT_PIN 4   // ADC pin as requested
// #define BTN_PIN 3   // button (active LOW)
// #define FAN_PIN 18
// #define HUMI_PIN 12  
// /* AHT25 */
// #define AHT25_ADDR 0x38

// /* states */
// enum ScreenState { START_SCREEN, MENU_SCREEN, DETAIL_SCREEN };
// ScreenState screenState = START_SCREEN;
// unsigned long screenTimer = 0;

// /* inputs */
// bool lastButtonState = HIGH;

// /* cache for sensor */
// float currentTemp = 25.0f;
// float currentHum  = 50.0f;

// /* mushrooms */
// struct Mushroom { const char* name; float idealTemp; float idealHum; };
// Mushroom mushrooms[3] = {
//   { "King Oyster", 18.0, 85.0 },
//   { "Shiitake",    22.0, 80.0 },
//   { "Maitake",     20.0, 90.0 }
// };
// int selectedIndex = 0;

// /* -------- AHT25 helpers (robust) -------- */
// bool writeBytes(uint8_t addr, const uint8_t *buf, size_t len) {
//   Wire.beginTransmission(addr);
//   Wire.write(buf, len);
//   return Wire.endTransmission() == 0;
// }

// uint8_t readStatus() {
//   Wire.beginTransmission(AHT25_ADDR);
//   Wire.write(0x71);
//   if (Wire.endTransmission() != 0) return 0xFF;
//   Wire.requestFrom((int)AHT25_ADDR, 1);
//   return Wire.available() ? Wire.read() : 0xFF;
// }

// bool waitReady(uint32_t timeout = 500) {
//   unsigned long start = millis();
//   while (millis() - start < timeout) {
//     Wire.beginTransmission(AHT25_ADDR);
//     Wire.write(0x71);
//     Wire.endTransmission();
//     Wire.requestFrom((int)AHT25_ADDR, 1);
//     if (Wire.available()) {
//       uint8_t st = Wire.read();
//       if ((st & 0x80) == 0) return true;
//     }
//     delay(10);
//   }
//   return false;
// }

// /*
//   Trigger measurement, poll busy, read 6 bytes, reject invalid zero frame.
//   Returns true on successful read (and updates currentTemp/currentHum),
//   false on any failure (leaves previous cached values intact).
// */
// bool readAHT25_once() {
//   const uint8_t triggerCmd[3] = {0xAC, 0x33, 0x00};

//   // Trigger measurement
//   Wire.beginTransmission(AHT25_ADDR);
//   Wire.write(triggerCmd, 3);
//   if (Wire.endTransmission() != 0) {
//     Serial.println("AHT25: trigger failed");
//     return false;
//   }

//   // Wait until busy bit clears (max 500 ms)
//   if (!waitReady(500)) {
//     Serial.println("AHT25: busy timeout");
//     return false;
//   }

//   // Read 6 bytes
//   Wire.requestFrom((int)AHT25_ADDR, 6);
//   if (Wire.available() != 6) {
//     Serial.print("AHT25: read bytes available=");
//     Serial.println(Wire.available());
//     return false;
//   }

//   uint8_t buf[6];
//   for (int i = 0; i < 6; i++) buf[i] = Wire.read();

//   uint32_t rawHum =
//     ((uint32_t)buf[1] << 12) |
//     ((uint32_t)buf[2] << 4) |
//     (buf[3] >> 4);

//   uint32_t rawTemp =
//     ((uint32_t)(buf[3] & 0x0F) << 16) |
//     ((uint32_t)buf[4] << 8) |
//     buf[5];

//   // Reject invalid zero frame (common if read too early)
//   if (rawHum == 0 && rawTemp == 0) {
//     Serial.println("AHT25: invalid zero frame");
//     return false;
//   }

//   const float SCALE = 1048576.0f; // 2^20
//   float hum = (rawHum * 100.0f) / SCALE;
//   float temp = ((rawTemp * 200.0f) / SCALE) - 50.0f;

//   // sanity bounds clamp (just in case)
//   if (hum < 0.0f) hum = 0.0f;
//   if (hum > 100.0f) hum = 100.0f;
//   if (temp < -40.0f) temp = -40.0f;
//   if (temp > 85.0f) temp = 85.0f;

//   currentHum = hum;
//   currentTemp = temp;

//   Serial.print("AHT25 OK -> ");
//   Serial.print(currentTemp, 1);
//   Serial.print(" C , ");
//   Serial.print(currentHum, 1);
//   Serial.println(" %");

//   return true;
// }

// /* -------- setup -------- */
// void setup() {
//   Serial.begin(115200);

//   pinMode(BTN_PIN, INPUT_PULLUP);

//   Wire.begin(SDA_PIN, SCL_PIN);
//   Wire.setClock(100000);

//   if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
//     Serial.println("OLED init failed");
//     while (1);
//   }

//   display.clearDisplay();
//   display.display();

//   // draw starting bitmap once
//   display.clearDisplay();
//   display.drawBitmap(0, 0, Starting_screen, 128, 64, SSD1306_WHITE);
//   display.display();

//   screenTimer = millis();
//   screenState = START_SCREEN;

//   // try simple AHT25 init/calib (non-fatal)
//   if ((readStatus() & 0x18) != 0x18) {
//     const uint8_t calib[] = {0xBE, 0x08, 0x00};
//     writeBytes(AHT25_ADDR, calib, 3);
//     delay(30);
//   }

//   // Force an initial sensor read (best-effort)
//   readAHT25_once();
// }

// /* -------- draw helpers -------- */
// void drawMenu(int sel) {
//   display.clearDisplay();
//   display.setTextColor(SSD1306_WHITE);
//   // title
//   display.setTextSize(1);
//   display.setCursor(8, 0);
//   display.print("Select");

//   // menu items
//   display.setTextSize(1);
//   display.setCursor(28, 18);
//   display.print("King Oyster");
//   display.setCursor(28, 32);
//   display.print("Shiitake");
//   display.setCursor(28, 46);
//   display.print("Maitake");


//   // draw arrow as filled triangle at left of selected row
//   int y = 18 + sel * 14;
//   display.fillTriangle(6, y+3, 16, y+1, 16, y+10, SSD1306_WHITE);

//   display.display();
// }

// void drawDetail(int sel) {
//   display.clearDisplay();
//   display.setTextColor(SSD1306_WHITE);
//   display.setTextSize(1);

//   display.setCursor(0, 0);
//   display.print(mushrooms[sel].name);

//   display.setCursor(0, 14);
//   display.print("Ideal T: ");
//   display.print(mushrooms[sel].idealTemp, 1);
//   display.print(" C");

//   display.setCursor(0, 24);
//   display.print("Ideal RH: ");
//   display.print(mushrooms[sel].idealHum, 1);
//   display.print(" %");

//   display.drawLine(0, 36, 127, 36, SSD1306_WHITE);

//   display.setCursor(0, 40);
//   display.print("Now T: ");
//   display.print(currentTemp, 1);
//   display.print(" C");

//   display.setCursor(0, 52);
//   display.print("Now RH: ");
//   display.print(currentHum, 1);
//   display.print(" %");

//   display.display();
// }

// /* -------- loop -------- */
// void loop() {
//   // sample inputs
//   int potValue = analogRead(POT_PIN);
//   bool buttonState = digitalRead(BTN_PIN);

//   // Debug prints
//   Serial.print("pot=");
//   Serial.print(potValue);
//   Serial.print(" btn=");
//   Serial.print(buttonState);
//   Serial.print(" state=");
//   Serial.println((int)screenState);

//   // handle startup->menu transition and draw menu immediately
//   if (screenState == START_SCREEN) {
//     if (millis() - screenTimer >= 2000) {
//       screenState = MENU_SCREEN;
//       // draw menu immediately
//       // fall through to MENU_SCREEN handling below
//     } else {
//       delay(20);
//       return;
//     }
//   }

//   // MENU_SCREEN: pot mapping as you specified
//   if (screenState == MENU_SCREEN) {
//     if (potValue >= 0 && potValue <= 250) selectedIndex = 0;
//     else if (potValue >= 251 && potValue <= 350) selectedIndex = 1;
//     else selectedIndex = 2; // covers 101..3300 and beyond

//     drawMenu(selectedIndex);

//     // edge detect for button press
//     if (lastButtonState == HIGH && buttonState == LOW) {
//       // attempt one sensor read; if fails we keep last cached values
//       readAHT25_once();
//       screenState = DETAIL_SCREEN;
//       // draw detail immediately
//       drawDetail(selectedIndex);
//     }
//   }
//   // DETAIL_SCREEN: show values, allow live updates and go-back on button
//   else if (screenState == DETAIL_SCREEN) {
//     static unsigned long lastRefresh = 0;
//     if (millis() - lastRefresh > 2000) {
//       // try to update sensor; if fails, cached values stay
//       readAHT25_once();
//       lastRefresh = millis();
//       drawDetail(selectedIndex);
//     }

//     // if button pressed again, go back to menu
//     if (lastButtonState == HIGH && buttonState == LOW) {
//       screenState = MENU_SCREEN;
//       drawMenu(selectedIndex);
//     }
//   }

//   lastButtonState = buttonState;
//   delay(50); // small throttle
// }
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Starting_screen.h"

/* OLED */
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define OLED_ADDR 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

/* pins */
#define SDA_PIN 22
#define SCL_PIN 23
#define POT_PIN 2
#define BTN_PIN 19
#define FAN_PIN 18
#define HUMI_PIN 20

/* AHT25 */
#define AHT25_ADDR 0x38

/* states */
enum ScreenState { START_SCREEN, MENU_SCREEN, DETAIL_SCREEN };
ScreenState screenState = START_SCREEN;
unsigned long screenTimer = 0;

/* inputs */
bool lastButtonState = HIGH;

/* sensor cache */
float currentTemp = 25.0f;
float currentHum  = 50.0f;

/* mushrooms */
struct Mushroom {
  const char* name;
  float idealTemp;
  float idealHum;
};

Mushroom mushrooms[] = {
  { "King Oyster",     18.0, 85.0 },
  { "Shiitake",        22.0, 80.0 },
  { "Maitake",         20.0, 90.0 },
  { "Italian Oyster",  19.0, 88.0 },
  { "Golden Enoki",    15.0, 95.0 }
};

const int MUSHROOM_COUNT = sizeof(mushrooms) / sizeof(mushrooms[0]);
int selectedIndex = 0;

/* -------- AHT25 helpers -------- */
bool writeBytes(uint8_t addr, const uint8_t *buf, size_t len) {
  Wire.beginTransmission(addr);
  Wire.write(buf, len);
  return Wire.endTransmission() == 0;
}

uint8_t readStatus() {
  Wire.beginTransmission(AHT25_ADDR);
  Wire.write(0x71);
  if (Wire.endTransmission() != 0) return 0xFF;
  Wire.requestFrom((int)AHT25_ADDR, 1);
  return Wire.available() ? Wire.read() : 0xFF;
}

bool waitReady(uint32_t timeout = 500) {
  unsigned long start = millis();
  while (millis() - start < timeout) {
    Wire.beginTransmission(AHT25_ADDR);
    Wire.write(0x71);
    Wire.endTransmission();
    Wire.requestFrom((int)AHT25_ADDR, 1);
    if (Wire.available()) {
      if ((Wire.read() & 0x80) == 0) return true;
    }
    delay(10);
  }
  return false;
}

bool readAHT25_once() {
  const uint8_t triggerCmd[3] = {0xAC, 0x33, 0x00};

  Wire.beginTransmission(AHT25_ADDR);
  Wire.write(triggerCmd, 3);
  if (Wire.endTransmission() != 0) return false;

  if (!waitReady(500)) return false;

  Wire.requestFrom((int)AHT25_ADDR, 6);
  if (Wire.available() != 6) return false;

  uint8_t buf[6];
  for (int i = 0; i < 6; i++) buf[i] = Wire.read();

  uint32_t rawHum =
    ((uint32_t)buf[1] << 12) |
    ((uint32_t)buf[2] << 4) |
    (buf[3] >> 4);

  uint32_t rawTemp =
    ((uint32_t)(buf[3] & 0x0F) << 16) |
    ((uint32_t)buf[4] << 8) |
    buf[5];

  if (rawHum == 0 && rawTemp == 0) return false;

  const float SCALE = 1048576.0f;
  currentHum  = constrain((rawHum * 100.0f) / SCALE, 0.0f, 100.0f);
  currentTemp = constrain(((rawTemp * 200.0f) / SCALE) - 50.0f, -40.0f, 85.0f);

  return true;
}

/* -------- control logic -------- */
void controlEnvironment(int sel) {
  float idealT = mushrooms[sel].idealTemp;
  float idealH = mushrooms[sel].idealHum;

  if (currentHum > idealH) {
    digitalWrite(FAN_PIN, HIGH);
  } else {
    digitalWrite(FAN_PIN, LOW);
  }

  if (currentHum < idealH) {
    digitalWrite(HUMI_PIN, HIGH);
  } else {
    digitalWrite(HUMI_PIN, LOW);
  }
}

/* -------- setup -------- */
void setup() {
  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(FAN_PIN, OUTPUT);
  pinMode(HUMI_PIN, OUTPUT);

  digitalWrite(FAN_PIN, LOW);
  digitalWrite(HUMI_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);
  Wire.setClock(100000);

  display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR);

  display.clearDisplay();
  display.drawBitmap(0, 0, Starting_screen, 128, 64, SSD1306_WHITE);
  display.display();

  screenTimer = millis();

  if ((readStatus() & 0x18) != 0x18) {
    const uint8_t calib[] = {0xBE, 0x08, 0x00};
    writeBytes(AHT25_ADDR, calib, 3);
    delay(30);
  }

  readAHT25_once();
}

/* -------- draw helpers -------- */
void drawMenu(int sel) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  const int visibleItems = 3;
  int topIndex = sel - 1;

  if (topIndex < 0) topIndex = 0;
  if (topIndex > MUSHROOM_COUNT - visibleItems)
    topIndex = MUSHROOM_COUNT - visibleItems;

  for (int i = 0; i < visibleItems; i++) {
    int itemIndex = topIndex + i;
    int y = 16 + i * 16;

    if (itemIndex < 0 || itemIndex >= MUSHROOM_COUNT) continue;

    if (itemIndex == sel) {
      display.setTextSize(1);          // focused item
      display.setCursor(20, y);
      display.print(mushrooms[itemIndex].name);
    } else {
      display.setTextSize(1);
      display.setCursor(20, y + 4);    // vertical align for size 1
      display.print(mushrooms[itemIndex].name);
    }
  }

  // fixed arrow (always middle row)
  int arrowY = 16 + 1 * 16 + 4;
  display.fillTriangle(4, arrowY + 3, 9, arrowY, 9, arrowY + 6, SSD1306_WHITE);

  display.display();
}

void drawDetail(int sel) {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(0, 0);
  display.print(mushrooms[sel].name);

  display.setCursor(0, 14);
  display.print("Ideal T: ");
  display.print(mushrooms[sel].idealTemp);
  display.print(" C");

  display.setCursor(0, 24);
  display.print("Ideal RH: ");
  display.print(mushrooms[sel].idealHum);
  display.print(" %");

  display.drawLine(0, 36, 127, 36, SSD1306_WHITE);

  display.setCursor(0, 40);
  display.print("Now T: ");
  display.print(currentTemp);
  display.print(" C");

  display.setCursor(0, 52);
  display.print("Now RH: ");
  display.print(currentHum);
  display.print(" %");

  display.display();
}

/* -------- loop -------- */
void loop() {
  int potValue = analogRead(POT_PIN);
  bool buttonState = digitalRead(BTN_PIN);

  if (screenState == START_SCREEN) {
    if (millis() - screenTimer > 2000) {
      screenState = MENU_SCREEN;
    }
    return;
  }

  if (screenState == MENU_SCREEN) {
    static int lastIndex = -1;
    int newIndex = map(potValue, 0, 4095, 0, MUSHROOM_COUNT - 1);
    newIndex = constrain(newIndex, 0, MUSHROOM_COUNT - 1);

if (newIndex != lastIndex) {
  selectedIndex = newIndex;
  drawMenu(selectedIndex);
  lastIndex = newIndex;
}

    selectedIndex = constrain(selectedIndex, 0, MUSHROOM_COUNT - 1);

    drawMenu(selectedIndex);

    if (lastButtonState == HIGH && buttonState == LOW) {
      readAHT25_once();
      screenState = DETAIL_SCREEN;
      drawDetail(selectedIndex);
    }
  }

  else if (screenState == DETAIL_SCREEN) {
    static unsigned long lastUpdate = 0;

    if (millis() - lastUpdate > 2000) {
      readAHT25_once();
      controlEnvironment(selectedIndex);
      drawDetail(selectedIndex);
      lastUpdate = millis();
    }

    if (lastButtonState == HIGH && buttonState == LOW) {
      digitalWrite(FAN_PIN, LOW);
      digitalWrite(HUMI_PIN, LOW);
      screenState = MENU_SCREEN;
    }
  }

  lastButtonState = buttonState;
  delay(50);
}
