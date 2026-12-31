// Ravyn Lenae - Love Me Not | Start at 0:41.9 (42.4s), press BOOT (GPIO 0) to restart

#include <math.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

constexpr float BPM = 114.0f;
constexpr float BEAT_MS = 60000.0f / BPM;
constexpr uint32_t TOTAL_DURATION_MS = 42400;
constexpr uint32_t CHAR_MS = 28;

enum SceneStyle {
  STYLE_HEARTS,
  STYLE_STARS,
  STYLE_PAIR,
  STYLE_KAWAII,
  STYLE_DAISY_HOOK,
  STYLE_TIGHT_HOOK
};

struct LyricScene {
  uint32_t startMs;
  SceneStyle style;
  const char* line1;
  const char* line2;
  bool winkFlag;
};

const char* SONG_TITLE = "LOVE ME NOT";
const LyricScene SCENES[] = {
  { 0,     STYLE_HEARTS,     "And oh, it's hard",   "to see you",      false },
  { 1950,  STYLE_HEARTS,     "but I wish you",      "were right here", false },
  { 4410,  STYLE_STARS,      "Oh, it's hard",       "to leave you",    false },
  { 6350,  STYLE_STARS,      "when I get you",      "everywhere",      false },
  { 8590,  STYLE_PAIR,       "All this time",       "I'm thinking",    false },
  { 10500, STYLE_PAIR,       "I'm strong enough",   "to sink it",      false },
  { 12810, STYLE_KAWAII,     "Oh no, I don't",      "need you",        false },
  { 14700, STYLE_KAWAII,     "but I miss you,",     "come here",       true  },
  { 16790, STYLE_HEARTS,     "And oh, it's hard",   "to see you",      false },
  { 18750, STYLE_HEARTS,     "but I wish you",      "were right here", false },
  { 21290, STYLE_STARS,      "Oh, it's hard",       "to leave you",    false },
  { 23200, STYLE_STARS,      "when I get you",      "everywhere",      false },
  { 25450, STYLE_PAIR,       "All this time",       "I'm thinking",    false },
  { 27350, STYLE_PAIR,       "I'm strong enough",   "to sink it",      false },
  { 29690, STYLE_KAWAII,     "Oh no, I don't",      "need you",        false },
  { 31600, STYLE_KAWAII,     "but I miss you,",     "come here",       true  },
  { 33940, STYLE_DAISY_HOOK, "He love me not,",     "he loves me",     false },
  { 35980, STYLE_TIGHT_HOOK, "He holds me tight,",  "then lets me go", false },
  { 38140, STYLE_DAISY_HOOK, "He love me not,",     "he loves me",     true  },
  { 40220, STYLE_TIGHT_HOOK, "He holds me tight,",  "then lets me go", true  },
};
constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);

uint32_t startMs = 0;

float beatPulse(uint32_t elapsedMs, float sharpness) {
  float beatPos = fmodf((float)elapsedMs, BEAT_MS) / BEAT_MS;
  return expf(-beatPos * sharpness);
}

void pickBestFont(const char* l1, const char* l2, int maxW) {
  const uint8_t* fonts[] = {
    u8g2_font_helvB10_tr,
    u8g2_font_helvB08_tr,
    u8g2_font_6x12_tr,
    u8g2_font_5x8_tr
  };
  for (size_t i = 0; i < 4; i++) {
    u8g2.setFont(fonts[i]);
    int w1 = l1 ? u8g2.getStrWidth(l1) : 0;
    int w2 = l2 ? u8g2.getStrWidth(l2) : 0;
    if (w1 <= maxW && w2 <= maxW) {
      return;
    }
  }
}

void drawHeart(int cx, int cy, bool filled, bool large) {
  if (!large) {

    if (filled) {
      u8g2.drawHLine(cx - 2, cy - 2, 2);
      u8g2.drawHLine(cx + 1, cy - 2, 2);
      u8g2.drawHLine(cx - 3, cy - 1, 7);
      u8g2.drawHLine(cx - 3, cy,     7);
      u8g2.drawHLine(cx - 2, cy + 1, 5);
      u8g2.drawHLine(cx - 1, cy + 2, 3);
      u8g2.drawPixel(cx, cy + 3);
    } else {
      u8g2.drawPixel(cx - 2, cy - 2); u8g2.drawPixel(cx - 1, cy - 2);
      u8g2.drawPixel(cx + 1, cy - 2); u8g2.drawPixel(cx + 2, cy - 2);
      u8g2.drawPixel(cx - 3, cy - 1); u8g2.drawPixel(cx,     cy - 1); u8g2.drawPixel(cx + 3, cy - 1);
      u8g2.drawPixel(cx - 3, cy);     u8g2.drawPixel(cx + 3, cy);
      u8g2.drawPixel(cx - 2, cy + 1); u8g2.drawPixel(cx + 2, cy + 1);
      u8g2.drawPixel(cx - 1, cy + 2); u8g2.drawPixel(cx + 1, cy + 2);
      u8g2.drawPixel(cx, cy + 3);
    }
  } else {

    u8g2.drawHLine(cx - 3, cy - 3, 2);
    u8g2.drawHLine(cx + 2, cy - 3, 2);
    u8g2.drawHLine(cx - 4, cy - 2, 4);
    u8g2.drawHLine(cx + 1, cy - 2, 4);
    u8g2.drawHLine(cx - 4, cy - 1, 9);
    u8g2.drawHLine(cx - 4, cy,     9);
    u8g2.drawHLine(cx - 3, cy + 1, 7);
    u8g2.drawHLine(cx - 2, cy + 2, 5);
    u8g2.drawHLine(cx - 1, cy + 3, 3);
    u8g2.drawPixel(cx, cy + 4);
  }
}

void drawSparkle4(int x, int y, uint8_t phase) {
  uint8_t p = phase % 4;
  u8g2.drawPixel(x, y);
  if (p == 1 || p == 3) {
    u8g2.drawPixel(x - 1, y); u8g2.drawPixel(x + 1, y);
    u8g2.drawPixel(x, y - 1); u8g2.drawPixel(x, y + 1);
  } else if (p == 2) {
    u8g2.drawHLine(x - 2, y, 5);
    u8g2.drawVLine(x, y - 2, 5);
  }
}

void drawKawaiiCat(int cx, int cy, uint32_t elapsedMs, bool winkMode) {
  float bounce = sinf((float)elapsedMs * (3.1415926f / BEAT_MS));
  int y = cy + (int)roundf(bounce * 1.5f);

  u8g2.drawLine(cx - 8, y - 4, cx - 7, y - 9);
  u8g2.drawLine(cx - 7, y - 9, cx - 3, y - 5);
  u8g2.drawLine(cx + 8, y - 4, cx + 7, y - 9);
  u8g2.drawLine(cx + 7, y - 9, cx + 3, y - 5);

  u8g2.drawRFrame(cx - 9, y - 5, 19, 13, 4);

  bool blink = ((elapsedMs % 2100) < 160);
  if (blink) {
    u8g2.drawHLine(cx - 5, y, 3);
    u8g2.drawHLine(cx + 3, y, 3);
  } else if (winkMode && ((elapsedMs % 950) < 420)) {

    u8g2.drawBox(cx - 5, y - 1, 2, 2);
    u8g2.drawPixel(cx + 3, y);
    u8g2.drawPixel(cx + 4, y - 1);
    u8g2.drawPixel(cx + 5, y);
  } else {
    u8g2.drawBox(cx - 5, y - 1, 2, 2);
    u8g2.drawBox(cx + 3, y - 1, 2, 2);
  }

  u8g2.drawPixel(cx - 7, y + 2);
  u8g2.drawPixel(cx + 7, y + 2);

  u8g2.drawPixel(cx - 2, y + 3);
  u8g2.drawPixel(cx - 1, y + 4);
  u8g2.drawPixel(cx,     y + 3);
  u8g2.drawPixel(cx + 1, y + 4);
  u8g2.drawPixel(cx + 2, y + 3);

  if (winkMode) {
    float hp = fmodf((float)elapsedMs / 1000.0f, 1.0f);
    int hx = cx + 8 + (int)(sinf(hp * 6.283f) * 2.0f);
    int hy = y - 8 - (int)(hp * 7.0f);
    drawHeart(hx, hy, true, false);
  }
}

void drawDaisyPluck(int cx, int cy, uint32_t elapsedMs, uint32_t segElapsed) {

  u8g2.drawVLine(cx, cy + 5, 13);
  u8g2.drawLine(cx, cy + 13, cx + 4, cy + 10);
  u8g2.drawLine(cx + 4, cy + 10, cx + 2, cy + 13);

  uint32_t step = (uint32_t)(segElapsed / BEAT_MS);
  int pluckedCount = (int)(step % 6);
  float pluckProg = fmodf((float)segElapsed, BEAT_MS) / BEAT_MS;

  for (int i = 0; i < 6; i++) {
    float ang = (float)i * (6.2831853f / 6.0f) - 1.5707963f;
    int px = cx + (int)roundf(cosf(ang) * 7.0f);
    int py = cy + (int)roundf(sinf(ang) * 7.0f);

    if (i >= pluckedCount) {

      u8g2.drawDisc(px, py, 3);
    } else if (i == pluckedCount - 1) {

      int fx = px + (int)roundf(pluckProg * 8.0f + sinf(pluckProg * 8.0f) * 2.5f);
      int fy = py + (int)roundf(pluckProg * 18.0f);
      u8g2.drawDisc(fx, fy, 2);
    }
  }

  u8g2.setDrawColor(0);
  u8g2.drawDisc(cx, cy, 4);
  u8g2.setDrawColor(1);
  u8g2.drawCircle(cx, cy, 4);
  u8g2.drawPixel(cx - 1, cy - 1);
  u8g2.drawPixel(cx + 1, cy - 1);
  u8g2.drawHLine(cx - 1, cy + 1, 3);
}

void drawHeartPair(int cx, int cy, uint32_t elapsedMs, uint32_t segElapsed) {
  float squeeze;
  if (segElapsed < 950) {

    float p = (float)segElapsed / 950.0f;
    squeeze = 4.0f - sinf(p * 3.1415926f) * 0.8f;
  } else {

    float p = (float)(segElapsed - 950) / 1050.0f;
    if (p > 1.0f) p = 1.0f;
    squeeze = 4.0f + p * 6.0f;
  }

  int dx = (int)roundf(squeeze);
  int bob = (int)roundf(sinf((float)elapsedMs * (3.1415926f / BEAT_MS)) * 1.5f);

  drawHeart(cx - dx, cy + bob, true, false);
  drawHeart(cx + dx, cy - bob, false, false);

  if (segElapsed < 950) {
    drawSparkle4(cx, cy - 9, (uint8_t)(elapsedMs / 160));
  }
}

void drawFloatingHearts(uint32_t elapsedMs) {
  float t = (float)elapsedMs * 0.001f;
  for (int i = 0; i < 4; i++) {
    bool leftSide = (i % 2 == 0);
    float p = fmodf(t * (0.28f + 0.06f * i) + i * 0.31f, 1.0f);
    int baseX = leftSide ? (7 + (i == 2 ? 3 : 0)) : (119 - (i == 3 ? 3 : 0));
    int x = baseX + (int)roundf(sinf(p * 6.283f + i) * 2.0f);
    int y = 57 - (int)(p * 40.0f);
    drawHeart(x, y, leftSide, false);
  }
}

void drawSideStars(uint32_t elapsedMs) {
  uint8_t tick = (uint8_t)(elapsedMs / 180);
  drawSparkle4(8,   23, tick);
  drawSparkle4(12,  46, tick + 2);
  drawSparkle4(118, 25, tick + 1);
  drawSparkle4(115, 49, tick + 3);
  drawHeart(7, 35, false, false);
  drawHeart(120, 37, true, false);
}

void drawSidePair(uint32_t elapsedMs) {
  float s = sinf((float)elapsedMs * (3.1415926f / BEAT_MS));
  int yL = 37 + (int)roundf(s * 6.0f);
  int yR = 37 - (int)roundf(s * 6.0f);
  drawHeart(8, yL, true, false);
  drawHeart(119, yR, false, false);
  drawSparkle4(9, 20, (uint8_t)(elapsedMs / 200));
  drawSparkle4(118, 53, (uint8_t)(elapsedMs / 200 + 2));
}

void drawHeader(uint32_t elapsedMs) {

  float kick = beatPulse(elapsedMs, 4.0f);
  drawHeart(6, 7, true, false);

  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(14, 11, SONG_TITLE);

  drawSparkle4(106, 7, (uint8_t)(elapsedMs / 220));
  int hy = 8 - (int)roundf(kick * 2.0f);
  drawHeart(119, hy, true, false);

  for (int x = 0; x < 128; x += 4) {
    u8g2.drawHLine(x, 14, 2);
  }
}

void drawTypewriterInColumn(const char* fullText, int y, int colCenter, uint32_t segElapsed, uint32_t delayMs) {
  if (!fullText || fullText[0] == '\0') return;
  if (segElapsed < delayMs) return;

  size_t len = strlen(fullText);
  size_t visible = (segElapsed - delayMs) / CHAR_MS;
  if (visible > len) visible = len;

  char buf[40];
  if (visible >= sizeof(buf)) visible = sizeof(buf) - 1;
  memcpy(buf, fullText, visible);
  buf[visible] = '\0';

  int fullW = u8g2.getStrWidth(fullText);
  int x = colCenter - fullW / 2;
  if (x < 0) x = 0;
  u8g2.drawStr(x, y, buf);
}

void drawLyricsColumn(const LyricScene& sc, uint32_t segElapsed, int colCenter, int maxW) {
  pickBestFont(sc.line1, sc.line2, maxW);
  uint32_t line2Delay = (uint32_t)strlen(sc.line1) * CHAR_MS + 70;
  drawTypewriterInColumn(sc.line1, 33, colCenter, segElapsed, 0);
  drawTypewriterInColumn(sc.line2, 50, colCenter, segElapsed, line2Delay);
}

void drawCuteProgressBar(uint32_t elapsedMs) {
  u8g2.drawHLine(3, 62, 122);
  uint32_t fillW = (elapsedMs * 122) / TOTAL_DURATION_MS;
  if (fillW > 122) fillW = 122;
  if (fillW > 0) {
    u8g2.drawBox(3, 61, (uint8_t)fillW, 3);
  }
  int beadX = 3 + (int)fillW;
  if (beadX > 124) beadX = 124;
  u8g2.drawBox(beadX - 1, 60, 3, 4);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  startMs = millis();
  Serial.println("Love Me Not (cutesy 42.4s, 0:41.9 -> 1:24.3, 114 BPM) started.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    startMs = millis();
    Serial.println("BOOT pressed -> restarted at 0:00 (song 0:41.9).");
    delay(40);
  }
  lastBtn = btn;

  uint32_t elapsed = millis() - startMs;
  if (elapsed >= TOTAL_DURATION_MS) {
    startMs = millis();
    elapsed = 0;
  }

  size_t idx = 0;
  for (size_t i = 0; i < SCENE_COUNT; i++) {
    if (elapsed >= SCENES[i].startMs) {
      idx = i;
    }
  }

  const LyricScene& cur = SCENES[idx];
  uint32_t segElapsed = elapsed - cur.startMs;

  u8g2.clearBuffer();
  drawHeader(elapsed);

  u8g2.setClipWindow(0, 16, 128, 59);
  switch (cur.style) {
    case STYLE_HEARTS:
      drawFloatingHearts(elapsed);
      drawLyricsColumn(cur, segElapsed, 64, 92);
      break;
    case STYLE_STARS:
      drawSideStars(elapsed);
      drawLyricsColumn(cur, segElapsed, 64, 92);
      break;
    case STYLE_PAIR:
      drawSidePair(elapsed);
      drawLyricsColumn(cur, segElapsed, 64, 92);
      break;
    case STYLE_KAWAII:
      drawKawaiiCat(16, 37, elapsed, cur.winkFlag);
      drawLyricsColumn(cur, segElapsed, 80, 90);
      break;
    case STYLE_DAISY_HOOK:
      drawDaisyPluck(16, 37, elapsed, segElapsed);
      drawLyricsColumn(cur, segElapsed, 80, 90);
      break;
    case STYLE_TIGHT_HOOK:
      drawHeartPair(16, 37, elapsed, segElapsed);
      drawLyricsColumn(cur, segElapsed, 80, 90);
      break;
  }
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();

  drawCuteProgressBar(elapsed);
  u8g2.sendBuffer();
  delay(25);
}
