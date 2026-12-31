// Justin Bieber - Beauty and a Beat | Start at 0:00.0 (78s), press BOOT (GPIO 0) to restart

#include <math.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

constexpr float BPM = 128.0f;
constexpr float BEAT_MS = 60000.0f / BPM;
constexpr uint32_t DROP_FLASH_MS = 49300;
constexpr uint32_t TOTAL_DURATION_MS = 78000;
constexpr uint32_t CHAR_MS = 32;

enum SegType {
  SEG_INTRO_VINYL,
  SEG_INTRO_SHOCKWAVE,
  SEG_INTRO_DIAMOND3D,
  SEG_INTRO_SYNTHGRID,
  SEG_LYRIC,
  SEG_SPECTRUM,
  SEG_WAVEFORM
};

struct Segment {
  uint32_t startMs;
  SegType type;
  const char* line1;
  const char* line2;
};

const char* SONG_TITLE = "BEAUTY & A BEAT";
const Segment SEGMENTS[] = {
  { 0,     SEG_INTRO_VINYL,     "JUSTIN",                 "BIEBER" },
  { 3600,  SEG_INTRO_SHOCKWAVE, "YOUNG MONEY",            "Nicki Minaj * Justin" },
  { 7500,  SEG_INTRO_DIAMOND3D, "",                       "" },
  { 11250, SEG_INTRO_SYNTHGRID, "",                       "" },
  { 14830, SEG_LYRIC,           "Show you off",           "" },
  { 17490, SEG_LYRIC,           "Tonight I wanna",        "show you off" },
  { 20790, SEG_LYRIC,           "Aye, aye, aye",          "" },
  { 22350, SEG_LYRIC,           "What you've got",        "" },
  { 24950, SEG_LYRIC,           "A billion could've",     "never bought" },
  { 28170, SEG_LYRIC,           "Aye, aye, aye",          "" },
  { 30110, SEG_LYRIC,           "We gonna party like",    "it's 3012 tonight" },
  { 33950, SEG_LYRIC,           "I wanna show you all",   "the finer things" },
  { 37600, SEG_LYRIC,           "Forget about the world", "we young tonight" },
  { 41320, SEG_LYRIC,           "I'm coming for ya",      "I'm coming for ya" },
  { 44840, SEG_LYRIC,           "'Cause all I need",      "" },
  { 46600, SEG_LYRIC,           "is a beauty",            "and a beat" },
  { 49300, SEG_SPECTRUM,        "",                       "" },
  { 53650, SEG_LYRIC,           "Who can make",           "my life complete" },
  { 56700, SEG_SPECTRUM,        "",                       "" },
  { 59460, SEG_LYRIC,           "It's all",               "'bout you" },
  { 63000, SEG_LYRIC,           "When the music",         "makes you move" },
  { 66050, SEG_SPECTRUM,        "",                       "" },
  { 68740, SEG_LYRIC,           "Baby, do it",            "like you do" },
  { 71900, SEG_LYRIC,           "'Cause you...",          "" },
  { 73100, SEG_WAVEFORM,        "",                       "" },
};
constexpr size_t SEG_COUNT = sizeof(SEGMENTS) / sizeof(SEGMENTS[0]);

constexpr uint8_t NUM_BARS = 16;
float peakHold[NUM_BARS] = {0};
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

void pickBestFont(const char* l1, const char* l2) {
  const uint8_t* fonts[] = {
    u8g2_font_helvB12_tr,
    u8g2_font_helvB10_tr,
    u8g2_font_helvB08_tr,
    u8g2_font_5x8_tr
  };
  for (size_t i = 0; i < 4; i++) {
    u8g2.setFont(fonts[i]);
    int w1 = l1 ? u8g2.getStrWidth(l1) : 0;
    int w2 = l2 ? u8g2.getStrWidth(l2) : 0;
    if (w1 <= 124 && w2 <= 124) {
      return;
    }
  }
}

void drawSparkle(int x, int y, bool big) {
  if (big) {
    u8g2.drawPixel(x, y);
    u8g2.drawPixel(x - 1, y);
    u8g2.drawPixel(x + 1, y);
    u8g2.drawPixel(x, y - 1);
    u8g2.drawPixel(x, y + 1);
  } else {
    u8g2.drawPixel(x, y);
  }
}

void drawMusicNote(int x, int y) {

  u8g2.drawDisc(x, y + 5, 2);
  u8g2.drawVLine(x + 2, y - 4, 9);
  u8g2.drawLine(x + 2, y - 4, x + 6, y - 2);
  u8g2.drawLine(x + 2, y - 3, x + 6, y - 1);
}

void drawCornerBrackets(uint32_t elapsedMs) {
  float kick = beatPulse(elapsedMs, 4.0f);
  int corner = 5 + (int)(kick * 5.0f);
  u8g2.drawHLine(2, 18, corner);
  u8g2.drawVLine(2, 18, corner);
  u8g2.drawHLine(126 - corner, 18, corner);
  u8g2.drawVLine(125, 18, corner);
  u8g2.drawHLine(2, 56, corner);
  u8g2.drawVLine(2, 56 - corner + 1, corner);
  u8g2.drawHLine(126 - corner, 56, corner);
  u8g2.drawVLine(125, 56 - corner + 1, corner);
}

void drawHeader(uint32_t elapsedMs, bool highEnergy) {

  if (elapsedMs < 700) {
    uint16_t wipeW = (uint16_t)((elapsedMs * 128UL) / 700UL);
    if (wipeW == 0) return;
    u8g2.setClipWindow(0, 0, wipeW, 16);
  }

  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(2, 11, SONG_TITLE);

  float pulse = beatPulse(elapsedMs, 4.5f);
  for (int i = 0; i < 3; i++) {
    float wave = 0.5f + 0.5f * sinf((elapsedMs * 0.012f) + i * 1.9f);
    float level = highEnergy ? (0.35f + 0.65f * pulse * (0.6f + 0.4f * wave))
                             : (0.20f + 0.45f * pulse + 0.35f * wave);
    int h = 2 + (int)(level * 9.0f);
    if (h > 11) h = 11;
    u8g2.drawBox(112 + i * 5, 12 - h, 3, h);
  }

  u8g2.drawHLine(0, 14, 128);
  u8g2.setMaxClipWindow();
}

void drawTypewriterLine(const char* fullText, int y, uint32_t segElapsed, uint32_t delayMs) {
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
  int x = (128 - fullW) / 2;
  if (x < 0) x = 0;
  u8g2.drawStr(x, y, buf);
}

void drawProgressBar(uint32_t elapsedMs) {
  u8g2.drawFrame(2, 60, 124, 4);
  uint32_t fillW = (elapsedMs * 122) / TOTAL_DURATION_MS;
  if (fillW > 122) fillW = 122;
  if (fillW > 0) {
    u8g2.drawBox(3, 61, (uint8_t)fillW, 2);
  }
}

void drawIntroVinyl(const Segment& seg, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);

  const int cx = 30;
  const int cy = 37;
  float kick = beatPulse(elapsedMs, 4.2f);
  float theta = (float)segElapsed * 0.0085f;

  u8g2.drawCircle(cx, cy, 17);
  u8g2.drawCircle(cx, cy, 15);
  u8g2.drawCircle(cx, cy, 6);
  u8g2.drawDisc(cx, cy, 1);

  for (int side = 0; side < 2; side++) {
    float baseA = theta + side * 3.1415926f;
    for (int s = 0; s < 5; s++) {
      float a0 = baseA + s * 0.14f;
      float a1 = baseA + (s + 1) * 0.14f;
      int x0 = cx + (int)roundf(cosf(a0) * 10.0f);
      int y0 = cy + (int)roundf(sinf(a0) * 10.0f);
      int x1 = cx + (int)roundf(cosf(a1) * 10.0f);
      int y1 = cy + (int)roundf(sinf(a1) * 10.0f);
      u8g2.drawLine(x0, y0, x1, y1);

      int bx0 = cx + (int)roundf(cosf(a0 + 0.35f) * 13.0f);
      int by0 = cy + (int)roundf(sinf(a0 + 0.35f) * 13.0f);
      int bx1 = cx + (int)roundf(cosf(a1 + 0.35f) * 13.0f);
      int by1 = cy + (int)roundf(sinf(a1 + 0.35f) * 13.0f);
      u8g2.drawLine(bx0, by0, bx1, by1);
    }
  }

  int lx = cx + (int)roundf(cosf(theta) * 4.0f);
  int ly = cy + (int)roundf(sinf(theta) * 4.0f);
  u8g2.drawPixel(lx, ly);

  float armEase = easeOutCubic((float)segElapsed / 650.0f);
  int px = 51;
  int py = 20;
  float tipX = 51.0f - armEase * 10.0f;
  float tipY = 42.0f - armEase * (1.0f + kick * 1.2f);
  u8g2.drawDisc(px, py, 2);
  u8g2.drawLine(px, py, (int)roundf(tipX), (int)roundf(tipY));
  u8g2.drawBox((int)roundf(tipX) - 1, (int)roundf(tipY) - 1, 3, 3);

  float slideEase = easeOutCubic((float)segElapsed / 650.0f);
  int textX = (int)roundf(130.0f - slideEase * 70.0f);
  u8g2.setFont(u8g2_font_helvB10_tr);
  u8g2.drawStr(textX, 30, seg.line1);
  u8g2.drawStr(textX, 43, seg.line2);

  if (segElapsed >= 450) {
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(60, 55, "ft. Nicki");
  }

  uint32_t sp = segElapsed / 180;
  drawSparkle(117, 22, (sp % 4) == 0);
  drawSparkle(121, 36, (sp % 4) == 1);
  drawSparkle(114, 51, (sp % 4) == 2);
  drawSparkle(55, 51,  (sp % 4) == 3);

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void drawIntroShockwave(const Segment& seg, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);

  float kick = beatPulse(elapsedMs, 4.2f);
  int jx = (kick > 0.72f) ? (((elapsedMs / 35) & 1) ? 1 : -1) : 0;

  for (int k = 0; k < 3; k++) {
    float p = fmodf(((float)elapsedMs / BEAT_MS) + (float)k / 3.0f, 1.0f);
    int r = 6 + (int)(p * 62.0f);
    u8g2.drawCircle(64, 37, r);
  }

  u8g2.setFont(u8g2_font_helvB08_tr);
  int badgeW = u8g2.getStrWidth(seg.line1) + 14;
  int bx = (128 - badgeW) / 2 + jx;
  int by = 20;
  u8g2.setDrawColor(1);
  u8g2.drawRBox(bx, by, badgeW, 16, 3);
  u8g2.setDrawColor(0);
  u8g2.drawStr(bx + 7, by + 12, seg.line1);

  if (segElapsed >= 950) {
    u8g2.setFont(u8g2_font_6x12_tr);
    int subW = u8g2.getStrWidth(seg.line2);
    int sx = (128 - subW) / 2;
    u8g2.setDrawColor(0);
    u8g2.drawBox(sx - 3, 42, subW + 6, 13);
    u8g2.setDrawColor(1);
    drawTypewriterLine(seg.line2, 52, segElapsed, 950);
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void drawIntroDiamond3D(uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);

  const float cx = 64.0f;
  const float cy = 37.0f;
  float kick = beatPulse(elapsedMs, 4.0f);
  float t = (float)segElapsed * 0.001f;

  for (int i = 0; i < 18; i++) {
    float angle = (float)i * 2.39996f;
    float speed = 0.55f + (float)(i % 5) * 0.14f;
    float p = fmodf(t * speed + (float)i * 0.19f, 1.0f);
    float dist = 4.0f + p * 66.0f;
    int sx = (int)(cx + cosf(angle) * dist);
    int sy = (int)(cy + sinf(angle) * dist * 0.48f);
    if (p > 0.60f) {
      int tx = (int)(cx + cosf(angle) * (dist - 3.0f));
      int ty = (int)(cy + sinf(angle) * (dist - 3.0f) * 0.48f);
      u8g2.drawLine(tx, ty, sx, sy);
    } else {
      u8g2.drawPixel(sx, sy);
    }
  }

  static const float verts[6][3] = {
    {  1.0f,  0.0f,  0.0f },
    { -1.0f,  0.0f,  0.0f },
    {  0.0f,  1.0f,  0.0f },
    {  0.0f, -1.0f,  0.0f },
    {  0.0f,  0.0f,  1.0f },
    {  0.0f,  0.0f, -1.0f }
  };
  static const uint8_t edges[12][2] = {
    {0,2}, {0,3}, {0,4}, {0,5},
    {1,2}, {1,3}, {1,4}, {1,5},
    {2,4}, {2,5}, {3,4}, {3,5}
  };

  float ry = (float)elapsedMs * 0.0022f;
  float rx = 0.45f + sinf(t * 1.1f) * 0.28f;
  float cy_a = cosf(ry), sy_a = sinf(ry);
  float cx_a = cosf(rx), sx_a = sinf(rx);
  float scale = 1.0f + 0.28f * kick;
  const float zCam = 3.2f;
  const float focal = 32.0f;

  int px[6], py[6];
  for (int i = 0; i < 6; i++) {
    float x = verts[i][0] * scale;
    float y = verts[i][1] * scale;
    float z = verts[i][2] * scale;

    float x1 = x * cy_a + z * sy_a;
    float z1 = -x * sy_a + z * cy_a;

    float y2 = y * cx_a - z1 * sx_a;
    float z2 = y * sx_a + z1 * cx_a;

    float invZ = focal / (zCam + z2);
    px[i] = (int)roundf(cx + x1 * invZ);
    py[i] = (int)roundf(cy + y2 * invZ);
  }

  for (int e = 0; e < 12; e++) {
    u8g2.drawLine(px[edges[e][0]], py[edges[e][0]], px[edges[e][1]], py[edges[e][1]]);
  }

  int bobL = (int)roundf(sinf((float)elapsedMs * (3.1415926f / BEAT_MS)) * 4.0f);
  int bobR = (int)roundf(sinf((float)elapsedMs * (3.1415926f / BEAT_MS) + 3.1415926f) * 4.0f);
  drawMusicNote(12, 35 + bobL);
  drawMusicNote(110, 35 + bobR);

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void drawIntroSynthGrid(uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);

  if (elapsedMs >= 14750 && elapsedMs < 14830) {
    u8g2.drawBox(0, 16, 128, 43);
    u8g2.setMaxClipWindow();
    return;
  }

  float kick = beatPulse(elapsedMs, 4.0f);
  float t = (float)segElapsed * 0.001f;

  int sunR = 12 + (int)(kick * 3.0f);
  u8g2.setClipWindow(0, 16, 128, 34);
  u8g2.setDrawColor(1);
  u8g2.drawDisc(64, 33, sunR);
  u8g2.setDrawColor(0);
  u8g2.drawHLine(46, 26, 36);
  u8g2.drawHLine(46, 29, 36);
  u8g2.drawHLine(46, 31, 36);
  u8g2.setDrawColor(1);

  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.drawHLine(0, 33, 128);

  u8g2.setClipWindow(0, 33, 128, 59);
  for (int i = 0; i < 9; i++) {
    int bx = -20 + i * 21;
    u8g2.drawLine(64, 30, bx, 59);
  }

  float scroll = t * (0.95f + t * 0.14f);
  for (int k = 0; k < 6; k++) {
    float p = fmodf(scroll + (float)k / 6.0f, 1.0f);
    int y = 33 + (int)(powf(p, 2.2f) * 26.0f);
    u8g2.drawHLine(0, y, 128);
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void drawLyricSeg(const Segment& seg, uint32_t segElapsed) {
  pickBestFont(seg.line1, seg.line2);

  bool hasLine2 = (seg.line2 && seg.line2[0] != '\0');
  if (hasLine2) {
    uint32_t line2Delay = (uint32_t)strlen(seg.line1) * CHAR_MS + 90;
    drawTypewriterLine(seg.line1, 33, segElapsed, 0);
    drawTypewriterLine(seg.line2, 51, segElapsed, line2Delay);
  } else {
    drawTypewriterLine(seg.line1, 41, segElapsed, 0);
  }
}

void drawSpectrumSeg(uint32_t elapsedMs, uint32_t segElapsed) {
  const int baseY = 56;
  const int maxH = 36;
  float kick = beatPulse(elapsedMs, 3.8f);
  float t = (float)elapsedMs * 0.001f;

  if (elapsedMs >= DROP_FLASH_MS && elapsedMs < DROP_FLASH_MS + 90) {
    u8g2.drawBox(0, 16, 128, 42);
    return;
  }

  for (uint8_t i = 0; i < NUM_BARS; i++) {
    float distCenter = fabsf((float)i - 7.5f) / 7.5f;
    float shape = 1.0f - 0.45f * distCenter;
    float osc = 0.55f + 0.45f * sinf(t * (9.5f + (i % 4) * 2.1f) + i * 0.85f);
    float energy = shape * (0.28f + 0.72f * kick) * (0.55f + 0.45f * osc);
    float barH = 3.0f + energy * (float)(maxH - 3);
    if (barH > (float)maxH) barH = (float)maxH;

    if (segElapsed < 35) {
      peakHold[i] = barH;
    } else if (barH >= peakHold[i]) {
      peakHold[i] = barH;
    } else {
      peakHold[i] -= 0.9f;
      if (peakHold[i] < 2.0f) peakHold[i] = 2.0f;
    }

    int x = i * 8 + 1;
    int h = (int)barH;
    int y = baseY - h;
    u8g2.drawBox(x, y, 6, h);

    int capY = baseY - (int)peakHold[i] - 2;
    if (capY < 16) capY = 16;
    u8g2.drawBox(x, capY, 6, 1);
  }
}

void drawWaveformSeg(uint32_t elapsedMs, uint32_t segElapsed) {
  const int midY = 37;
  float kick = beatPulse(elapsedMs, 4.0f);
  float t = (float)segElapsed * 0.001f;

  drawCornerBrackets(elapsedMs);

  for (int x = 6; x < 122; x += 2) {
    float norm = (float)(x - 6) / 116.0f;
    float window = sinf(norm * 3.1415926f);
    float wave1 = sinf(norm * 18.0f - t * 18.0f);
    float wave2 = sinf(norm * 9.0f + t * 11.0f);
    float mag = fabsf(0.62f * wave1 + 0.38f * wave2);
    int amp = 1 + (int)(window * (3.0f + 16.0f * (0.35f + 0.65f * kick)) * mag);
    if (amp > 19) amp = 19;
    u8g2.drawVLine(x, midY - amp, amp * 2 + 1);
  }
}

void resetSequence() {
  startMs = millis();
  for (uint8_t i = 0; i < NUM_BARS; i++) {
    peakHold[i] = 0.0f;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  resetSequence();
  Serial.println("Beauty and a Beat (4-act intro + 0:00.0 -> 1:18.0) started.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    resetSequence();
    Serial.println("BOOT pressed -> restarted at 0:00.0.");
    delay(40);
  }
  lastBtn = btn;

  uint32_t elapsed = millis() - startMs;
  if (elapsed >= TOTAL_DURATION_MS) {
    resetSequence();
    elapsed = 0;
  }

  size_t idx = 0;
  for (size_t i = 0; i < SEG_COUNT; i++) {
    if (elapsed >= SEGMENTS[i].startMs) {
      idx = i;
    }
  }

  const Segment& cur = SEGMENTS[idx];
  uint32_t segElapsed = elapsed - cur.startMs;

  u8g2.clearBuffer();
  bool highEnergy = (cur.type == SEG_INTRO_DIAMOND3D ||
                     cur.type == SEG_INTRO_SYNTHGRID ||
                     cur.type == SEG_SPECTRUM ||
                     cur.type == SEG_WAVEFORM);
  drawHeader(elapsed, highEnergy);

  switch (cur.type) {
    case SEG_INTRO_VINYL:
      drawIntroVinyl(cur, elapsed, segElapsed);
      break;
    case SEG_INTRO_SHOCKWAVE:
      drawIntroShockwave(cur, elapsed, segElapsed);
      break;
    case SEG_INTRO_DIAMOND3D:
      drawIntroDiamond3D(elapsed, segElapsed);
      break;
    case SEG_INTRO_SYNTHGRID:
      drawIntroSynthGrid(elapsed, segElapsed);
      break;
    case SEG_LYRIC:
      drawLyricSeg(cur, segElapsed);
      break;
    case SEG_SPECTRUM:
      drawSpectrumSeg(elapsed, segElapsed);
      break;
    case SEG_WAVEFORM:
      drawWaveformSeg(elapsed, segElapsed);
      break;
  }

  drawProgressBar(elapsed);
  u8g2.sendBuffer();
  delay(25);
}
