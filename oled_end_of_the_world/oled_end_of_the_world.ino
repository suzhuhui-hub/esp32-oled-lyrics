// Skeeter Davis - The End of the World | Start at 1:28.7 on "Why" (59.8s), press BOOT (GPIO 0) to restart

#include <math.h>
#include <string.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

constexpr float BPM = 70.5f;
constexpr float BEAT_MS = 60000.0f / BPM;
constexpr uint32_t TOTAL_DURATION_MS = 59800;
constexpr uint32_t CHAR_MS = 30;
constexpr uint32_t BOOT_DEBOUNCE_MS = 45;

enum SceneStyle {
  SCENE_APOCALYPSE,
  SCENE_BROKEN_HEART,
  SCENE_CRYING_EYES,
  SCENE_STARS_GLOW,
  SCENE_GLITCH_STORM,
  SCENE_ECLIPSE_FINALE,
  SCENE_OUTRO
};

struct LyricScene {
  uint32_t startMs;
  SceneStyle style;
  const char* line1;
  const char* line2;
};

struct LineLayout {
  char buf[40];
  int x;
  int y;
  int visW;
  bool hasChars;
};

const char* SONG_TITLE = "END OF THE WORLD";

const LyricScene SCENES[] = {
  { 0,     SCENE_BROKEN_HEART,   "Why does my heart",    "go on beating?"         },
  { 6650,  SCENE_CRYING_EYES,    "Why do these eyes",    "of mine cry?"           },
  { 13950, SCENE_APOCALYPSE,     "Don't they know it's", "the end of the world?"  },
  { 20740, SCENE_STARS_GLOW,     "It ended when you",    "said goodbye"           },
  { 28400, SCENE_BROKEN_HEART,   "Why does my heart",    "go on beating? (Mmhmm)" },
  { 34960, SCENE_CRYING_EYES,    "Why do these eyes",    "of mine cry? (Mmhmm)"   },
  { 41810, SCENE_GLITCH_STORM,   "Don't they know it's", "the end of the world?"  },
  { 48780, SCENE_ECLIPSE_FINALE, "It ended when you",    "said goodbye"           },
  { 54000, SCENE_OUTRO,          "Skeeter Davis (1962)", "WHAT SONG NEXT?"        }
};
constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);

uint32_t rngState = 0x1962E07FUL;

static inline uint32_t nextRand() {
  uint32_t x = rngState;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rngState = x;
  return x;
}

static inline float randRange(float a, float b) {
  return a + (float)(nextRand() & 0xFFFF) / 65535.0f * (b - a);
}

enum ParticleKind : uint8_t {
  PT_METEOR = 0,
  PT_EMBER  = 1,
  PT_SPRAY  = 2,
  PT_SPARK  = 3,
  PT_TEAR   = 4
};

struct Particle {
  float x, y;
  float vx, vy;
  float life;
  float maxLife;
  uint8_t kind;
  bool active;
};

constexpr int MAX_PARTICLES = 56;
Particle particles[MAX_PARTICLES];

uint32_t startMs = 0;
uint32_t lastFrameMs = 0;
size_t lastSceneIdx = 99;
float spawnAccum = 0.0f;

void clearParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    particles[i].active = false;
  }
  spawnAccum = 0.0f;
}

void spawnParticle(float x, float y, float vx, float vy, float life, uint8_t kind) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (!particles[i].active) {
      particles[i].x = x;
      particles[i].y = y;
      particles[i].vx = vx;
      particles[i].vy = vy;
      particles[i].life = life;
      particles[i].maxLife = life;
      particles[i].kind = kind;
      particles[i].active = true;
      return;
    }
  }
}

void updateAndDrawParticles(float dt, float gravityY, uint32_t elapsedMs) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    Particle& p = particles[i];
    if (!p.active) continue;

    p.life -= dt;
    if (p.life <= 0.0f) {
      p.active = false;
      continue;
    }

    float prevX = p.x;
    float prevY = p.y;
    p.vy += gravityY * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;

    if (p.x < -8.0f || p.x > 135.0f || p.y < 14.0f || p.y > 60.0f) {
      p.active = false;
      continue;
    }

    int px = (int)roundf(p.x);
    int py = (int)roundf(p.y);
    float frac = p.life / p.maxLife;

    if (p.kind == PT_METEOR) {
      int tx = (int)roundf(p.x - p.vx * 0.055f);
      int ty = (int)roundf(p.y - p.vy * 0.055f);
      u8g2.drawLine(tx, ty, px, py);
      if (frac > 0.35f) {
        u8g2.drawPixel(px + 1, py);
      }
    } else if (p.kind == PT_EMBER) {
      if (((elapsedMs / 75 + i) & 1) == 0 || frac > 0.5f) {
        u8g2.drawPixel(px, py);
        if (frac > 0.65f) u8g2.drawPixel(px, py - 1);
      }
    } else if (p.kind == PT_SPRAY) {
      u8g2.drawPixel(px, py);
      if (frac > 0.6f) {
        u8g2.drawPixel((int)roundf(prevX), (int)roundf(prevY));
      }
    } else if (p.kind == PT_SPARK) {
      if (((elapsedMs / 65 + i) % 3) != 0) {
        u8g2.drawPixel(px, py);
      }
    } else if (p.kind == PT_TEAR) {
      u8g2.drawVLine(px, py - 2, 3);
      u8g2.drawPixel(px - 1, py);
      u8g2.drawPixel(px + 1, py);
    }
  }
}

float beatPulse(uint32_t elapsedMs, float sharpness) {
  float beatPos = fmodf((float)elapsedMs, BEAT_MS) / BEAT_MS;
  return expf(-beatPos * sharpness);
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

void drawMusicNote(int x, int y) {
  u8g2.drawDisc(x, y + 3, 2);
  u8g2.drawVLine(x + 2, y - 4, 7);
  u8g2.drawLine(x + 2, y - 4, x + 5, y - 2);
  u8g2.drawLine(x + 2, y - 3, x + 5, y - 1);
}

void drawBirdV(int cx, int cy, float flapPhase, int span) {
  float wingY = sinf(flapPhase) * 3.2f;
  int wy = cy + (int)roundf(wingY);
  int midY = cy + (int)roundf(wingY * 0.45f);
  u8g2.drawLine(cx - span, wy, cx - span / 2, midY);
  u8g2.drawLine(cx - span / 2, midY, cx, cy);
  u8g2.drawLine(cx, cy, cx + span / 2, midY);
  u8g2.drawLine(cx + span / 2, midY, cx + span, wy);
  u8g2.drawPixel(cx, cy + 1);
}

void drawYellowHeader(uint32_t elapsedMs, SceneStyle style, uint32_t segElapsed) {

  u8g2.setClipWindow(0, 0, 128, 16);
  u8g2.setDrawColor(1);

  if (style == SCENE_OUTRO) {

    if (segElapsed >= 5150) {
      u8g2.setMaxClipWindow();
      return;
    }
    u8g2.setFont(u8g2_font_6x12_tr);
    const char* endTitle = "* THE END *";
    int ew = u8g2.getStrWidth(endTitle);
    u8g2.drawStr((128 - ew) / 2, 11, endTitle);
    drawStar4(10, 7, (uint8_t)(elapsedMs / 170));
    drawStar4(117, 7, (uint8_t)(elapsedMs / 170 + 2));
    for (int x = 0; x < 128; x += 4) {
      u8g2.drawHLine(x, 14, 2);
    }
    u8g2.setMaxClipWindow();
    return;
  }

  float pulse = beatPulse(elapsedMs, 4.2f);

  if (style == SCENE_ECLIPSE_FINALE) {

    u8g2.drawCircle(6, 7, 4);
    float prog = (float)segElapsed / 5200.0f;
    if (prog > 1.0f) prog = 1.0f;
    int moonX = 11 - (int)roundf(prog * 5.0f);
    u8g2.setDrawColor(0);
    u8g2.drawDisc(moonX, 7, 3);
    u8g2.setDrawColor(1);
    u8g2.drawCircle(6, 7, 4);
  } else if (style == SCENE_BROKEN_HEART) {

    u8g2.drawHLine(3, 4, 2); u8g2.drawHLine(7, 4, 2);
    u8g2.drawHLine(2, 5, 8);
    u8g2.drawHLine(2, 6, 8);
    u8g2.drawHLine(3, 7, 6);
    u8g2.drawHLine(4, 8, 4);
    u8g2.drawHLine(5, 9, 2);
    if (segElapsed >= 2400) {
      u8g2.setDrawColor(0);
      u8g2.drawPixel(6, 5); u8g2.drawPixel(5, 6); u8g2.drawPixel(6, 7); u8g2.drawPixel(5, 8);
      u8g2.setDrawColor(1);
    }
  } else if (style == SCENE_CRYING_EYES) {

    u8g2.drawPixel(6, 3);
    u8g2.drawHLine(5, 4, 3);
    u8g2.drawHLine(4, 5, 5);
    u8g2.drawHLine(4, 6, 5);
    u8g2.drawHLine(3, 7, 7);
    u8g2.drawHLine(4, 8, 5);
    u8g2.drawHLine(5, 9, 3);
    u8g2.setDrawColor(0);
    u8g2.drawPixel(5, 6);
    u8g2.setDrawColor(1);
  } else {

    int r = (pulse > 0.55f) ? 3 : 2;
    u8g2.drawDisc(6, 7, r);
    for (int i = 0; i < 4; i++) {
      float a = (float)i * 1.5707963f + (float)elapsedMs * 0.002f;
      u8g2.drawPixel(6 + (int)roundf(cosf(a) * 5.0f), 7 + (int)roundf(sinf(a) * 5.0f));
    }
  }

  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(16, 11, SONG_TITLE);

  uint8_t starPhase = (uint8_t)(elapsedMs / 170);
  if (pulse > 0.65f) starPhase = 2;
  drawStar4(120, 7, starPhase);

  if (style == SCENE_APOCALYPSE || style == SCENE_GLITCH_STORM) {
    int shift = (int)((elapsedMs / 110) % 6);
    for (int x = 0; x < 128; x += 6) {
      int segW = (pulse > 0.5f) ? 4 : 3;
      u8g2.drawHLine((x + shift) % 128, 14, segW);
    }
  } else {
    u8g2.drawHLine(0, 14, 128);
  }

  u8g2.setMaxClipWindow();
}

void drawProgressBar(uint32_t elapsedMs) {
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
  u8g2.drawFrame(2, 60, 124, 4);
  uint32_t fillW = (elapsedMs * 122UL) / TOTAL_DURATION_MS;
  if (fillW > 122) fillW = 122;
  if (fillW > 0) {
    u8g2.drawBox(3, 61, (uint8_t)fillW, 2);
  }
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

void prepareTypewriterLine(const char* fullText, int y, int colCenter, uint32_t segElapsed, uint32_t delayMs, LineLayout& out) {
  out.buf[0] = '\0';
  out.x = colCenter;
  out.y = y;
  out.visW = 0;
  out.hasChars = false;

  if (!fullText || fullText[0] == '\0') return;
  if (segElapsed < delayMs) return;

  size_t len = strlen(fullText);
  size_t visible = (segElapsed - delayMs) / CHAR_MS;
  if (visible == 0) visible = 1;
  if (visible > len) visible = len;
  if (visible >= sizeof(out.buf)) visible = sizeof(out.buf) - 1;

  memcpy(out.buf, fullText, visible);
  out.buf[visible] = '\0';

  int fullW = u8g2.getStrWidth(fullText);
  int x = colCenter - fullW / 2;
  if (x < 2) x = 2;

  out.x = x;
  out.visW = u8g2.getStrWidth(out.buf);
  out.hasChars = true;
}

void drawMaskedLyrics(const LyricScene& sc, uint32_t segElapsed, uint32_t elapsedMs, bool glitchActive, float glitchIntensity, bool flashInverted) {
  constexpr int colCenter = 64;
  constexpr int maxW = 120;
  constexpr int y1 = 32;
  constexpr int y2 = 51;

  pickBestFont(sc.line1, sc.line2, maxW);
  int asc = u8g2.getAscent();
  int desc = -u8g2.getDescent();
  if (asc < 6) asc = 8;
  if (desc < 2) desc = 2;

  uint32_t line2Delay = (uint32_t)strlen(sc.line1) * CHAR_MS + 90;
  LineLayout l1, l2;
  prepareTypewriterLine(sc.line1, y1, colCenter, segElapsed, 0, l1);
  prepareTypewriterLine(sc.line2, y2, colCenter, segElapsed, line2Delay, l2);

  if (flashInverted) {

    u8g2.setDrawColor(0);
    if (l1.hasChars) u8g2.drawStr(l1.x, l1.y, l1.buf);
    if (l2.hasChars) u8g2.drawStr(l2.x, l2.y, l2.buf);
    u8g2.setDrawColor(1);
    return;
  }

  if (!glitchActive) {

    u8g2.setDrawColor(0);
    if (l1.hasChars) {
      u8g2.drawRBox(l1.x - 2, l1.y - asc - 1, l1.visW + 4, asc + desc + 2, 2);
    }
    if (l2.hasChars) {
      u8g2.drawRBox(l2.x - 2, l2.y - asc - 1, l2.visW + 4, asc + desc + 2, 2);
    }

    u8g2.setDrawColor(1);
    if (l1.hasChars) u8g2.drawStr(l1.x, l1.y, l1.buf);
    if (l2.hasChars) u8g2.drawStr(l2.x, l2.y, l2.buf);
    return;
  }

  static const int strips[4][2] = { {18, 28}, {28, 38}, {38, 48}, {48, 58} };
  int maxOff = 2 + (int)roundf(glitchIntensity * 7.0f);
  if (maxOff > 9) maxOff = 9;

  for (int s = 0; s < 4; s++) {
    uint32_t h = (elapsedMs / 45 + (uint32_t)s * 17UL) * 2654435761UL;
    int off = (int)(h % (uint32_t)(maxOff * 2 + 1)) - maxOff;

    u8g2.setClipWindow(0, strips[s][0], 128, strips[s][1]);

    u8g2.setDrawColor(0);
    if (l1.hasChars) {
      u8g2.drawBox(l1.x + off - 2, l1.y - asc - 1, l1.visW + 4, asc + desc + 2);
    }
    if (l2.hasChars) {
      u8g2.drawBox(l2.x + off - 2, l2.y - asc - 1, l2.visW + 4, asc + desc + 2);
    }

    u8g2.setDrawColor(1);
    if (l1.hasChars) u8g2.drawStr(l1.x + off, l1.y, l1.buf);
    if (l2.hasChars) u8g2.drawStr(l2.x + off, l2.y, l2.buf);
  }

  u8g2.setClipWindow(0, 16, 128, 59);
  int barY = 20 + (int)((elapsedMs / 37) % 36);
  int barX = 8 + (int)((elapsedMs / 19) % 72);
  u8g2.drawHLine(barX, barY, 26);
}

void drawSceneApocalypse(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 3.8f);
  bool surge = (segElapsed >= 2500);

  for (int k = 0; k < 2; k++) {
    float p = fmodf(((float)elapsedMs / BEAT_MS) * 0.5f + (float)k * 0.5f, 1.0f);
    int r = 6 + (int)(p * 54.0f);
    u8g2.drawCircle(64, 52, r);
  }

  float rate = surge ? 26.0f : 14.0f;
  spawnAccum += dt * rate;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    float mx = randRange(10.0f, 132.0f);
    float my = randRange(16.0f, 21.0f);
    float spd = randRange(52.0f, 88.0f);
    spawnParticle(mx, my, -spd * 0.65f, spd * 0.72f, randRange(0.45f, 0.85f), PT_METEOR);
  }
  updateAndDrawParticles(dt, 14.0f, elapsedMs);

  int crackShift = (segElapsed >= 3500) ? (int)(pulse * 2.0f) : 0;
  static const uint8_t ridgeY[17] = { 54, 51, 53, 49, 55, 50, 52, 56, 51, 49, 54, 50, 53, 55, 50, 52, 54 };
  for (int i = 0; i < 16; i++) {
    int x0 = i * 8;
    int x1 = (i + 1) * 8;
    int y0 = ridgeY[i] + ((i & 1) ? crackShift : -crackShift);
    int y1 = ridgeY[i + 1] + (((i + 1) & 1) ? crackShift : -crackShift);
    if (y0 > 58) y0 = 58;
    if (y1 > 58) y1 = 58;
    u8g2.drawLine(x0, y0, x1, y1);
    if (i % 3 == 1 && surge) {

      u8g2.drawLine(x0 + 3, y0, x0 + 5, y0 - 4);
    }
  }

  float intensity = surge ? fminf(1.0f, (float)(segElapsed - 2500) / 2200.0f) : 0.0f;
  drawMaskedLyrics(sc, segElapsed, elapsedMs, surge, intensity, false);
}

void drawBigPixelHeart(int cx, int cy, float scale, int splitOffset, bool showInnerPulse) {

  int rx = (int)roundf(15.0f * scale);
  int ry = (int)roundf(13.0f * scale);
  for (int dy = -ry; dy <= ry + 2; dy++) {
    float ny = -(float)dy / (10.5f * scale);
    for (int dx = -rx; dx <= rx; dx++) {

      if (splitOffset > 0 && abs(dx) < splitOffset) continue;
      float nx = (float)dx / (11.5f * scale);
      float a = nx * nx + ny * ny - 1.0f;
      float f = a * a * a - nx * nx * ny * ny * ny;
      bool outerWall = (f <= 0.0f && f > -0.16f);
      bool innerEcho = showInnerPulse && (f <= -0.34f && f > -0.44f);
      if (outerWall || innerEcho) {
        int shift = (dx < 0) ? -splitOffset : splitOffset;
        int px = cx + dx + shift;
        int py = cy + dy;
        if (py >= 16 && py < 59 && px >= 0 && px < 128) {
          u8g2.drawPixel(px, py);
        }
      }
    }
  }
}

void drawSceneBrokenHeart(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 4.5f);
  float subPulse = beatPulse(elapsedMs + (uint32_t)(BEAT_MS * 0.25f), 6.5f) * 0.45f;
  float beatScale = 1.0f + 0.16f * fmaxf(pulse, subPulse);

  bool cracked = (segElapsed >= 2400);
  int split = 0;
  if (cracked) {
    float crackProg = fminf(1.0f, (float)(segElapsed - 2400) / 1400.0f);
    split = (segElapsed >= 3500) ? (1 + (int)roundf(crackProg * 2.0f)) : 1;
  }

  float emberRate = cracked ? 16.0f : 9.0f;
  spawnAccum += dt * emberRate;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    float ex = cracked ? randRange(44.0f, 84.0f) : randRange(8.0f, 120.0f);
    float ey = cracked ? randRange(24.0f, 38.0f) : 17.0f;
    spawnParticle(ex, ey, randRange(-8.0f, 8.0f), randRange(12.0f, 26.0f), randRange(1.0f, 1.8f), PT_EMBER);
  }
  updateAndDrawParticles(dt, 4.0f, elapsedMs);

  if (pulse > 0.35f) {
    int ringR = 14 + (int)((1.0f - pulse) * 26.0f);
    u8g2.drawCircle(64, 37, ringR);
  }

  drawBigPixelHeart(64, 38, beatScale, split, pulse > 0.45f);

  if (cracked) {
    static const int bolt[7][2] = {
      {64, 21}, {61, 26}, {66, 31}, {62, 37}, {67, 43}, {63, 49}, {65, 55}
    };
    for (int i = 0; i < 6; i++) {
      u8g2.drawLine(bolt[i][0], bolt[i][1], bolt[i + 1][0], bolt[i + 1][1]);
    }
    if ((elapsedMs / 90) & 1) {
      drawStar4(64, 37, (uint8_t)(elapsedMs / 80));
    }
  }

  drawMaskedLyrics(sc, segElapsed, elapsedMs, false, 0.0f, false);
}

void drawPixelEye(int cx, int cy, bool blinking, float pulse) {
  if (blinking) {

    u8g2.drawLine(cx - 10, cy, cx - 4, cy + 2);
    u8g2.drawHLine(cx - 4, cy + 2, 9);
    u8g2.drawLine(cx + 4, cy + 2, cx + 10, cy);

    u8g2.drawPixel(cx - 6, cy + 3);
    u8g2.drawPixel(cx,     cy + 4);
    u8g2.drawPixel(cx + 6, cy + 3);
    return;
  }

  u8g2.drawLine(cx - 10, cy, cx - 5, cy - 4);
  u8g2.drawHLine(cx - 5, cy - 4, 11);
  u8g2.drawLine(cx + 5, cy - 4, cx + 10, cy);

  u8g2.drawLine(cx - 10, cy, cx - 5, cy + 4);
  u8g2.drawHLine(cx - 5, cy + 4, 11);
  u8g2.drawLine(cx + 5, cy + 4, cx + 10, cy);

  u8g2.drawPixel(cx - 8, cy - 3);
  u8g2.drawPixel(cx + 8, cy - 3);

  int pr = (pulse > 0.65f) ? 3 : 2;
  u8g2.drawDisc(cx, cy, pr);
  u8g2.setDrawColor(0);
  u8g2.drawPixel(cx - 1, cy - 1);
  u8g2.setDrawColor(1);
}

void drawSceneCryingEyes(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float t = (float)segElapsed * 0.001f;
  float pulse = beatPulse(elapsedMs, 4.0f);

  drawStar4(64, 21, (uint8_t)(elapsedMs / 190));
  drawStar4(46, 20, (uint8_t)(elapsedMs / 230 + 1));
  drawStar4(82, 20, (uint8_t)(elapsedMs / 230 + 3));

  const int leftEyeX = 24;
  const int rightEyeX = 104;
  const int eyeY = 26;
  bool blinking = ((elapsedMs % 2700) < 160);
  drawPixelEye(leftEyeX, eyeY, blinking, pulse);
  drawPixelEye(rightEyeX, eyeY, blinking, pulse);

  spawnAccum += dt * 5.8f;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    bool isLeft = (nextRand() & 1) == 0;
    float baseEx = isLeft ? (float)leftEyeX : (float)rightEyeX;
    float offset = (isLeft ? 4.0f : -4.0f) + randRange(-1.5f, 1.5f);
    spawnParticle(baseEx + offset, (float)(eyeY + 5), randRange(-2.0f, 2.0f), randRange(16.0f, 24.0f), 1.5f, PT_TEAR);
  }
  updateAndDrawParticles(dt, 20.0f, elapsedMs);

  for (int r = 0; r < 2; r++) {
    float rp = fmodf(t * 0.78f + (float)r * 0.5f, 1.0f);
    int rw = 3 + (int)(rp * 13.0f);
    int rh = 1 + (int)(rp * 2.5f);
    u8g2.drawEllipse(leftEyeX, 56, rw, rh);
    u8g2.drawEllipse(rightEyeX, 56, rw, rh);
  }

  drawMaskedLyrics(sc, segElapsed, elapsedMs, false, 0.0f, false);
}

void drawSceneStarsGlow(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float t = (float)segElapsed * 0.001f;
  float pulse = beatPulse(elapsedMs, 4.0f);

  static const int constPts[8][2] = {
    {10, 22}, {24, 30}, {14, 48}, {30, 52},
    {116, 21}, {102, 29}, {118, 46}, {98, 53}
  };
  for (int i = 0; i < 8; i++) {
    drawStar4(constPts[i][0], constPts[i][1], (uint8_t)(elapsedMs / 170 + i));
  }

  u8g2.drawLine(10, 22, 24, 30);
  u8g2.drawLine(24, 30, 14, 48);
  u8g2.drawLine(14, 48, 30, 52);
  u8g2.drawLine(116, 21, 102, 29);
  u8g2.drawLine(102, 29, 118, 46);
  u8g2.drawLine(118, 46, 98, 53);

  float starRate = (segElapsed >= 3500) ? 14.0f : 7.5f;
  spawnAccum += dt * starRate;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    float sx = randRange(25.0f, 126.0f);
    float sy = randRange(16.0f, 24.0f);
    float spd = randRange(58.0f, 95.0f);
    spawnParticle(sx, sy, -spd * 0.85f, spd * 0.55f, randRange(0.35f, 0.75f), PT_METEOR);
  }
  updateAndDrawParticles(dt, 0.0f, elapsedMs);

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

  const float cx = 64.0f;
  const float cy = 37.0f;
  float ry = (float)elapsedMs * 0.0020f;
  float rx = 0.45f + sinf(t * 1.15f) * 0.35f;
  float cy_a = cosf(ry), sy_a = sinf(ry);
  float cx_a = cosf(rx), sx_a = sinf(rx);
  float scale = 1.0f + 0.24f * pulse;
  const float zCam = 3.2f;
  const float focal = 29.0f;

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

  for (int i = 0; i < 6; i++) {
    u8g2.drawBox(px[i] - 1, py[i] - 1, 2, 2);
  }

  drawMaskedLyrics(sc, segElapsed, elapsedMs, false, 0.0f, false);
}

void drawSceneGlitchStorm(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  if (segElapsed < 70) {
    u8g2.drawBox(0, 16, 128, 43);
    drawMaskedLyrics(sc, segElapsed, elapsedMs, false, 0.0f, true);
    return;
  }

  float t = (float)segElapsed * 0.001f;
  float pulse = beatPulse(elapsedMs, 3.6f);

  spawnAccum += dt * 30.0f;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    float mx = randRange(12.0f, 134.0f);
    float my = randRange(16.0f, 20.0f);
    float spd = randRange(60.0f, 98.0f);
    spawnParticle(mx, my, -spd * 0.7f, spd * 0.72f, randRange(0.35f, 0.72f), PT_METEOR);
  }

  if (((elapsedMs / 40) & 1) == 0) {
    float wx = randRange(8.0f, 120.0f);
    spawnParticle(wx, 52.0f, randRange(-14.0f, 14.0f), randRange(-26.0f, -12.0f), randRange(0.35f, 0.65f), PT_SPRAY);
  }
  updateAndDrawParticles(dt, 42.0f, elapsedMs);

  for (int layer = 0; layer < 2; layer++) {
    int prevX = 0;
    int prevY = 53;
    for (int x = 0; x <= 127; x += 3) {
      float fx = (float)x;
      float w1 = sinf(fx * 0.11f - t * (3.8f + layer * 1.4f)) * (2.6f + pulse * 1.4f);
      float w2 = cosf(fx * 0.23f + t * 5.2f + (float)layer * 1.7f) * 1.4f;
      int wy = (layer == 0 ? 52 : 55) + (int)roundf(w1 + w2);
      if (wy < 46) wy = 46;
      if (wy > 58) wy = 58;
      if (x > 0) {
        u8g2.drawLine(prevX, prevY, x, wy);
      }
      prevX = x;
      prevY = wy;
    }
  }

  bool glitchOn = (segElapsed >= 1600);
  float intensity = glitchOn ? fminf(1.0f, (float)(segElapsed - 1600) / 2600.0f) : 0.0f;
  drawMaskedLyrics(sc, segElapsed, elapsedMs, glitchOn, intensity, false);
}

void drawSceneEclipseFinale(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float t = (float)segElapsed * 0.001f;
  float pulse = beatPulse(elapsedMs, 4.5f);

  const int ex = 64;
  const int ey = 37;
  const int sunR = 13;
  float eclipseProg = fminf(1.0f, (float)segElapsed / 4200.0f);
  int moonX = ex + 14 - (int)roundf(eclipseProg * 14.0f);

  int numRays = 16;
  for (int i = 0; i < numRays; i++) {
    float ang = (float)i * (6.2831853f / (float)numRays) + t * 0.25f;
    float rayLen = 4.0f + ((i & 1) ? 4.0f : 1.5f) + pulse * 3.0f;
    int x0 = ex + (int)roundf(cosf(ang) * (float)(sunR + 1));
    int y0 = ey + (int)roundf(sinf(ang) * (float)(sunR + 1));
    int x1 = ex + (int)roundf(cosf(ang) * ((float)sunR + rayLen));
    int y1 = ey + (int)roundf(sinf(ang) * ((float)sunR + rayLen));
    u8g2.drawLine(x0, y0, x1, y1);
  }

  u8g2.drawDisc(ex, ey, sunR);
  u8g2.setDrawColor(0);
  u8g2.drawDisc(moonX, ey, sunR - 1);
  u8g2.setDrawColor(1);
  u8g2.drawCircle(ex, ey, sunR);

  if (eclipseProg > 0.78f) {
    drawStar4(ex - sunR + 1, ey - 3, (uint8_t)(elapsedMs / 110));
  }

  spawnAccum += dt * 4.5f;
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    float tx = (nextRand() & 1) ? randRange(12.0f, 38.0f) : randRange(90.0f, 116.0f);
    spawnParticle(tx, 18.0f, 0.0f, randRange(18.0f, 26.0f), 1.4f, PT_TEAR);
  }
  updateAndDrawParticles(dt, 18.0f, elapsedMs);

  for (int r = 0; r < 2; r++) {
    float rp = fmodf(t * 0.65f + (float)r * 0.5f, 1.0f);
    int rx = (r == 0) ? 24 : 104;
    int rw = 3 + (int)(rp * 14.0f);
    int rh = 1 + (int)(rp * 3.0f);
    u8g2.drawEllipse(rx, 56, rw, rh);
  }

  drawMaskedLyrics(sc, segElapsed, elapsedMs, false, 0.0f, false);
}

void drawOutroEndCard(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {

  drawStar4(4, 22, (uint8_t)(elapsedMs / 180));
  drawStar4(123, 21, (uint8_t)(elapsedMs / 180 + 2));
  drawStar4(3, 55, (uint8_t)(elapsedMs / 210 + 1));
  drawStar4(124, 54, (uint8_t)(elapsedMs / 210 + 3));

  float openP = (float)(segElapsed - 2100) / 450.0f;
  if (openP < 0.0f) openP = 0.0f;
  if (openP > 1.0f) openP = 1.0f;
  float ease = 1.0f - (1.0f - openP) * (1.0f - openP) * (1.0f - openP);

  int fw = 8 + (int)roundf(ease * 108.0f);
  int fh = 3 + (int)roundf(ease * 34.0f);
  int fx = 64 - fw / 2;
  int fy = 37 - fh / 2;
  u8g2.drawRFrame(fx, fy, fw, fh, 3);

  if (segElapsed >= 2350) {

    u8g2.setFont(u8g2_font_6x12_tr);
    if (u8g2.getStrWidth(sc.line1) > 108) {
      u8g2.setFont(u8g2_font_5x8_tr);
    }
    size_t len1 = strlen(sc.line1);
    size_t vis1 = (segElapsed - 2350) / 22;
    if (vis1 > len1) vis1 = len1;
    char buf1[40];
    memcpy(buf1, sc.line1, vis1);
    buf1[vis1] = '\0';
    int x1 = 64 - u8g2.getStrWidth(sc.line1) / 2;
    u8g2.drawStr(x1, 32, buf1);

    u8g2.drawHLine(24, 37, 80);
    u8g2.drawPixel(64, 36);
    u8g2.drawPixel(64, 38);
  }

  if (segElapsed >= 2850) {

    u8g2.setFont(u8g2_font_helvB08_tr);
    size_t len2 = strlen(sc.line2);
    size_t vis2 = (segElapsed - 2850) / 24;
    if (vis2 > len2) vis2 = len2;
    char buf2[40];
    memcpy(buf2, sc.line2, vis2);
    buf2[vis2] = '\0';
    int fullW2 = u8g2.getStrWidth(sc.line2);
    int x2 = 64 - fullW2 / 2;
    u8g2.drawStr(x2, 50, buf2);

    if (vis2 >= len2) {
      drawStar4(x2 - 6, 46, (uint8_t)(elapsedMs / 150));
      drawStar4(x2 + fullW2 + 5, 46, (uint8_t)(elapsedMs / 150 + 2));
    }
  }
}

void drawSceneOutro(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  if (segElapsed < 2100) {

    if (segElapsed < 900) {
      float p = (float)segElapsed / 900.0f;
      float ease = p * p;
      int r = 13 - (int)roundf(ease * 12.0f);
      if (r < 1) r = 1;
      u8g2.drawCircle(64, 37, r);
      if (r > 3) {
        u8g2.setDrawColor(0);
        u8g2.drawDisc(64, 37, r - 2);
        u8g2.setDrawColor(1);
      }

      for (int i = 0; i < 8; i++) {
        float ang = (float)i * 0.785398f + p * 1.4f;
        int x0 = 64 + (int)roundf(cosf(ang) * (float)(r + 1));
        int y0 = 37 + (int)roundf(sinf(ang) * (float)(r + 1));
        u8g2.drawPixel(x0, y0);
      }
    }

    if (segElapsed >= 750 && segElapsed < 1050) {
      spawnAccum += dt * 110.0f;
      while (spawnAccum >= 1.0f) {
        spawnAccum -= 1.0f;
        float ang = randRange(0.0f, 6.2831853f);
        float spd = randRange(18.0f, 52.0f);
        spawnParticle(64.0f, 37.0f, cosf(ang) * spd, sinf(ang) * spd * 0.55f, randRange(1.0f, 1.8f), PT_SPARK);
      }
    }
    updateAndDrawParticles(dt, 0.0f, elapsedMs);

    if (segElapsed >= 800 && segElapsed < 1900) {
      float sp = (float)(segElapsed - 800) / 1100.0f;
      int hx = 118 - (int)roundf(sp * 102.0f);
      int hy = 18 + (int)roundf(sp * 17.0f);
      int tx = hx + 16;
      int ty = hy - 3;
      u8g2.drawLine(tx, ty, hx, hy);
      drawStar4(hx, hy, (uint8_t)(elapsedMs / 80));
    }
  } else if (segElapsed < 4600) {

    updateAndDrawParticles(dt, 0.0f, elapsedMs);
    drawOutroEndCard(sc, elapsedMs, segElapsed);
  } else if (segElapsed < 5150) {

    drawOutroEndCard(sc, elapsedMs, segElapsed);
    float p = (float)(segElapsed - 4600) / 550.0f;
    int shutterH = (int)roundf(p * 21.0f);
    u8g2.setDrawColor(0);
    if (shutterH > 0) {
      u8g2.drawBox(0, 16, 128, shutterH);
      u8g2.drawBox(0, 59 - shutterH, 128, shutterH);
    }
    u8g2.setDrawColor(1);
    u8g2.drawHLine(0, 37, 128);
  } else if (segElapsed < 5550) {

    float p = (float)(segElapsed - 5150) / 400.0f;
    int halfW = (int)roundf((1.0f - p) * 64.0f);
    if (halfW < 1) halfW = 1;
    u8g2.drawHLine(64 - halfW, 37, halfW * 2);
  } else if (segElapsed < 5670) {

    drawStar4(64, 37, 1);
  } else if (segElapsed < 5750) {
    u8g2.drawPixel(64, 37);
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void resetSequence() {
  startMs = millis();
  lastFrameMs = startMs;
  lastSceneIdx = 99;
  rngState = 0x1962E07FUL;
  clearParticles();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  resetSequence();
  Serial.println("End of the World (59.8s finale + outro, 1:28.7 -> 2:28.5) started.");
  Serial.println("SYNC CUE: Press Play at ~1:27 and tap BOOT (GPIO 0) on \"Why\" at 1:28.7.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    resetSequence();
    Serial.println("BOOT pressed -> restarted at 0:00.0 (song 1:28.7 on \"Why\").");
    delay(BOOT_DEBOUNCE_MS);
    lastFrameMs = millis();
  }
  lastBtn = btn;

  uint32_t nowMs = millis();

  float dt = (float)(nowMs - lastFrameMs) * 0.001f;
  lastFrameMs = nowMs;
  if (dt < 0.001f) dt = 0.001f;
  if (dt > 0.06f)  dt = 0.06f;

  uint32_t elapsed = nowMs - startMs;
  if (elapsed >= TOTAL_DURATION_MS) {
    resetSequence();
    elapsed = 0;
  }

  size_t sceneIdx = 0;
  for (size_t i = 0; i < SCENE_COUNT; i++) {
    if (elapsed >= SCENES[i].startMs) {
      sceneIdx = i;
    }
  }

  if (sceneIdx != lastSceneIdx) {
    clearParticles();
    lastSceneIdx = sceneIdx;
  }

  const LyricScene& cur = SCENES[sceneIdx];
  uint32_t segElapsed = elapsed - cur.startMs;

  u8g2.clearBuffer();
  drawYellowHeader(elapsed, cur.style, segElapsed);

  switch (cur.style) {
    case SCENE_APOCALYPSE:
      drawSceneApocalypse(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_BROKEN_HEART:
      drawSceneBrokenHeart(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_CRYING_EYES:
      drawSceneCryingEyes(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_STARS_GLOW:
      drawSceneStarsGlow(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_GLITCH_STORM:
      drawSceneGlitchStorm(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_ECLIPSE_FINALE:
      drawSceneEclipseFinale(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_OUTRO:
      drawSceneOutro(cur, elapsed, segElapsed, dt);
      break;
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
  if (!(cur.style == SCENE_OUTRO && segElapsed >= 5150)) {
    drawProgressBar(elapsed);
  }
  u8g2.sendBuffer();
  delay(15);
}
