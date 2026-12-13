/*
 * ============================================================================
 *  Peekboard – Hardware Test v1.1
 * ============================================================================
 *  First bring-up sketch for the Peekboard desk display.
 *  Tests: display (colours, orientation, speed), backlight PWM, both SK6812
 *  LEDs, rotary encoder (turn + push), BTN1–BTN3, PSRAM/flash info.
 *
 *  Board settings (Arduino IDE, esp32 core 3.x by Espressif):
 *    Board ............ ESP32S3 Dev Module
 *    USB CDC On Boot .. Enabled        (Serial runs over the USB-C port)
 *    Flash Size ....... 16MB (128Mb)
 *    PSRAM ............ OPI PSRAM      (N16R8 = octal PSRAM)
 *    Upload Mode ...... UART0 / Hardware CDC (default)
 *  If upload fails: hold BOOT, tap RESET, release BOOT, upload again.
 *
 *  Libraries (Library Manager):
 *    - LovyanGFX           by lovyan03
 *    - Adafruit NeoPixel   by Adafruit
 *
 *  Serial monitor: 115200 baud. Commands: h = help
 * ============================================================================
 */

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <Adafruit_NeoPixel.h>

// ---------------------------------------------------------------------------
//  Pin map 
// ---------------------------------------------------------------------------
#define PIN_TFT_SCK   12
#define PIN_TFT_MOSI  11
#define PIN_TFT_CS    10
#define PIN_TFT_DC     9
#define PIN_TFT_RST   14
#define PIN_TFT_BL    21   // P-MOSFET Q1 -> LOW = backlight ON

#define PIN_ENC_A      4
#define PIN_ENC_B      5
#define PIN_ENC_SW     6
#define PIN_BTN1       7
#define PIN_BTN2      15
#define PIN_BTN3      16

#define PIN_LED       38   // -> 74AHCT1G125 -> D1 -> D2
#define NUM_LEDS       2

// ---------------------------------------------------------------------------
//  Display tuning – change these if the colour test looks wrong
// ---------------------------------------------------------------------------
#define TFT_ROTATION   1          // 1 or 3 = landscape (try 3 if upside down)
#define TFT_INVERT     false      // white shows as black?  -> set true
#define TFT_BGR        false      // red and blue swapped?  -> set true
#define TFT_SPI_HZ     40000000   // 40 MHz safe start, try 80000000 later

#define BL_PWM_FREQ    20000      // 20 kHz, no audible whine
#define BL_PWM_BITS    8
#define LED_BRIGHTNESS 60         // 0–255, keep low on USB

// ---------------------------------------------------------------------------
//  LovyanGFX configuration for the 4.0" ST7796S (MSP4030)
// ---------------------------------------------------------------------------
class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_ST7796 _panel;
  lgfx::Bus_SPI      _bus;
public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = TFT_SPI_HZ;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = PIN_TFT_SCK;
      cfg.pin_mosi    = PIN_TFT_MOSI;
      cfg.pin_miso    = -1;           // SDO not connected
      cfg.pin_dc      = PIN_TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs          = PIN_TFT_CS;
      cfg.pin_rst         = PIN_TFT_RST;
      cfg.pin_busy        = -1;
      cfg.panel_width     = 320;
      cfg.panel_height    = 480;
      cfg.offset_x        = 0;
      cfg.offset_y        = 0;
      cfg.offset_rotation = 0;
      cfg.readable        = false;
      cfg.invert          = TFT_INVERT;
      cfg.rgb_order       = TFT_BGR;
      cfg.dlen_16bit      = false;
      cfg.bus_shared      = false;
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

LGFX tft;
Adafruit_NeoPixel leds(NUM_LEDS, PIN_LED, NEO_GRB + NEO_KHZ800);

// ---------------------------------------------------------------------------
//  Colours (RGB565)
// ---------------------------------------------------------------------------
static const uint16_t C_BG     = 0x10A2;   // dark grey-blue
static const uint16_t C_PANEL  = 0x2124;
static const uint16_t C_TEXT   = TFT_WHITE;
static const uint16_t C_DIM    = 0x8410;
static const uint16_t C_ACCENT = 0x05FF;   // cyan
static const uint16_t C_OK     = 0x07E0;
static const uint16_t C_ACTIVE = 0xFD20;   // orange

// ---------------------------------------------------------------------------
//  Encoder (interrupt-driven quadrature decoder)
// ---------------------------------------------------------------------------
volatile int32_t encRaw = 0;
volatile uint8_t encState = 0;
static const int8_t ENC_TABLE[16] = {0,-1,1,0, 1,0,0,-1, -1,0,0,1, 0,1,-1,0};

void IRAM_ATTR encISR() {
  encState = ((encState << 2) | (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B)) & 0x0F;
  encRaw += ENC_TABLE[encState];
}

int32_t encDetents() {               // EC11: 4 transitions per detent
  noInterrupts(); int32_t r = encRaw; interrupts();
  return r / 4;
}

// ---------------------------------------------------------------------------
//  Buttons (simple debounce)
// ---------------------------------------------------------------------------
// update() is a member function on purpose: the Arduino IDE auto-generates
// prototypes for free functions ABOVE the struct, which breaks compilation.
struct Button {
  uint8_t pin; const char* name;
  bool state; bool lastRaw; uint32_t lastChange; bool seen;

  // returns true on a fresh press
  bool update() {
    bool raw = digitalRead(pin);               // LOW = pressed
    if (raw != lastRaw) { lastRaw = raw; lastChange = millis(); }
    if (millis() - lastChange > 20) {
      bool pressed = (raw == LOW);
      if (pressed != state) {
        state = pressed;
        if (pressed) { seen = true; return true; }
      }
    }
    return false;
  }
};
Button buttons[] = {
  {PIN_ENC_SW, "ENC SW", false, true, 0, false},
  {PIN_BTN1,   "BTN1",   false, true, 0, false},
  {PIN_BTN2,   "BTN2",   false, true, 0, false},
  {PIN_BTN3,   "BTN3",   false, true, 0, false},
};
const uint8_t NUM_BTNS = sizeof(buttons) / sizeof(buttons[0]);


// ---------------------------------------------------------------------------
//  State
// ---------------------------------------------------------------------------
int      blLevel     = 200;          // 0–255
int32_t  lastDet     = 0;
bool     seenCW      = false, seenCCW = false, allOkShown = false;
uint8_t  ledColorIdx[NUM_LEDS] = {0, 0};
float    lastFps     = 0;

const uint32_t LED_COLORS[] = {
  0x000000, 0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF, 0xFF8000, 0x8000FF
};
const char* LED_NAMES[] = {"off", "red", "green", "blue", "white", "orange", "purple"};
const uint8_t NUM_COLORS = sizeof(LED_COLORS) / sizeof(LED_COLORS[0]);

// ---------------------------------------------------------------------------
//  Backlight (inverted: P-MOSFET, LOW = on)
// ---------------------------------------------------------------------------
void setBacklight(int level) {
  blLevel = constrain(level, 0, 255);
  ledcWrite(PIN_TFT_BL, 255 - blLevel);
}

void setLed(uint8_t i, uint32_t rgb) {
  leds.setPixelColor(i, (rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF);
  leds.show();
}

// ---------------------------------------------------------------------------
//  Tests
// ---------------------------------------------------------------------------
void centerText(const char* s, int y, uint16_t col, uint8_t size = 2) {
  tft.setTextSize(size);
  tft.setTextColor(col);
  tft.setTextDatum(textdatum_t::top_center);
  tft.drawString(s, tft.width() / 2, y);
  tft.setTextDatum(textdatum_t::top_left);
}

void displayTest() {
  Serial.println(F("[DISPLAY] colour test: RED, GREEN, BLUE, WHITE, BLACK"));
  struct { uint16_t c; const char* n; } cols[] = {
    {TFT_RED, "RED"}, {TFT_GREEN, "GREEN"}, {TFT_BLUE, "BLUE"},
    {TFT_WHITE, "WHITE"}, {TFT_BLACK, "BLACK"}
  };
  for (auto& c : cols) {
    tft.fillScreen(c.c);
    centerText(c.n, tft.height() / 2 - 12, c.c == TFT_WHITE ? TFT_BLACK : TFT_WHITE, 3);
    delay(700);
  }

  // Gradient bars (check smooth colour steps)
  for (int x = 0; x < tft.width(); x++) {
    uint8_t v = map(x, 0, tft.width() - 1, 0, 255);
    tft.drawFastVLine(x, 0,   80, tft.color565(v, 0, 0));
    tft.drawFastVLine(x, 80,  80, tft.color565(0, v, 0));
    tft.drawFastVLine(x, 160, 80, tft.color565(0, 0, v));
    tft.drawFastVLine(x, 240, 80, tft.color565(v, v, v));
  }
  delay(1500);

  // Orientation check: corner markers + grid
  tft.fillScreen(TFT_BLACK);
  for (int x = 0; x < tft.width(); x += 40)  tft.drawFastVLine(x, 0, tft.height(), 0x2945);
  for (int y = 0; y < tft.height(); y += 40) tft.drawFastHLine(0, y, tft.width(), 0x2945);
  tft.drawRect(0, 0, tft.width(), tft.height(), TFT_WHITE);
  tft.fillTriangle(0, 0, 40, 0, 0, 40, TFT_RED);
  tft.setTextSize(2); tft.setTextColor(TFT_WHITE);
  tft.setCursor(46, 10);  tft.print("TOP LEFT");
  centerText("Header (J2) should be on the LEFT", 130, C_ACCENT);
  centerText("Red corner = top left", 160, TFT_WHITE);
  char buf[40];
  snprintf(buf, sizeof(buf), "%d x %d px", tft.width(), tft.height());
  centerText(buf, 190, C_DIM);
  delay(2500);

  // Speed test: full-screen fills
  uint32_t t0 = millis();
  const int N = 20;
  for (int i = 0; i < N; i++) tft.fillScreen(i & 1 ? TFT_NAVY : TFT_DARKGREEN);
  uint32_t dt = millis() - t0;
  lastFps = N * 1000.0f / dt;
  Serial.printf("[DISPLAY] %d full-screen fills in %lu ms -> %.1f fps @ %d MHz SPI\n",
                N, (unsigned long)dt, lastFps, TFT_SPI_HZ / 1000000);
}

void ledTest() {
  Serial.println(F("[LED] each LED: red, green, blue, white, then rainbow"));
  const uint32_t seq[] = {0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF};
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    for (uint32_t c : seq) { setLed(i, c); delay(300); }
    setLed(i, 0);
  }
  for (int j = 0; j < 256 * 2; j += 4) {
    for (uint8_t i = 0; i < NUM_LEDS; i++)
      leds.setPixelColor(i, leds.gamma32(leds.ColorHSV((j * 256 + i * 32768) & 0xFFFF)));
    leds.show();
    delay(8);
  }
  leds.clear(); leds.show();
}

void backlightTest() {
  Serial.println(F("[BACKLIGHT] fade down and up"));
  int start = blLevel;
  for (int b = 255; b >= 0; b -= 3)  { setBacklight(b); delay(8); }
  delay(300);
  for (int b = 0; b <= 255; b += 3)  { setBacklight(b); delay(8); }
  setBacklight(start);
}

void printInfo() {
  Serial.println(F("------------------------------------------------"));
  Serial.printf("Chip ........ %s rev %d, %d cores, %lu MHz\n",
                ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores(),
                (unsigned long)ESP.getCpuFreqMHz());
  Serial.printf("Flash ....... %lu MB\n", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  Serial.printf("PSRAM ....... %lu KB total, %lu KB free\n",
                (unsigned long)(ESP.getPsramSize() / 1024), (unsigned long)(ESP.getFreePsram() / 1024));
  Serial.printf("Heap ........ %lu KB free\n", (unsigned long)(ESP.getFreeHeap() / 1024));
  if (ESP.getPsramSize() == 0)
    Serial.println(F("!! No PSRAM found -> Tools > PSRAM > OPI PSRAM"));
  Serial.println(F("------------------------------------------------"));
}

void printHelp() {
  Serial.println(F("Commands: d = display test, l = LED test, b = backlight test,"));
  Serial.println(F("          i = chip info, r = reset input checklist, h = help"));
}

// ---------------------------------------------------------------------------
//  Live input screen
// ---------------------------------------------------------------------------
const int ROW_Y0 = 74, ROW_H = 34;

void drawStaticScreen() {
  tft.fillScreen(C_BG);
  tft.fillRect(0, 0, tft.width(), 40, C_PANEL);
  tft.setTextSize(2); tft.setTextColor(C_ACCENT);
  tft.setCursor(12, 12); tft.print("PEEKBOARD");
  tft.setTextColor(C_TEXT); tft.print("  hardware test");

  tft.setTextSize(1); tft.setTextColor(C_DIM);
  tft.setCursor(12, 56);  tft.print("INPUTS");
  tft.setCursor(262, 56); tft.print("SYSTEM");

  const char* rows[] = {"Encoder", "ENC SW", "BTN1", "BTN2", "BTN3"};
  tft.setTextSize(2); tft.setTextColor(C_TEXT);
  for (int i = 0; i < 5; i++) {
    tft.setCursor(12, ROW_Y0 + i * ROW_H + 8);
    tft.print(rows[i]);
  }

  tft.setTextSize(2); tft.setTextColor(C_TEXT);
  char buf[40];
  tft.setCursor(262, ROW_Y0 + 8);
  snprintf(buf, sizeof(buf), "PSRAM %lu MB", (unsigned long)(ESP.getPsramSize() / (1024 * 1024)));
  tft.setTextColor(ESP.getPsramSize() ? C_TEXT : TFT_RED); tft.print(buf);
  tft.setTextColor(C_TEXT);
  tft.setCursor(262, ROW_Y0 + ROW_H + 8);
  snprintf(buf, sizeof(buf), "Flash %lu MB", (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
  tft.print(buf);
  tft.setCursor(262, ROW_Y0 + 2 * ROW_H + 8);
  snprintf(buf, sizeof(buf), "Speed %.0f fps", lastFps);
  tft.print(buf);

  tft.drawFastHLine(0, tft.height() - 44, tft.width(), C_PANEL);
  tft.setTextSize(1); tft.setTextColor(C_DIM);
  tft.setCursor(12, tft.height() - 36);
  tft.print("Encoder: backlight | ENC press: LEDs off | BTN1/2: LED colour");
  tft.setCursor(12, tft.height() - 20);
  tft.print("BTN3: display test again | Serial 115200: h = help");
}

void drawIndicator(int row, bool active, bool seen) {
  int x = 120, y = ROW_Y0 + row * ROW_H + 4;
  tft.fillRoundRect(x, y, 24, 24, 4, active ? C_ACTIVE : C_PANEL);
  tft.drawRoundRect(x, y, 24, 24, 4, active ? C_ACTIVE : C_DIM);
  tft.fillRect(x + 32, y + 4, 60, 18, C_BG);
  if (seen) { tft.setTextSize(2); tft.setTextColor(C_OK); tft.setCursor(x + 32, y + 4); tft.print("OK"); }
}

void drawDynamic() {
  char buf[40];
  tft.setTextSize(2);

  // Encoder row: value + direction ticks
  tft.setTextColor(C_TEXT, C_BG);
  snprintf(buf, sizeof(buf), "%+5ld ", (long)encDetents());
  tft.setCursor(120, ROW_Y0 + 8); tft.print(buf);
  tft.setTextColor(seenCW ? C_OK : C_DIM, C_BG);  tft.setCursor(196, ROW_Y0 + 8); tft.print("CW");
  tft.setTextColor(seenCCW ? C_OK : C_DIM, C_BG); tft.setCursor(226, ROW_Y0 + 8); tft.print("CCW");

  for (uint8_t i = 0; i < NUM_BTNS; i++) drawIndicator(i + 1, buttons[i].state, buttons[i].seen);

  // System column
  tft.setTextColor(C_TEXT, C_BG);
  tft.setCursor(262, ROW_Y0 + 3 * ROW_H + 8);
  snprintf(buf, sizeof(buf), "Light %3d%%  ", blLevel * 100 / 255);
  tft.print(buf);
  tft.setCursor(262, ROW_Y0 + 4 * ROW_H + 8);
  snprintf(buf, sizeof(buf), "LED %-6s%-6s", LED_NAMES[ledColorIdx[0]], LED_NAMES[ledColorIdx[1]]);
  tft.print(buf);

  bool allSeen = seenCW && seenCCW;
  for (uint8_t i = 0; i < NUM_BTNS; i++) allSeen &= buttons[i].seen;
  if (allSeen) {
    tft.fillRoundRect(262, ROW_Y0 + 5 * ROW_H + 2, 200, 30, 6, C_OK);
    tft.setTextColor(TFT_BLACK); tft.setCursor(276, ROW_Y0 + 5 * ROW_H + 10);
    tft.print("ALL INPUTS OK");
    if (!allOkShown) {                       // first time only: log + green LEDs
      allOkShown = true;
      Serial.println(F("[INPUT] all inputs tested OK"));
      for (uint8_t i = 0; i < NUM_LEDS; i++) setLed(i, 0x00FF00);
    }
  }
}

void resetChecklist() {
  seenCW = seenCCW = allOkShown = false;
  for (uint8_t i = 0; i < NUM_BTNS; i++) buttons[i].seen = false;
  drawStaticScreen();
  drawDynamic();
}

// ---------------------------------------------------------------------------
//  Setup / loop
// ---------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);   // wait briefly for USB CDC

  Serial.println(F("\n=== Peekboard hardware test v1.1 ==="));
  printInfo();

  // Backlight first (stays off via R6 until here)
  ledcAttach(PIN_TFT_BL, BL_PWM_FREQ, BL_PWM_BITS);
  setBacklight(0);

  // Inputs (encoder A/B have external 10k pull-ups, the rest use internal ones)
  pinMode(PIN_ENC_A, INPUT);
  pinMode(PIN_ENC_B, INPUT);
  for (uint8_t i = 0; i < NUM_BTNS; i++) pinMode(buttons[i].pin, INPUT_PULLUP);
  encState = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encISR, CHANGE);

  // LEDs
  leds.begin();
  leds.setBrightness(LED_BRIGHTNESS);
  leds.clear(); leds.show();

  // Display
  tft.init();
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(TFT_BLACK);
  setBacklight(blLevel);
  Serial.println(F("[DISPLAY] init done"));

  displayTest();
  ledTest();
  backlightTest();

  drawStaticScreen();
  drawDynamic();
  printHelp();
  Serial.println(F("[INPUT] live test running - press everything once"));
}

void loop() {
  bool dirty = false;

  // Encoder -> backlight
  int32_t det = encDetents();
  if (det != lastDet) {
    int32_t d = det - lastDet;
    if (d > 0) seenCW = true; else seenCCW = true;
    setBacklight(blLevel + d * 8);
    Serial.printf("[ENC] %+ld (%s)  backlight %d%%\n", (long)det, d > 0 ? "CW" : "CCW", blLevel * 100 / 255);
    lastDet = det;
    dirty = true;
  }

  // Buttons
  for (uint8_t i = 0; i < NUM_BTNS; i++) {
    bool before = buttons[i].state;
    if (buttons[i].update()) {
      Serial.printf("[BTN] %s pressed\n", buttons[i].name);
      switch (i) {
        case 0:  // ENC SW: LEDs off
          for (uint8_t l = 0; l < NUM_LEDS; l++) { ledColorIdx[l] = 0; setLed(l, 0); }
          break;
        case 1:  // BTN1: LED1 colour
        case 2:  // BTN2: LED2 colour
        {
          uint8_t l = i - 1;
          ledColorIdx[l] = (ledColorIdx[l] + 1) % NUM_COLORS;
          setLed(l, LED_COLORS[ledColorIdx[l]]);
          break;
        }
        case 3:  // BTN3: rerun display test
          displayTest();
          drawStaticScreen();
          break;
      }
    }
    if (buttons[i].state != before) dirty = true;
  }

  // Serial commands
  if (Serial.available()) {
    char c = Serial.read();
    switch (c) {
      case 'd': displayTest(); drawStaticScreen(); dirty = true; break;
      case 'l': ledTest(); dirty = true; break;
      case 'b': backlightTest(); dirty = true; break;
      case 'i': printInfo(); break;
      case 'r': resetChecklist(); Serial.println(F("[INPUT] checklist reset")); break;
      case 'h': printHelp(); break;
      default: break;
    }
  }

  if (dirty) drawDynamic();
  delay(2);
}