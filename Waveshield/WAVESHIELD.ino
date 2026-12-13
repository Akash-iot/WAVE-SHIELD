#include <ESP8266WiFi.h>
#include <Wire.h>
#include <SPI.h>
#include <RF24.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <user_interface.h>

// ==================================================
// WAVESHIELD CONFIGURATION
// ==================================================

#define OLED_WIDTH 128
#define OLED_HEIGHT 64

Adafruit_SSD1306 display(
  OLED_WIDTH, OLED_HEIGHT, &Wire, -1
);

// ESP8266 GPIO PIN DEFINITIONS
#define OLED_SDA 4       // D2
#define OLED_SCL 5       // D1

#define BTN_UP 16        // D0
#define BTN_DOWN 0       // D3
#define BTN_SELECT 2     // D4

#define NRF_CE 15        // D8
#define NRF1_CSN 1       // TX
#define NRF2_CSN 3       // RX

RF24 radio1(NRF_CE, NRF1_CSN);
RF24 radio2(NRF_CE, NRF2_CSN);

// ==================================================
// MENU
// ==================================================

const char* menuItems[] = {
  "WiFi Scanner",
  "Deauth Detector",
  "Signal Monitor",
  "NRF Antenna Check",
  "System Info"
};

const uint8_t MENU_COUNT = 5;

int selectedItem = 0;
int firstVisible = 0;

// ==================================================
// BUTTON CONTROL
// ==================================================

enum Button {
  NONE,
  UP,
  DOWN,
  SELECT
};

Button readButton() {

  if (digitalRead(BTN_UP) == HIGH)
    return UP;

  if (digitalRead(BTN_DOWN) == LOW)
    return DOWN;

  if (digitalRead(BTN_SELECT) == LOW)
    return SELECT;

  return NONE;
}

Button waitButton() {

  Button b = NONE;

  while (b == NONE) {
    b = readButton();
    delay(20);
  }

  delay(180);

  while (readButton() != NONE) {
    delay(20);
  }

  return b;
}

// ==================================================
// INTRO ANIMATION
// ==================================================

const uint16_t COS_T[16] PROGMEM = {
  256,256,255,253,250,247,243,239,
  234,228,222,215,207,199,190,181
};

const uint8_t SIN_T[16] PROGMEM = {
  0,13,27,40,53,66,79,92,
  104,116,128,139,150,161,171,181
};

const int8_t WAVE_T[16] PROGMEM = {
  0,2,4,6,7,6,4,2,
  0,-2,-4,-6,-7,-6,-4,-2
};

const uint8_t SHIELD[7][2] PROGMEM = {
  {64,6},{84,13},{81,40},
  {64,57},{47,40},{44,13},{64,6}
};

void show(uint16_t ms) {
  display.display();
  delay(ms);
}

void drawWaves(int r) {

  for (uint8_t i = 0; i < 16; i++) {

    int dx = (r * pgm_read_word(&COS_T[i])) >> 8;
    int dy = (r * pgm_read_byte(&SIN_T[i])) >> 8;

    for (int8_t sx = -1; sx <= 1; sx += 2) {
      for (int8_t sy = -1; sy <= 1; sy += 2) {

        display.drawPixel(
          64 + sx * dx,
          32 + sy * dy,
          SSD1306_WHITE
        );
      }
    }
  }
}

void waveScene() {

  for (uint8_t f = 0; f < 48; f++) {

    display.clearDisplay();

    display.fillCircle(
      64, 32, 3, SSD1306_WHITE
    );

    for (uint8_t i = 0; i < 3; i++) {

      uint8_t r = (f * 3 + i * 20) % 60;

      if (r > 5)
        drawWaves(r);
    }

    show(30);
  }
}

void shieldScene() {

  display.clearDisplay();

  for (uint8_t i = 0; i < 6; i++) {

    int x0 = pgm_read_byte(&SHIELD[i][0]);
    int y0 = pgm_read_byte(&SHIELD[i][1]);

    int x1 = pgm_read_byte(&SHIELD[i + 1][0]);
    int y1 = pgm_read_byte(&SHIELD[i + 1][1]);

    for (int s = 1; s <= 6; s++) {

      display.drawLine(
        x0, y0,
        x0 + (x1 - x0) * s / 6,
        y0 + (y1 - y0) * s / 6,
        SSD1306_WHITE
      );

      show(10);
    }
  }

  for (uint8_t i = 0; i <= 24; i++) {

    int y = 30 + (int8_t)
      pgm_read_byte(&WAVE_T[i & 15]);

    display.drawFastVLine(
      52 + i, y, 2, SSD1306_WHITE
    );

    show(15);
  }

  for (uint8_t i = 0; i < 4; i++) {
    display.invertDisplay(!(i & 1));
    delay(100);
  }

  display.invertDisplay(false);
  delay(500);
}

void titleScene() {

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setTextWrap(false);

  for (int s = 0; s <= 20; s++) {

    display.clearDisplay();

    display.setCursor(-48 + 89 * s / 20, 8);
    display.print(F("WAVE"));

    display.setCursor(128 - 99 * s / 20, 28);
    display.print(F("SHIELD"));

    show(25);
  }
}

void loadingScene() {

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(28, 35);
  display.println(F("INITIALIZING"));

  display.drawRoundRect(
    14, 50, 100, 9, 3, SSD1306_WHITE
  );

  for (uint8_t w = 3; w <= 96; w += 3) {

    display.fillRect(
      16, 52, w, 5, SSD1306_WHITE
    );

    show(40);
  }

  delay(500);
}

void playIntro() {

  waveScene();
  shieldScene();
  titleScene();
  loadingScene();
}

// ==================================================
// MAIN MENU
// ==================================================

void openSelectedMenu();

void drawMenu() {

  display.clearDisplay();

  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);

  display.setCursor(30, 0);
  display.println(F("WAVESHIELD"));

  display.drawLine(0, 11, 128, 11, SSD1306_WHITE);

  for (int i = 0; i < 4; i++) {

    int item = firstVisible + i;

    if (item >= MENU_COUNT)
      break;

    display.setCursor(3, 16 + i * 11);

    display.print(
      item == selectedItem ? F("> ") : F("  ")
    );

    display.println(menuItems[item]);
  }

  display.drawLine(0, 59, 128, 59, SSD1306_WHITE);

  display.setCursor(8, 60);
  display.print(F("UP/DOWN SELECT"));

  display.display();
}

void updateMenu() {

  Button b = waitButton();

  if (b == UP) {
    selectedItem--;

    if (selectedItem < 0)
      selectedItem = MENU_COUNT - 1;
  }

  if (b == DOWN) {
    selectedItem++;

    if (selectedItem >= MENU_COUNT)
      selectedItem = 0;
  }

  firstVisible = selectedItem;

  if (firstVisible > MENU_COUNT - 4)
    firstVisible = MENU_COUNT - 4;

  if (b == SELECT)
    openSelectedMenu();

  drawMenu();
}

// ==================================================
// WIFI SCANNER
// ==================================================

void wifiScanner() {

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("WIFI SCANNER"));
  display.println(F("Scanning..."));
  display.display();

  int count = WiFi.scanNetworks();

  if (count <= 0) {

    display.clearDisplay();
    display.setCursor(0, 10);
    display.println(F("No networks found"));
    display.println(F("SELECT: BACK"));
    display.display();

    waitButton();
    WiFi.scanDelete();
    return;
  }

  int index = 0;

  while (true) {

    display.clearDisplay();

    display.setCursor(0, 0);
    display.println(F("WIFI NETWORKS"));

    display.setCursor(0, 11);
    display.print(index + 1);
    display.print('/');
    display.println(count);

    display.setCursor(0, 22);
    display.println(WiFi.SSID(index));

    display.setCursor(0, 32);
    display.print(F("RSSI: "));
    display.print(WiFi.RSSI(index));
    display.println(F(" dBm"));

    display.setCursor(0, 42);
    display.print(F("CHANNEL: "));
    display.println(WiFi.channel(index));

    display.setCursor(0, 52);
    display.print(F("MAC: "));
    display.println(WiFi.BSSIDstr(index));

    display.display();

    Button b = waitButton();

    if (b == UP)
      index = (index + count - 1) % count;

    if (b == DOWN)
      index = (index + 1) % count;

    if (b == SELECT)
      break;
  }

  WiFi.scanDelete();
}

// ==================================================
// PASSIVE DEAUTH DETECTOR
// ==================================================

volatile uint32_t deauthCount = 0;
volatile uint32_t disassocCount = 0;
volatile uint32_t managementCount = 0;

uint8_t monitorChannel = 1;

// Rolling graph: one sample every 250 ms.
// Each sample is the number of deauth + disassociation
// frames observed during that interval.
const uint8_t GRAPH_POINTS = 32;
uint16_t activityHistory[GRAPH_POINTS];
uint8_t graphPosition = 0;

// Legacy ESP8266 SDK callback layout.
// Verify this buffer layout against your installed
// ESP8266 Arduino core version.

void snifferCallback(uint8_t *buffer, uint16_t length) {

  if (length != 128)
    return;

  uint8_t *frame = buffer + 12;

  uint16_t frameLength =
    buffer[126] | ((uint16_t)buffer[127] << 8);

  if (frameLength < 2 || frameLength > 112)
    return;

  uint8_t frameControl = frame[0];

  // Management frame
  if ((frameControl & 0x0C) != 0)
    return;

  managementCount++;

  // Deauthentication subtype
  if ((frameControl & 0xFC) == 0xC0)
    deauthCount++;

  // Disassociation subtype
  if ((frameControl & 0xFC) == 0xA0)
    disassocCount++;
}

// ==================================================
// MANUAL WIFI CHANNEL SELECTION
// ==================================================

void selectMonitorChannel() {

  monitorChannel = 1;

  while (true) {

    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(17, 0);
    display.println(F("SELECT WIFI CHANNEL"));

    display.drawLine(0, 12, 128, 12, SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(42, 23);

    display.print(F("CH "));
    display.println(monitorChannel);

    display.setTextSize(1);

    display.setCursor(0, 48);
    display.println(F("UP/DOWN: CHANGE"));

    display.setCursor(0, 57);
    display.println(F("SELECT: START"));

    display.display();

    Button b = waitButton();

    if (b == UP) {

      monitorChannel++;

      if (monitorChannel > 13)
        monitorChannel = 1;
    }

    if (b == DOWN) {

      monitorChannel--;

      if (monitorChannel < 1)
        monitorChannel = 13;
    }

    if (b == SELECT)
      break;
  }
}

// ==================================================
// DEAUTH MONITOR
// ==================================================

void stopDetector() {

  wifi_promiscuous_enable(0);
}

void clearActivityGraph() {
  for (uint8_t i = 0; i < GRAPH_POINTS; i++) {
    activityHistory[i] = 0;
  }
  graphPosition = 0;
}

// Draw the last 32 activity samples as a scrolling line graph.
void drawActivityGraph() {
  const int graphTop = 42;
  const int graphBottom = 55;
  const int graphHeight = graphBottom - graphTop;

  uint16_t maxValue = 4;

  for (uint8_t i = 0; i < GRAPH_POINTS; i++) {
    if (activityHistory[i] > maxValue) {
      maxValue = activityHistory[i];
    }
  }

  display.drawRect(0, graphTop - 1, 128, graphHeight + 3, SSD1306_WHITE);
  display.drawFastHLine(1, graphBottom, 126, SSD1306_WHITE);

  // Plot samples from oldest to newest.
  for (uint8_t i = 1; i < GRAPH_POINTS; i++) {
    uint8_t previousIndex = (graphPosition + i - 1) % GRAPH_POINTS;
    uint8_t currentIndex  = (graphPosition + i) % GRAPH_POINTS;

    int y1 = map(activityHistory[previousIndex], 0, maxValue,
                 graphBottom - 1, graphTop);
    int y2 = map(activityHistory[currentIndex], 0, maxValue,
                 graphBottom - 1, graphTop);

    int x1 = (i - 1) * 4 + 2;
    int x2 = i * 4 + 2;

    display.drawLine(x1, y1, x2, y2, SSD1306_WHITE);
  }
}

void deauthDetector() {
  // First choose the channel.
  selectMonitorChannel();

  deauthCount = 0;
  disassocCount = 0;
  managementCount = 0;
  clearActivityGraph();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);

  // Start passive monitoring on the selected channel.
  wifi_set_channel(monitorChannel);
  wifi_set_promiscuous_rx_cb(snifferCallback);
  wifi_promiscuous_enable(1);

  uint32_t previousDeauth = 0;
  uint32_t previousDisassoc = 0;

  while (true) {
    // Snapshot counters updated by the packet callback.
    uint32_t currentDeauth = deauthCount;
    uint32_t currentDisassoc = disassocCount;
    uint32_t currentManagement = managementCount;

    // New frames received during this 250 ms interval.
    uint32_t newDeauth = currentDeauth - previousDeauth;
    uint32_t newDisassoc = currentDisassoc - previousDisassoc;
    uint32_t intervalActivity = newDeauth + newDisassoc;

    previousDeauth = currentDeauth;
    previousDisassoc = currentDisassoc;

    activityHistory[graphPosition] =
      (intervalActivity > 65535UL) ? 65535 : (uint16_t)intervalActivity;
    graphPosition = (graphPosition + 1) % GRAPH_POINTS;

    const char* activityStatus = "LOW";
    if (intervalActivity >= 4) {
      activityStatus = "HIGH";
    } else if (intervalActivity >= 1) {
      activityStatus = "MED";
    }

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 0);
    display.println(F("LIVE DEAUTH MONITOR"));
    display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    display.setCursor(0, 13);
    display.print(F("CH:"));
    display.print(monitorChannel);
    display.print(F("  MGMT:"));
    display.println(currentManagement);

    display.setCursor(0, 23);
    display.print(F("D:"));
    display.print(currentDeauth);
    display.print(F("  S:"));
    display.println(currentDisassoc);

    display.setCursor(0, 33);
    display.print(F("ACTIVITY:"));
    display.print(activityStatus);
    display.print(F(" +"));
    display.print(intervalActivity);
    display.println(F("/250ms"));

    drawActivityGraph();

    display.setCursor(0, 57);
    display.print(F("SELECT: STOP"));
    display.display();

    if (readButton() == SELECT) {
      waitButton();
      break;
    }

    delay(250);
  }

  stopDetector();
}

// ==================================================
// SIGNAL MONITOR
// ==================================================

int signalHistory[64];
int signalPosition = 0;

void signalMonitor() {

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("SIGNAL MONITOR"));
  display.println(F("Scanning..."));
  display.display();

  int count = WiFi.scanNetworks();

  if (count <= 0) {

    display.clearDisplay();
    display.setCursor(0, 10);
    display.println(F("No networks found"));
    display.println(F("SELECT: BACK"));
    display.display();

    waitButton();
    WiFi.scanDelete();
    return;
  }

  int index = 0;

  // Network selection screen
  while (true) {

    display.clearDisplay();

    display.setCursor(0, 0);
    display.println(F("SELECT NETWORK"));

    display.setCursor(0, 16);
    display.println(WiFi.SSID(index));

    display.setCursor(0, 30);
    display.print(F("RSSI: "));
    display.println(WiFi.RSSI(index));

    display.setCursor(0, 42);
    display.print(F("CHANNEL: "));
    display.println(WiFi.channel(index));

    display.setCursor(0, 56);
    display.println(F("UP/DN SELECT"));

    display.display();

    Button b = waitButton();

    if (b == UP)
      index = (index + count - 1) % count;

    if (b == DOWN)
      index = (index + 1) % count;

    if (b == SELECT)
      break;
  }

  String target = WiFi.SSID(index);

  WiFi.scanDelete();

  for (int i = 0; i < 64; i++)
    signalHistory[i] = -100;

  signalPosition = 0;

  // Live signal monitoring
  while (true) {

    int found = WiFi.scanNetworks();

    int rssi = -100;
    int currentChannel = 0;

    for (int i = 0; i < found; i++) {

      if (WiFi.SSID(i) == target) {

        rssi = WiFi.RSSI(i);
        currentChannel = WiFi.channel(i);
        break;
      }
    }

    WiFi.scanDelete();

    signalHistory[signalPosition] = rssi;
    signalPosition = (signalPosition + 1) % 64;

    display.clearDisplay();

    display.setCursor(0, 0);
    display.println(F("SIGNAL MONITOR"));

    display.setCursor(0, 10);
    display.println(target);

    display.setCursor(0, 20);
    display.print(F("RSSI: "));
    display.print(rssi);
    display.println(F(" dBm"));

    display.setCursor(75, 20);
    display.print(F("CH:"));
    display.println(currentChannel);

    // Signal graph
    for (int i = 1; i < 64; i++) {

      int a = (signalPosition + i - 1) % 64;
      int b = (signalPosition + i) % 64;

      int y1 = map(
        constrain(signalHistory[a], -100, -30),
        -100, -30, 55, 30
      );

      int y2 = map(
        constrain(signalHistory[b], -100, -30),
        -100, -30, 55, 30
      );

      display.drawLine(
        (i - 1) * 2, y1,
        i * 2, y2,
        SSD1306_WHITE
      );
    }

    display.display();

    if (readButton() == SELECT) {

      waitButton();
      break;
    }
  }
}

// ==================================================
// NRF MODULE CHECKER
// ==================================================

void nrfChecker() {

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(F("NRF MODULE CHECK"));
  display.println(F("Testing..."));
  display.display();

  bool first = radio1.begin();

  radio1.powerDown();

  bool second = radio2.begin();

  radio2.powerDown();

  display.clearDisplay();

  display.setCursor(0, 0);
  display.println(F("NRF TEST RESULTS"));

  display.println();

  display.print(F("MODULE 1: "));
  display.println(first ? F("FOUND") : F("NOT FOUND"));

  display.print(F("MODULE 2: "));
  display.println(second ? F("FOUND") : F("NOT FOUND"));

  display.println();
  display.println(F("SPI COMMUNICATION"));

  display.display();

  waitButton();
}

// ==================================================
// SYSTEM INFORMATION
// ==================================================

void aboutScreen() {

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(25, 0);
  display.println("WAVESHIELD");

  display.drawLine(0, 11, 128, 11, SSD1306_WHITE);

  display.setCursor(0, 17);
  display.println("DEVELOPER");

  display.setTextSize(2);
  display.setCursor(0, 28);
  display.println("AKASH M");

  display.setTextSize(1);
  display.setCursor(0, 48);
  display.println("Cybersecurity Enthusiast");

  display.setCursor(0, 57);
  display.println("IoT Security Researcher");

  display.display();

  waitButton();
}

// ==================================================
// MENU HANDLER
// ==================================================

void openSelectedMenu() {

  switch (selectedItem) {

    case 0:
      wifiScanner();
      break;

    case 1:
      deauthDetector();
      break;

    case 2:
      signalMonitor();
      break;

    case 3:
      nrfChecker();
      break;

    case 4:
      aboutScreen();
      break;
  }

  drawMenu();
}

// ==================================================
// SETUP
// ==================================================

void setup() {

  // Button configuration
  pinMode(BTN_UP, INPUT_PULLDOWN_16);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_SELECT, INPUT_PULLUP);

  // OLED initialization
  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(
    SSD1306_SWITCHCAPVCC,
    0x3C
  )) {

    while (true) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();

  // SPI initialization for nRF modules
  SPI.begin();

  // Keep nRF CE low during startup
  pinMode(NRF_CE, OUTPUT);
  digitalWrite(NRF_CE, LOW);

  // Intro animation
  playIntro();

  // Main menu
  drawMenu();
}

// ==================================================
// MAIN LOOP
// ==================================================

void loop() {

  updateMenu();
}