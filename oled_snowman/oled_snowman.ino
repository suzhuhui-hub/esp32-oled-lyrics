// Sia - Snowman | Start on "Don't cry, Snowman" (68.8s), press BOOT (GPIO 0) to restart

#include <math.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

constexpr float BPM = 105.0f;
constexpr float BEAT_MS = 60000.0f / BPM;
constexpr uint32_t TOTAL_DURATION_MS = 68800;
constexpr uint32_t CHAR_MS = 28;

enum SceneStyle {
  SCENE_INTRO,
  SCENE_SNOWMAN_CRY,
  SCENE_SNOWMAN_WAVE,
  SCENE_SNOWMAN_LOVE,
  SCENE_SUN_HIDE,
  SCENE_XMAS_TREE
};

struct LyricScene {
  uint32_t startMs;
  SceneStyle style;
  const char* line1;
  const char* line2;
};

const char* SONG_TITLE = "SNOWMAN - SIA";
const LyricScene SCENES[] = {
  { 0,     SCENE_SNOWMAN_CRY,  "Don't cry, Snowman",   "not in front of me" },
  { 4380,  SCENE_SNOWMAN_CRY,  "Who'll catch your",    "tears if you can't" },
  { 6890,  SCENE_SNOWMAN_CRY,  "catch me, darlin'?",   "" },
  { 9220,  SCENE_SNOWMAN_CRY,  "If you can't catch",   "me, darlin'?" },
  { 13660, SCENE_SNOWMAN_CRY,  "Don't cry, Snowman",   "don't leave this way" },
  { 17950, SCENE_SNOWMAN_CRY,  "A puddle of water",    "can't hold me close" },
  { 22890, SCENE_SNOWMAN_LOVE, "Can't hold me",        "close, baby" },
  { 28000, SCENE_SNOWMAN_WAVE, "I want you to know",   "I'm never leavin'" },
  { 31440, SCENE_SNOWMAN_WAVE, "'Cause I'm Mrs. Snow", "till death freezin'" },
  { 34900, SCENE_SNOWMAN_LOVE, "You are my home,",     "for all seasons" },
  { 38310, SCENE_SNOWMAN_WAVE, "So come on,",          "let's go" },
  { 41810, SCENE_SUN_HIDE,     "Let's go below zero",  "& hide from the sun" },
  { 45280, SCENE_SNOWMAN_LOVE, "I'll love you forever","we'll have some fun" },
  { 48650, SCENE_XMAS_TREE,    "Hit the North Pole",   "& live happily" },
  { 52140, SCENE_XMAS_TREE,    "No tears now, it's",   "Christmas, baby" },
  { 55570, SCENE_SNOWMAN_LOVE, "My Snowman",           "and me" },
  { 62350, SCENE_SNOWMAN_LOVE, "My Snowman",           "and me, baby" },
};
constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);

uint32_t startMs = 0;

float beatPulse(uint32_t elapsedMs, float sharpness) {
  float beatPos = fmodf((float)elapsedMs, BEAT_MS) / BEAT_MS;
  return expf(-beatPos * sharpness);
}

float easeOutCubic(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  float inv = 1.0f - t;
  return 1.0f - inv * inv * inv;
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

void drawSnowflakeSmall(int cx, int cy, bool diag) {
  u8g2.drawPixel(cx, cy);
  if (!diag) {
    u8g2.drawHLine(cx - 2, cy, 5);
    u8g2.drawVLine(cx, cy - 2, 5);
  } else {
    u8g2.drawPixel(cx - 2, cy - 2); u8g2.drawPixel(cx + 2, cy - 2);
    u8g2.drawPixel(cx - 1, cy - 1); u8g2.drawPixel(cx + 1, cy - 1);
    u8g2.drawPixel(cx - 1, cy + 1); u8g2.drawPixel(cx + 1, cy + 1);
    u8g2.drawPixel(cx - 2, cy + 2); u8g2.drawPixel(cx + 2, cy + 2);
  }
}

void drawStar4(int x, int y, uint8_t phase) {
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

void drawHeartSmall(int cx, int cy) {
  u8g2.drawHLine(cx - 2, cy - 2, 2);
  u8g2.drawHLine(cx + 1, cy - 2, 2);
  u8g2.drawHLine(cx - 3, cy - 1, 7);
  u8g2.drawHLine(cx - 3, cy,     7);
  u8g2.drawHLine(cx - 2, cy + 1, 5);
  u8g2.drawHLine(cx - 1, cy + 2, 3);
  u8g2.drawPixel(cx, cy + 3);
}

void drawSnowfall(uint32_t elapsedMs, bool fullWidth) {
  float t = (float)elapsedMs * 0.001f;
  int count = fullWidth ? 16 : 8;
  for (int i = 0; i < count; i++) {
    float speed = 0.24f + (float)(i % 4) * 0.07f;
    float p = fmodf(t * speed + (float)i * 0.23f, 1.0f);
    int baseX = fullWidth ? ((i * 19 + 7) % 124) + 2
                          : (i < 4 ? (3 + (i * 9) % 28) : (112 + (i * 5) % 13));
    int x = baseX + (int)roundf(sinf(t * 1.4f + (float)i * 1.7f) * 2.0f);
    int y = 16 + (int)(p * 42.0f);
    if (i % 5 == 0) {
      u8g2.drawPixel(x, y);
      u8g2.drawPixel(x + 1, y);
    } else {
      u8g2.drawPixel(x, y);
    }
  }
}

void drawCuteSnowman(int cx, uint32_t elapsedMs, uint8_t mood) {

  u8g2.drawHLine(cx - 12, 56, 25);

  u8g2.drawDisc(cx, 48, 7);
  u8g2.drawDisc(cx, 37, 5);

  u8g2.setDrawColor(0);
  u8g2.drawPixel(cx, 45);
  u8g2.drawPixel(cx, 49);
  u8g2.setDrawColor(1);

  int wave = 0;
  if (mood == 1) {
    wave = (int)roundf(sinf((float)elapsedMs * (3.1415926f / BEAT_MS)) * 5.0f);
  }
  u8g2.drawLine(cx - 5, 36, cx - 12, 34 - wave);
  u8g2.drawLine(cx + 5, 36, cx + 12, 34 + wave);

  u8g2.drawDisc(cx, 27, 4);

  u8g2.drawHLine(cx - 4, 31, 9);
  u8g2.drawVLine(cx + 4, 32, 4);

  u8g2.drawHLine(cx - 6, 22, 13);
  u8g2.drawBox(cx - 4, 17, 9, 5);
  u8g2.setDrawColor(0);
  u8g2.drawHLine(cx - 4, 21, 9);
  u8g2.setDrawColor(1);

  u8g2.setDrawColor(0);
  u8g2.drawPixel(cx - 2, 26);
  u8g2.drawPixel(cx + 2, 26);
  if (mood == 0) {
    u8g2.drawPixel(cx, 29);
  } else {
    u8g2.drawHLine(cx - 1, 29, 3);
  }
  u8g2.setDrawColor(1);

  u8g2.drawHLine(cx, 27, 3);

  if (mood == 0) {

    float tp = fmodf((float)elapsedMs / 900.0f, 1.0f);
    int ty = 29 + (int)(tp * 9.0f);
    u8g2.drawPixel(cx - 5, ty);
    u8g2.drawPixel(cx - 5, ty + 1);
  } else if (mood == 2) {

    float hp = fmodf((float)elapsedMs / 1200.0f, 1.0f);
    int hx = cx + 11 + (int)roundf(sinf(hp * 6.283f) * 2.0f);
    int hy = 31 - (int)(hp * 10.0f);
    drawHeartSmall(hx, hy);
  }
}

void drawSnowmanIntro(uint32_t elapsedMs) {
  drawSnowfall(elapsedMs, true);

  const int cx = 28;
  u8g2.drawHLine(cx - 14, 56, 29);

  if (elapsedMs >= 0) {
    float p = easeOutCubic((float)elapsedMs / 750.0f);
    int y = (int)roundf(16.0f + p * 32.0f);
    u8g2.drawDisc(cx, y, 7);
  }

  if (elapsedMs >= 800) {
    float p = easeOutCubic((float)(elapsedMs - 800) / 700.0f);
    int y = (int)roundf(14.0f + p * 23.0f);
    u8g2.drawDisc(cx, y, 5);
  }

  if (elapsedMs >= 1550) {
    float p = easeOutCubic((float)(elapsedMs - 1550) / 650.0f);
    int y = (int)roundf(12.0f + p * 15.0f);
    u8g2.drawDisc(cx, y, 4);
  }

  if (elapsedMs >= 2250) {
    float p = easeOutCubic((float)(elapsedMs - 2250) / 650.0f);
    int hatY = (int)roundf(6.0f + p * 11.0f);
    u8g2.drawHLine(cx - 6, hatY + 5, 13);
    u8g2.drawBox(cx - 4, hatY, 9, 5);
    u8g2.setDrawColor(0);
    u8g2.drawHLine(cx - 4, hatY + 4, 9);
    u8g2.setDrawColor(1);
  }

  if (elapsedMs >= 3000) {
    drawCuteSnowman(cx, elapsedMs, 1);
  }

  float slide = easeOutCubic((float)elapsedMs / 900.0f);
  int tx = (int)roundf(130.0f - slide * 74.0f);
  u8g2.setFont(u8g2_font_helvB10_tr);
  u8g2.drawStr(tx, 34, "SNOWMAN");
  if (elapsedMs >= 650) {
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(tx + 12, 48, "by Sia");
  }
}

void drawSunHide(int cx, uint32_t elapsedMs, uint32_t segElapsed) {
  const int sy = 31;
  float t = (float)elapsedMs * 0.002f;

  u8g2.drawDisc(cx, sy, 6);
  for (int i = 0; i < 8; i++) {
    float ang = t + (float)i * (6.2831853f / 8.0f);
    int x0 = cx + (int)roundf(cosf(ang) * 8.0f);
    int y0 = sy + (int)roundf(sinf(ang) * 8.0f);
    int x1 = cx + (int)roundf(cosf(ang) * 10.0f);
    int y1 = sy + (int)roundf(sinf(ang) * 10.0f);
    u8g2.drawLine(x0, y0, x1, y1);
  }

  float slide = easeOutCubic((float)segElapsed / 1800.0f);
  int cloudX = (int)roundf(cx + 18.0f - slide * 17.0f);
  int cloudY = 40;
  u8g2.setDrawColor(0);
  u8g2.drawDisc(cloudX - 5, cloudY + 2, 5);
  u8g2.drawDisc(cloudX + 5, cloudY + 2, 5);
  u8g2.drawDisc(cloudX,     cloudY - 1, 6);
  u8g2.setDrawColor(1);
  u8g2.drawDisc(cloudX - 5, cloudY + 2, 4);
  u8g2.drawDisc(cloudX + 5, cloudY + 2, 4);
  u8g2.drawDisc(cloudX,     cloudY - 1, 5);
  u8g2.drawBox(cloudX - 6, cloudY + 2, 13, 4);
}

void drawXmasTree(int cx, uint32_t elapsedMs) {

  u8g2.drawHLine(cx - 12, 56, 25);
  u8g2.drawBox(cx - 2, 51, 5, 5);

  u8g2.drawTriangle(cx - 11, 51, cx + 11, 51, cx, 39);
  u8g2.drawTriangle(cx - 9,  42, cx + 9,  42, cx, 31);
  u8g2.drawTriangle(cx - 7,  33, cx + 7,  33, cx, 23);

  drawStar4(cx, 20, (uint8_t)(elapsedMs / 190));

  bool phase = ((elapsedMs / 360) & 1);
  u8g2.setDrawColor(0);
  if (phase) {
    u8g2.drawBox(cx - 4, 46, 2, 2);
    u8g2.drawBox(cx + 3, 38, 2, 2);
    u8g2.drawBox(cx - 1, 29, 2, 2);
  } else {
    u8g2.drawBox(cx + 3, 46, 2, 2);
    u8g2.drawBox(cx - 3, 38, 2, 2);
    u8g2.drawBox(cx + 1, 32, 2, 2);
  }
  u8g2.setDrawColor(1);
}

void drawHeader(uint32_t elapsedMs) {

  bool spin = ((elapsedMs / 450) & 1);
  drawSnowflakeSmall(6, 7, spin);

  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(14, 11, SONG_TITLE);

  drawStar4(107, 7, (uint8_t)(elapsedMs / 240));
  int bob = (int)roundf(sinf((float)elapsedMs * (3.1415926f / BEAT_MS)) * 1.5f);
  drawSnowflakeSmall(119, 7 + bob, !spin);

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

void drawLyricsRight(const LyricScene& sc, uint32_t segElapsed) {
  const int colCenter = 80;
  const int maxW = 90;
  pickBestFont(sc.line1, sc.line2, maxW);

  bool hasLine2 = (sc.line2 && sc.line2[0] != '\0');
  if (hasLine2) {
    uint32_t line2Delay = (uint32_t)strlen(sc.line1) * CHAR_MS + 70;
    drawTypewriterInColumn(sc.line1, 33, colCenter, segElapsed, 0);
    drawTypewriterInColumn(sc.line2, 50, colCenter, segElapsed, line2Delay);
  } else {
    drawTypewriterInColumn(sc.line1, 41, colCenter, segElapsed, 0);
  }
}

void drawSnowProgressBar(uint32_t elapsedMs) {
  u8g2.drawHLine(3, 62, 122);
  uint32_t fillW = (elapsedMs * 122) / TOTAL_DURATION_MS;
  if (fillW > 122) fillW = 122;
  if (fillW > 0) {
    u8g2.drawBox(3, 61, (uint8_t)fillW, 2);
  }
  int ballX = 3 + (int)fillW;
  if (ballX > 124) ballX = 124;
  u8g2.drawDisc(ballX, 62, 2);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  startMs = millis();
  Serial.println("Snowman - Sia (starts on 'Don't cry, Snowman', 68.8s, 105 BPM) started.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    startMs = millis();
    Serial.println("BOOT pressed -> restarted at 0:00.0.");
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
    case SCENE_INTRO:
      drawSnowmanIntro(elapsed);
      break;
    case SCENE_SNOWMAN_CRY:
      drawSnowfall(elapsed, false);
      drawCuteSnowman(16, elapsed, 0);
      drawLyricsRight(cur, segElapsed);
      break;
    case SCENE_SNOWMAN_WAVE:
      drawSnowfall(elapsed, false);
      drawCuteSnowman(16, elapsed, 1);
      drawLyricsRight(cur, segElapsed);
      break;
    case SCENE_SNOWMAN_LOVE:
      drawSnowfall(elapsed, false);
      drawCuteSnowman(16, elapsed, 2);
      drawLyricsRight(cur, segElapsed);
      break;
    case SCENE_SUN_HIDE:
      drawSnowfall(elapsed, false);
      drawSunHide(16, elapsed, segElapsed);
      drawLyricsRight(cur, segElapsed);
      break;
    case SCENE_XMAS_TREE:
      drawSnowfall(elapsed, false);
      drawXmasTree(16, elapsed);
      drawLyricsRight(cur, segElapsed);
      break;
  }
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();

  drawSnowProgressBar(elapsed);
  u8g2.sendBuffer();
  delay(25);
}
