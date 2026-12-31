// Arctic Monkeys - Do I Wanna Know? | Start at 1:13.9 (52.5s), press BOOT (GPIO 0) to restart

#include <math.h>
#include <string.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

constexpr float BPM = 85.0f;
constexpr float BEAT_MS = 60000.0f / BPM;
constexpr uint32_t TOTAL_DURATION_MS = 52500;
constexpr uint32_t CHAR_MS = 26;
constexpr uint32_t BOOT_DEBOUNCE_MS = 45;

enum SceneStyle {
  SCENE_LIPS_MORPH,
  SCENE_LISSAJOUS_RING,
  SCENE_TACHOMETER_CHASE,
  SCENE_TESLA_ARCS,
  SCENE_ROTARY_DIAL,
  SCENE_HYPERCUBE_4D,
  SCENE_HELIX_OUTRO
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

const char* SONG_TITLE = "DO I WANNA KNOW?";

const LyricScene SCENES[] = {
  { 0,     SCENE_LIPS_MORPH,       "(Do I wanna know?)",      ""                       },
  { 2780,  SCENE_LIPS_MORPH,       "If this feelin'",         "flows both ways?"       },
  { 5550,  SCENE_LISSAJOUS_RING,   "(Sad to see you go)",     ""                       },
  { 8390,  SCENE_LISSAJOUS_RING,   "Was sorta hopin'",        "that you'd stay"        },
  { 11130, SCENE_TACHOMETER_CHASE, "(Baby, we both know)",    ""                       },
  { 14080, SCENE_TACHOMETER_CHASE, "Nights were mainly",      "made for sayin' things" },
  { 18510, SCENE_TACHOMETER_CHASE, "That you can't say",      "tomorrow day"           },
  { 21760, SCENE_TESLA_ARCS,       "Crawlin' back",           "to you"                 },
  { 24750, SCENE_ROTARY_DIAL,      "Ever thought of callin'", "when you've had a few?" },
  { 30560, SCENE_ROTARY_DIAL,      "'Cause I always do",      ""                       },
  { 33620, SCENE_HYPERCUBE_4D,     "Maybe I'm too",           ""                       },
  { 36150, SCENE_HYPERCUBE_4D,     "Busy being yours to",     "fall for somebody new"  },
  { 41930, SCENE_HYPERCUBE_4D,     "Now I've thought",        "it through"             },
  { 44520, SCENE_TESLA_ARCS,       "Crawlin' back",           "to you"                 },
  { 47540, SCENE_HELIX_OUTRO,      "ARCTIC MONKEYS",          "WHAT SONG NEXT?"        }
};
constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);

uint32_t rngState = 0x2013A3A3UL;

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

struct Particle {
  float x, y;
  float vx, vy;
  float life;
  float maxLife;
  bool active;
};

constexpr int MAX_PARTICLES = 40;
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

void spawnParticle(float x, float y, float vx, float vy, float life) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (!particles[i].active) {
      particles[i].x = x;
      particles[i].y = y;
      particles[i].vx = vx;
      particles[i].vy = vy;
      particles[i].life = life;
      particles[i].maxLife = life;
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

    p.vy += gravityY * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;

    if (p.x < 0.0f || p.x > 127.0f || p.y < 16.0f || p.y > 58.0f) {
      p.active = false;
      continue;
    }

    float frac = p.life / p.maxLife;
    int px = (int)roundf(p.x);
    int py = (int)roundf(p.y);
    if (frac > 0.45f || ((elapsedMs / 60 + i) & 1) == 0) {
      u8g2.drawPixel(px, py);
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

void drawDiamond(int cx, int cy, int rx, int ry) {
  u8g2.drawLine(cx, cy - ry, cx + rx, cy);
  u8g2.drawLine(cx + rx, cy, cx, cy + ry);
  u8g2.drawLine(cx, cy + ry, cx - rx, cy);
  u8g2.drawLine(cx - rx, cy, cx, cy - ry);
}

void drawAMWave(int midY, float ampScale, float freq, float phase, bool mirrorFill) {
  int prevX = 0;
  int prevY = midY;
  for (int x = 0; x <= 127; x += 2) {
    float nx = (float)x / 127.0f;
    float dx = nx - 0.5f;
    float env = expf(-(dx * dx) / 0.055f);
    float yOff = sinf(nx * freq - phase) * env * ampScale;
    int y = midY + (int)roundf(yOff);
    if (y < 17) y = 17;
    if (y > 57) y = 57;
    if (x > 0) {
      u8g2.drawLine(prevX, prevY, x, y);
      if (mirrorFill) {
        int y2 = midY - (int)roundf(yOff);
        if (y2 < 17) y2 = 17;
        if (y2 > 57) y2 = 57;
        u8g2.drawLine(prevX, midY + (midY - prevY), x, y2);
      }
    }
    prevX = x;
    prevY = y;
  }
}

void drawYellowHeader(uint32_t elapsedMs, SceneStyle style, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 0, 128, 16);
  u8g2.setDrawColor(1);

  if (style == SCENE_HELIX_OUTRO) {

    if (segElapsed >= 4200) {
      u8g2.setMaxClipWindow();
      return;
    }
    u8g2.setFont(u8g2_font_6x12_tr);
    const char* title = "* ARCTIC MONKEYS *";
    int tw = u8g2.getStrWidth(title);
    u8g2.drawStr((128 - tw) / 2, 11, title);
    for (int x = 0; x < 128; x += 4) {
      u8g2.drawHLine(x, 14, 2);
    }
    u8g2.setMaxClipWindow();
    return;
  }

  float pulse = beatPulse(elapsedMs, 4.0f);
  float t = (float)elapsedMs * 0.008f;

  int px = 2, py = 7;
  for (int i = 0; i <= 10; i++) {
    float n = (float)i / 10.0f;
    float env = sinf(n * 3.1415926f);
    int y = 7 + (int)roundf(sinf(n * 11.0f - t) * env * (2.5f + pulse * 1.5f));
    if (i > 0) u8g2.drawLine(px, py, 2 + i, y);
    px = 2 + i;
    py = y;
  }

  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.drawStr(16, 11, SONG_TITLE);

  int dr = (pulse > 0.55f) ? 4 : 2;
  drawDiamond(120, 7, dr, dr);
  if (pulse > 0.72f) {
    u8g2.drawPixel(120, 7);
  }

  if (style == SCENE_TESLA_ARCS) {
    for (int x = 0; x < 128; x += 4) {
      int dy = (((x / 4) + (elapsedMs / 80)) & 1) ? 0 : -1;
      u8g2.drawHLine(x, 14 + dy, 3);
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

void drawMaskedLyrics(const LyricScene& sc, uint32_t segElapsed, bool flashInverted, int jitterX) {
  constexpr int colCenter = 64;
  constexpr int maxW = 120;
  bool hasLine2 = (sc.line2 && sc.line2[0] != '\0');
  int y1 = hasLine2 ? 32 : 41;
  int y2 = 50;

  pickBestFont(sc.line1, sc.line2, maxW);
  int asc = u8g2.getAscent();
  int desc = -u8g2.getDescent();
  if (asc < 6) asc = 8;
  if (desc < 2) desc = 2;

  uint32_t line2Delay = (uint32_t)strlen(sc.line1) * CHAR_MS + 70;
  LineLayout l1, l2;
  prepareTypewriterLine(sc.line1, y1, colCenter, segElapsed, 0, l1);
  prepareTypewriterLine(sc.line2, y2, colCenter, segElapsed, line2Delay, l2);

  if (flashInverted) {
    u8g2.setDrawColor(0);
    if (l1.hasChars) u8g2.drawStr(l1.x + jitterX, l1.y, l1.buf);
    if (l2.hasChars) u8g2.drawStr(l2.x + jitterX, l2.y, l2.buf);
    u8g2.setDrawColor(1);
    return;
  }

  u8g2.setDrawColor(0);
  if (l1.hasChars) u8g2.drawRBox(l1.x + jitterX - 2, l1.y - asc - 1, l1.visW + 4, asc + desc + 2, 2);
  if (l2.hasChars) u8g2.drawRBox(l2.x + jitterX - 2, l2.y - asc - 1, l2.visW + 4, asc + desc + 2, 2);

  u8g2.setDrawColor(1);
  if (l1.hasChars) u8g2.drawStr(l1.x + jitterX, l1.y, l1.buf);
  if (l2.hasChars) u8g2.drawStr(l2.x + jitterX, l2.y, l2.buf);
}

void drawSceneLipsMorph(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 3.8f);
  float t = (float)elapsedMs * 0.004f;
  float openAmt = 2.0f + pulse * 6.5f + sinf(t * 0.9f) * 1.5f;

  for (int x = 0; x < 24; x += 2) {
    float n = (float)x / 24.0f;
    int waveY = 37 + (int)roundf(sinf(n * 8.0f - t * 2.2f) * (3.0f + pulse * 3.0f));
    u8g2.drawPixel(x, waveY);
    u8g2.drawPixel(127 - x, waveY);
  }

  int prevUx = 22, prevUy = 37;
  int prevLx = 22, prevLy = 37;
  int prevMx = 22, prevMy = 37;
  for (int i = 0; i <= 42; i++) {
    float u = (float)i / 42.0f;
    float theta = u * 3.1415926f;
    int x = 22 + i * 2;
    float env = sinf(theta);

    float bowDip = cosf(u * 3.1415926f * 3.0f) * -1.8f * env;
    int uy = 37 - (int)roundf(env * (7.5f + openAmt * 0.85f) + bowDip);
    int ly = 37 + (int)roundf(env * (8.5f + openAmt * 0.95f));

    int my = 37 + (int)roundf(sinf(theta * 2.0f + t * 0.6f) * 1.0f * env);

    if (i > 0) {
      u8g2.drawLine(prevUx, prevUy, x, uy);
      u8g2.drawLine(prevLx, prevLy, x, ly);
      if (pulse > 0.25f) {
        u8g2.drawLine(prevMx, prevMy, x, my + (int)(openAmt * 0.25f * env));
        u8g2.drawLine(prevMx, prevMy, x, my - (int)(openAmt * 0.25f * env));
      }
    }
    prevUx = x; prevUy = uy;
    prevLx = x; prevLy = ly;
    prevMx = x; prevMy = my;
  }

  drawMaskedLyrics(sc, segElapsed, false, 0);
}

void drawSceneLissajousRing(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 4.0f);
  float t = (float)elapsedMs * 0.0018f;

  float k = 4.0f + sinf(t * 0.45f) * 1.0f;

  const float cx = 64.0f;
  const float cy = 37.0f;
  int prevX = 0, prevY = 0;
  for (int i = 0; i <= 72; i++) {
    float a = (float)i * (6.2831853f / 72.0f);
    float r = 13.0f + (5.5f + pulse * 3.5f) * sinf(k * a + t * 1.6f);
    int x = (int)roundf(cx + cosf(a) * r * 2.15f);
    int y = (int)roundf(cy + sinf(a) * r * 0.92f);
    if (i > 0) u8g2.drawLine(prevX, prevY, x, y);
    prevX = x;
    prevY = y;
  }

  for (int d = 0; d < 4; d++) {
    float oa = t * 1.4f + (float)d * 1.5707963f;
    int dx = (int)roundf(cx + cosf(oa) * 44.0f);
    int dy = (int)roundf(cy + sinf(oa) * 18.0f);
    u8g2.drawDisc(dx, dy, 1);
  }

  drawMaskedLyrics(sc, segElapsed, false, 0);
}

void drawRevGauge(int cx, int cy, int r, float level, float pulse, bool rightSide) {

  int prevX = 0, prevY = 0;
  for (int i = 0; i <= 14; i++) {
    float a = 3.1415926f + (float)i * (3.1415926f / 14.0f);
    int x = cx + (int)roundf(cosf(a) * (float)r);
    int y = cy + (int)roundf(sinf(a) * (float)r);
    if (i > 0) u8g2.drawLine(prevX, prevY, x, y);
    if ((i % 2) == 0) {
      int tx = cx + (int)roundf(cosf(a) * (float)(r - 3));
      int ty = cy + (int)roundf(sinf(a) * (float)(r - 3));
      u8g2.drawLine(tx, ty, x, y);
    }
    prevX = x;
    prevY = y;
  }

  u8g2.drawHLine(cx - r, cy, r * 2 + 1);
  u8g2.drawDisc(cx, cy, 2);

  float clamped = level;
  if (clamped < 0.08f) clamped = 0.08f;
  if (clamped > 0.96f) clamped = 0.96f;
  float ang = rightSide ? (6.2831853f - clamped * 3.1415926f)
                        : (3.1415926f + clamped * 3.1415926f);
  int nx = cx + (int)roundf(cosf(ang) * (float)(r - 2));
  int ny = cy + (int)roundf(sinf(ang) * (float)(r - 2));
  u8g2.drawLine(cx, cy, nx, ny);
  if (pulse > 0.7f) {
    u8g2.drawPixel(nx, ny - 1);
  }
}

void drawSceneTachometerChase(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 3.6f);
  float t = (float)segElapsed * 0.001f;

  for (int i = 0; i < 8; i++) {
    int y = 18 + (i * 5) % 38;
    int spd = 75 + (i % 4) * 28;
    int len = 7 + (i % 3) * 5;
    int x = 128 - (int)((elapsedMs / 16UL * (uint32_t)(spd / 12) + (uint32_t)(i * 37)) % 148UL);
    u8g2.drawHLine(x, y, len);
  }

  float revL = 0.35f + pulse * 0.55f + sinf(t * 2.1f) * 0.08f;
  float revR = 0.30f + pulse * 0.58f + cosf(t * 2.6f) * 0.08f;
  drawRevGauge(20, 48, 15, revL, pulse, false);
  drawRevGauge(108, 48, 15, revR, pulse, true);

  drawMaskedLyrics(sc, segElapsed, false, 0);
}

void drawLightningBolt(int x0, int y0, int x1, int y1, uint32_t seed, int amp) {
  int prevX = x0;
  int prevY = y0;
  const int segs = 10;
  for (int i = 1; i <= segs; i++) {
    float frac = (float)i / (float)segs;
    int nx = x0 + (int)roundf((float)(x1 - x0) * frac);
    int ny = y0 + (int)roundf((float)(y1 - y0) * frac);
    if (i < segs) {
      uint32_t h = (seed + (uint32_t)i * 73856093UL) * 2654435761UL;
      int disp = (int)(h % (uint32_t)(amp * 2 + 1)) - amp;
      ny += disp;
      if (ny < 17) ny = 17;
      if (ny > 57) ny = 57;

      if ((h & 0x7) == 0) {
        int bx = nx + ((h & 0x8) ? 7 : -7);
        int by = ny + ((h & 0x10) ? 7 : -7);
        u8g2.drawLine(nx, ny, bx, by);
      }
    }
    u8g2.drawLine(prevX, prevY, nx, ny);
    prevX = nx;
    prevY = ny;
  }
}

void drawSceneTeslaArcs(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  if (segElapsed < 65) {
    u8g2.drawBox(0, 16, 128, 43);
    drawMaskedLyrics(sc, segElapsed, true, 0);
    return;
  }

  float pulse = beatPulse(elapsedMs, 3.2f);
  uint32_t boltSeed = (elapsedMs / 55UL) * 9781UL;

  u8g2.drawBox(0, 29, 3, 16);
  u8g2.drawBox(125, 29, 3, 16);

  int amp = 6 + (int)(pulse * 5.0f);
  drawLightningBolt(3, 33, 124, 33, boltSeed, amp);
  drawLightningBolt(3, 41, 124, 41, boltSeed ^ 0x55AAUL, amp);

  spawnAccum += dt * (14.0f + pulse * 26.0f);
  while (spawnAccum >= 1.0f) {
    spawnAccum -= 1.0f;
    spawnParticle(randRange(18.0f, 110.0f), randRange(26.0f, 48.0f),
                  randRange(-44.0f, 44.0f), randRange(-38.0f, -10.0f),
                  randRange(0.28f, 0.6f));
  }
  updateAndDrawParticles(dt, 45.0f, elapsedMs);

  int jx = (pulse > 0.78f) ? (((elapsedMs / 35) & 1) ? 1 : -1) : 0;
  drawMaskedLyrics(sc, segElapsed, false, jx);
}

void drawSceneRotaryDial(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 3.8f);

  const int dx = 20, dy = 37;
  u8g2.drawCircle(dx, dy, 14);
  u8g2.drawCircle(dx, dy, 5);

  float cycle = fmodf((float)segElapsed / 2200.0f, 1.0f);
  float rotAng = (cycle < 0.65f) ? (cycle / 0.65f) * 2.1f : (1.0f - (cycle - 0.65f) / 0.35f) * 2.1f;
  for (int i = 0; i < 7; i++) {
    float a = rotAng + (float)i * 0.72f + 0.6f;
    int hx = dx + (int)roundf(cosf(a) * 9.5f);
    int hy = dy + (int)roundf(sinf(a) * 9.5f);
    u8g2.drawCircle(hx, hy, 2);
  }

  u8g2.drawLine(dx + 11, dy + 6, dx + 14, dy + 8);

  int vib = (pulse > 0.4f) ? (((elapsedMs / 35) & 1) ? 2 : -2) : 0;
  const int bx = 108 + vib;
  const int by = 38;
  u8g2.drawDisc(bx, by - 5, 7);
  u8g2.setDrawColor(0);
  u8g2.drawBox(bx - 8, by - 2, 16, 9);
  u8g2.setDrawColor(1);
  u8g2.drawHLine(bx - 8, by - 1, 17);

  u8g2.drawDisc(bx - vib, by + 2, 2);

  if (pulse > 0.35f) {
    u8g2.drawCircle(bx, by - 4, 11);
    if (pulse > 0.62f) {
      u8g2.drawCircle(bx, by - 4, 14);
    }
  }

  drawMaskedLyrics(sc, segElapsed, false, 0);
}

void drawSceneHypercube4D(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float pulse = beatPulse(elapsedMs, 4.0f);
  float t = (float)elapsedMs * 0.001f;

  static const int8_t signs[8][3] = {
    {-1,-1,-1}, { 1,-1,-1}, { 1, 1,-1}, {-1, 1,-1},
    {-1,-1, 1}, { 1,-1, 1}, { 1, 1, 1}, {-1, 1, 1}
  };
  static const uint8_t cubeEdges[12][2] = {
    {0,1},{1,2},{2,3},{3,0},
    {4,5},{5,6},{6,7},{7,4},
    {0,4},{1,5},{2,6},{3,7}
  };

  float ry = t * 1.15f;
  float rx = t * 0.72f + 0.35f;
  float rz = t * 0.35f;
  float cy_a = cosf(ry), sy_a = sinf(ry);
  float cx_a = cosf(rx), sx_a = sinf(rx);
  float cz_a = cosf(rz), sz_a = sinf(rz);

  float outerS = 1.05f + pulse * 0.14f;
  float innerS = 0.50f + sinf(t * 2.4f) * 0.12f + pulse * 0.10f;
  const float zCam = 3.6f;
  const float focal = 28.0f;

  int px[16], py[16];
  for (int i = 0; i < 16; i++) {
    float s = (i < 8) ? outerS : innerS;
    int idx = i & 7;
    float x = (float)signs[idx][0] * s;
    float y = (float)signs[idx][1] * s;
    float z = (float)signs[idx][2] * s;

    float x1 = x * cy_a + z * sy_a;
    float z1 = -x * sy_a + z * cy_a;
    float y2 = y * cx_a - z1 * sx_a;
    float z2 = y * sx_a + z1 * cx_a;
    float x3 = x1 * cz_a - y2 * sz_a;
    float y3 = x1 * sz_a + y2 * cz_a;

    float invZ = focal / (zCam + z2);
    px[i] = (int)roundf(64.0f + x3 * invZ * 1.65f);
    py[i] = (int)roundf(37.0f + y3 * invZ);
  }

  for (int e = 0; e < 12; e++) {
    u8g2.drawLine(px[cubeEdges[e][0]], py[cubeEdges[e][0]], px[cubeEdges[e][1]], py[cubeEdges[e][1]]);
  }

  for (int e = 0; e < 12; e++) {
    u8g2.drawLine(px[8 + cubeEdges[e][0]], py[8 + cubeEdges[e][0]],
                  px[8 + cubeEdges[e][1]], py[8 + cubeEdges[e][1]]);
  }

  for (int i = 0; i < 8; i++) {
    u8g2.drawLine(px[i], py[i], px[8 + i], py[8 + i]);
  }

  drawMaskedLyrics(sc, segElapsed, false, 0);
}

void drawSceneHelixOutro(const LyricScene& sc, uint32_t elapsedMs, uint32_t segElapsed, float dt) {
  u8g2.setClipWindow(0, 16, 128, 59);
  u8g2.setDrawColor(1);

  float t = (float)elapsedMs * 0.005f;

  if (segElapsed < 2200) {

    const int midY = 33;
    int prevAx = 8, prevAy = midY, prevBx = 8, prevBy = midY;
    for (int i = 0; i <= 28; i++) {
      int x = 8 + i * 4;
      float phase = (float)i * 0.42f - t * 1.3f;
      int ay = midY + (int)roundf(sinf(phase) * 11.0f);
      int by = midY - (int)roundf(sinf(phase) * 11.0f);
      if (i > 0) {
        u8g2.drawLine(prevAx, prevAy, x, ay);
        u8g2.drawLine(prevBx, prevBy, x, by);
      }
      if ((i % 2) == 0) {
        u8g2.drawLine(x, ay, x, by);
        u8g2.drawPixel(x, ay);
        u8g2.drawPixel(x, by);
      }
      prevAx = x; prevAy = ay;
      prevBx = x; prevBy = by;
    }
    u8g2.setFont(u8g2_font_6x12_tr);
    const char* amTag = "- A M -";
    u8g2.drawStr((128 - u8g2.getStrWidth(amTag)) / 2, 55, amTag);
  } else if (segElapsed < 3900) {

    float openP = fminf(1.0f, (float)(segElapsed - 2200) / 360.0f);
    float ease = 1.0f - (1.0f - openP) * (1.0f - openP) * (1.0f - openP);
    int fw = 12 + (int)roundf(ease * 104.0f);
    int fh = 4 + (int)roundf(ease * 33.0f);
    u8g2.drawRFrame(64 - fw / 2, 37 - fh / 2, fw, fh, 3);

    if (segElapsed >= 2350) {
      u8g2.setFont(u8g2_font_6x12_tr);
      u8g2.drawStr((128 - u8g2.getStrWidth(sc.line1)) / 2, 32, sc.line1);
      u8g2.drawHLine(24, 37, 80);
    }
    if (segElapsed >= 2600) {
      u8g2.setFont(u8g2_font_helvB08_tr);
      int w2 = u8g2.getStrWidth(sc.line2);
      int x2 = (128 - w2) / 2;
      u8g2.drawStr(x2, 50, sc.line2);
      drawStar4(x2 - 6, 46, (uint8_t)(elapsedMs / 140));
      drawStar4(x2 + w2 + 5, 46, (uint8_t)(elapsedMs / 140 + 2));
    }
  } else {

    if (segElapsed < 4150) {
      spawnAccum += dt * 160.0f;
      while (spawnAccum >= 1.0f) {
        spawnAccum -= 1.0f;
        spawnParticle(randRange(10.0f, 118.0f), randRange(20.0f, 54.0f),
                      randRange(-38.0f, 38.0f), randRange(-26.0f, 26.0f),
                      randRange(0.45f, 0.85f));
      }
    }
    updateAndDrawParticles(dt, 10.0f, elapsedMs);
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
}

void resetSequence() {
  startMs = millis();
  lastFrameMs = startMs;
  lastSceneIdx = 99;
  rngState = 0x2013A3A3UL;
  clearParticles();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  resetSequence();
  Serial.println("Arctic Monkeys - Do I Wanna Know? (52.5s, 1:13.9 -> 2:01.4 + AM outro) started.");
  Serial.println("SYNC CUE: Press Play at ~1:12 and tap BOOT (GPIO 0) on \"(Do I wanna know?)\" at 1:13.9.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    resetSequence();
    Serial.println("BOOT pressed -> restarted at 0:00.0 (song 1:13.9).");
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
    case SCENE_LIPS_MORPH:
      drawSceneLipsMorph(cur, elapsed, segElapsed);
      break;
    case SCENE_LISSAJOUS_RING:
      drawSceneLissajousRing(cur, elapsed, segElapsed);
      break;
    case SCENE_TACHOMETER_CHASE:
      drawSceneTachometerChase(cur, elapsed, segElapsed);
      break;
    case SCENE_TESLA_ARCS:
      drawSceneTeslaArcs(cur, elapsed, segElapsed, dt);
      break;
    case SCENE_ROTARY_DIAL:
      drawSceneRotaryDial(cur, elapsed, segElapsed);
      break;
    case SCENE_HYPERCUBE_4D:
      drawSceneHypercube4D(cur, elapsed, segElapsed);
      break;
    case SCENE_HELIX_OUTRO:
      drawSceneHelixOutro(cur, elapsed, segElapsed, dt);
      break;
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
  if (!(cur.style == SCENE_HELIX_OUTRO && segElapsed >= 4200)) {
    drawProgressBar(elapsed);
  }
  u8g2.sendBuffer();
  delay(15);
}
