// New Year's 2027 (30s 5-act animation) | Press BOOT (GPIO 0) to restart

#include <math.h>
#include <U8g2lib.h>

#define PIN_P21_SDA 21
#define PIN_P22_SCL 22
#define PIN_BOOT     0

// Software I2C required: 0.96"OLED-IG V1.0 skips I2C ACK
U8G2_SSD1306_128X64_NONAME_F_SW_I2C u8g2(U8G2_R0, PIN_P22_SCL, PIN_P21_SDA, U8X8_PIN_NONE);

const char* OLD_YEAR = "2026";
const char* NEW_YEAR = "2027";
constexpr uint32_t TOTAL_DURATION_MS = 30000;

uint32_t rngState = 0x2027BEEFUL;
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
  uint8_t style;
  bool active;
};

struct Rocket {
  float x, y;
  float vx, vy;
  float explodeY;
  uint8_t burstType;
  uint32_t nextLaunchMs;
  bool active;
};

constexpr int MAX_PARTICLES = 64;
constexpr int NUM_ROCKETS = 4;

Particle particles[MAX_PARTICLES];
Rocket rockets[NUM_ROCKETS];

uint32_t startMs = 0;
uint32_t lastFrameMs = 0;
bool fireworksSeeded = false;

void clearParticles() {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    particles[i].active = false;
  }
}

void spawnParticle(float x, float y, float vx, float vy, float life, uint8_t style) {
  for (int i = 0; i < MAX_PARTICLES; i++) {
    if (!particles[i].active) {
      particles[i].x = x;
      particles[i].y = y;
      particles[i].vx = vx;
      particles[i].vy = vy;
      particles[i].life = life;
      particles[i].maxLife = life;
      particles[i].style = style;
      particles[i].active = true;
      return;
    }
  }
}

void spawnFireworkBurst(float cx, float cy, uint8_t burstType) {
  if (burstType == 0) {

    const int n = 16;
    for (int i = 0; i < n; i++) {
      float ang = (float)i * (6.2831853f / (float)n) + randRange(-0.12f, 0.12f);
      float spd = randRange(24.0f, 38.0f);
      spawnParticle(cx, cy, cosf(ang) * spd, sinf(ang) * spd, randRange(0.75f, 1.15f), 0);
    }
  } else if (burstType == 1) {

    for (int i = 0; i < 10; i++) {
      float ang = (float)i * (6.2831853f / 10.0f);
      spawnParticle(cx, cy, cosf(ang) * 18.0f, sinf(ang) * 18.0f, 0.85f, 0);
    }
    for (int i = 0; i < 14; i++) {
      float ang = (float)i * (6.2831853f / 14.0f) + 0.18f;
      spawnParticle(cx, cy, cosf(ang) * 34.0f, sinf(ang) * 34.0f, 1.05f, 2);
    }
  } else {

    for (int i = 0; i < 18; i++) {
      float ang = randRange(0.0f, 6.2831853f);
      float spd = randRange(14.0f, 32.0f);
      spawnParticle(cx, cy, cosf(ang) * spd, sinf(ang) * spd - 8.0f, randRange(1.05f, 1.55f), 1);
    }
  }
}

void initFireworks(uint32_t elapsedMs) {
  clearParticles();
  static const uint32_t initialDelays[NUM_ROCKETS] = { 0, 480, 1050, 1650 };
  for (int i = 0; i < NUM_ROCKETS; i++) {
    rockets[i].active = false;
    rockets[i].nextLaunchMs = elapsedMs + initialDelays[i];
  }
  fireworksSeeded = true;
}

void updateFireworks(uint32_t elapsedMs, float dt) {

  for (int i = 0; i < NUM_ROCKETS; i++) {
    Rocket& r = rockets[i];
    if (!r.active && elapsedMs >= r.nextLaunchMs && elapsedMs < 23600) {
      r.active = true;
      r.x = 18.0f + (float)i * 30.0f + randRange(-8.0f, 8.0f);
      if (r.x < 14.0f) r.x = 14.0f;
      if (r.x > 114.0f) r.x = 114.0f;
      r.y = 52.0f;
      r.vx = randRange(-10.0f, 10.0f);
      r.vy = randRange(-74.0f, -58.0f);

      r.explodeY = randRange(9.0f, 22.0f);
      r.burstType = (uint8_t)((nextRand()) % 3);
    }

    if (r.active) {
      r.x += r.vx * dt;
      r.y += r.vy * dt;
      r.vy += 32.0f * dt;

      int rx = (int)roundf(r.x);
      int ry = (int)roundf(r.y);
      u8g2.drawPixel(rx, ry);
      u8g2.drawPixel(rx, ry + 1);
      u8g2.drawPixel(rx, ry + 3);

      if (r.y <= r.explodeY || r.vy >= -5.0f) {
        r.active = false;
        r.nextLaunchMs = elapsedMs + 1150 + (nextRand() % 850);
        spawnFireworkBurst(r.x, r.y, r.burstType);
      }
    }
  }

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
    float drag = (p.style == 1) ? 0.94f : 0.96f;
    float grav = (p.style == 1) ? 38.0f : 26.0f;
    p.vx *= drag;
    p.vy = p.vy * drag + grav * dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;

    if (p.y > 54.0f || p.x < 0.0f || p.x > 127.0f || p.y < 0.0f) {
      p.active = false;
      continue;
    }

    float frac = p.life / p.maxLife;
    int px = (int)roundf(p.x);
    int py = (int)roundf(p.y);

    if (p.style == 1 && frac > 0.25f) {
      u8g2.drawLine((int)roundf(prevX), (int)roundf(prevY), px, py);
    } else if (p.style == 2 && frac < 0.55f) {

      if (((elapsedMs / 55 + i) & 1) == 0) {
        u8g2.drawPixel(px, py);
      }
    } else {
      u8g2.drawPixel(px, py);
      if (frac > 0.72f && p.style == 0) {
        u8g2.drawPixel(px, py - 1);
      }
    }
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

void drawCenteredText(const char* text, int y) {
  int w = u8g2.getStrWidth(text);
  int x = (128 - w) / 2;
  if (x < 0) x = 0;
  u8g2.drawStr(x, y, text);
}

void drawCitySkyline(uint32_t elapsedMs) {

  static const struct { uint8_t x, w, topY; } bldgs[] = {
    { 0,   12, 53 },
    { 11,  14, 49 },
    { 24,  11, 55 },
    { 34,  15, 50 },
    { 48,  12, 54 },
    { 59,  16, 48 },
    { 74,  13, 52 },
    { 86,  14, 49 },
    { 99,  12, 55 },
    { 110, 18, 50 },
  };
  for (size_t i = 0; i < sizeof(bldgs) / sizeof(bldgs[0]); i++) {
    uint8_t bx = bldgs[i].x;
    uint8_t bw = bldgs[i].w;
    uint8_t ty = bldgs[i].topY;
    u8g2.drawBox(bx, ty, bw, 64 - ty);

    u8g2.setDrawColor(0);
    for (int wy = ty + 3; wy < 61; wy += 4) {
      for (int wx = bx + 2; wx < bx + bw - 3; wx += 4) {
        uint32_t hash = (uint32_t)(wx * 13 + wy * 7 + (elapsedMs / 550));
        if ((hash % 3) != 0) {
          u8g2.drawBox(wx, wy, 2, 2);
        }
      }
    }
    u8g2.setDrawColor(1);
  }
}

void drawCornerStrobes(uint32_t elapsedMs, int len) {
  u8g2.drawHLine(1, 17, len);
  u8g2.drawVLine(1, 17, len);
  u8g2.drawHLine(127 - len, 17, len);
  u8g2.drawVLine(126, 17, len);
  u8g2.drawHLine(1, 62, len);
  u8g2.drawVLine(1, 63 - len, len);
  u8g2.drawHLine(127 - len, 62, len);
  u8g2.drawVLine(126, 63 - len, len);
}

void drawAct1GlitchShatter(uint32_t elapsedMs) {

  const char* marquee = "*** NYE 2026 -> 2027 ***";
  u8g2.setFont(u8g2_font_6x12_tr);
  int mW = u8g2.getStrWidth(marquee);
  int scrollX = 128 - (int)((elapsedMs * 52UL) / 1000UL) % (mW + 140);
  u8g2.setClipWindow(0, 1, 128, 14);
  u8g2.drawStr(scrollX, 11, marquee);
  u8g2.setMaxClipWindow();

  uint32_t chase = (elapsedMs / 120) & 1;
  for (int x = 2; x < 128; x += 6) {
    if ((((x / 6) + chase) & 1) == 0) u8g2.drawPixel(x, 0);
    if ((((x / 6) + chase + 1) & 1) == 0) u8g2.drawPixel(x, 14);
  }

  u8g2.setClipWindow(0, 16, 128, 64);
  for (int i = 0; i < 10; i++) {
    int sx = (i * 23 + 9) % 122 + 3;
    int sy = 19 + (i * 11) % 38;
    drawStar4(sx, sy, (uint8_t)(elapsedMs / 170 + i));
  }

  u8g2.setFont(u8g2_font_logisoso24_tn);
  int yw = u8g2.getStrWidth(OLD_YEAR);
  int baseX = (128 - yw) / 2;
  const int baseY = 51;

  if (elapsedMs < 2500) {

    u8g2.drawStr(baseX, baseY, OLD_YEAR);
    if (elapsedMs > 1800 && ((elapsedMs / 90) & 1)) {
      int tearY = 28 + (int)((elapsedMs / 40) % 24);
      u8g2.drawHLine(baseX - 8, tearY, yw + 16);
    }
  } else if (elapsedMs < 3800) {

    float intensity = (float)(elapsedMs - 2500) / 1300.0f;
    static const int strips[4][2] = { {22, 30}, {30, 38}, {38, 46}, {46, 56} };
    for (int s = 0; s < 4; s++) {
      uint32_t h = (elapsedMs / 45 + s * 17) * 2654435761UL;
      int maxOff = 3 + (int)(intensity * 13.0f);
      int off = (int)(h % (uint32_t)(maxOff * 2 + 1)) - maxOff;
      u8g2.setClipWindow(0, strips[s][0], 128, strips[s][1]);
      u8g2.drawStr(baseX + off, baseY, OLD_YEAR);
    }
    u8g2.setClipWindow(0, 16, 128, 64);

    int barY = 25 + (int)((elapsedMs / 31) % 28);
    int barX = 12 + (int)((elapsedMs / 17) % 60);
    u8g2.drawHLine(barX, barY, 36);
  } else {

    float t = (float)(elapsedMs - 3800) * 0.001f;
    for (int i = 0; i < 48; i++) {
      float ox = (float)(baseX + (i * 11) % (yw > 0 ? yw : 64));
      float oy = (float)(27 + (i * 7) % 23);
      float ang = (float)i * 2.39996f;
      float spd = 28.0f + (float)(i % 6) * 12.0f;
      int px = (int)roundf(ox + cosf(ang) * spd * t);
      int py = (int)roundf(oy + sinf(ang) * spd * t + 18.0f * t * t);
      if (px >= 0 && px < 128 && py >= 16 && py < 64) {
        if ((i % 3) == 0 && t < 0.8f) {
          u8g2.drawBox(px, py, 2, 2);
        } else {
          u8g2.drawPixel(px, py);
        }
      }
    }
  }

  u8g2.setMaxClipWindow();
}

void drawAct2Countdown(uint32_t elapsedMs, uint32_t segElapsed) {
  int secIdx = (int)(segElapsed / 1000UL);
  if (secIdx > 9) secIdx = 9;
  int countVal = 10 - secIdx;
  float secFrac = (float)(segElapsed % 1000UL) / 1000.0f;
  float tickPulse = expf(-secFrac * 5.0f);
  bool finalThree = (countVal <= 3);

  u8g2.setFont(u8g2_font_6x12_tr);
  drawCenteredText(finalThree ? "ALMOST MIDNIGHT!" : "COUNTDOWN", 11);
  if (tickPulse > 0.35f || (finalThree && ((elapsedMs / 90) & 1))) {
    drawStar4(8, 7, (uint8_t)(elapsedMs / 80));
    drawStar4(119, 7, (uint8_t)(elapsedMs / 80 + 2));
  }
  u8g2.drawHLine(0, 14, 128);

  const int poleX = 22;
  u8g2.drawVLine(poleX, 16, 45);
  u8g2.drawBox(poleX - 6, 60, 13, 3);
  int ballY = 24 + (int)roundf(((float)segElapsed / 10000.0f) * 27.0f);

  u8g2.setDrawColor(0);
  u8g2.drawDisc(poleX, ballY, 10);
  u8g2.setDrawColor(1);
  u8g2.drawCircle(poleX, ballY, 9);

  float spin = (float)elapsedMs * 0.003f;
  for (int i = -1; i <= 1; i++) {
    int dx = (int)roundf(sinf(spin + i * 0.8f) * 6.0f);
    u8g2.drawLine(poleX + dx, ballY - 8, poleX - dx, ballY + 8);
  }
  u8g2.drawHLine(poleX - 8, ballY, 17);
  drawStar4(poleX + (int)(sinf(spin * 2.0f) * 4.0f), ballY - 4, (uint8_t)(elapsedMs / 100));

  const int cx = 80;
  const int cy = 40;
  u8g2.setClipWindow(36, 16, 128, 64);

  int ringR = 8 + (int)(secFrac * 44.0f);
  u8g2.drawCircle(cx, cy, ringR);
  if (finalThree) {

    for (int i = 0; i < 10; i++) {
      float ang = (float)i * (6.2831853f / 10.0f) + (float)elapsedMs * 0.001f;
      float p = fmodf(secFrac * 1.4f + (float)i * 0.17f, 1.0f);
      float d0 = 14.0f + p * 34.0f;
      float d1 = d0 + 6.0f;
      u8g2.drawLine(cx + (int)(cosf(ang) * d0), cy + (int)(sinf(ang) * d0 * 0.6f),
                    cx + (int)(cosf(ang) * d1), cy + (int)(sinf(ang) * d1 * 0.6f));
    }
  }

  char numBuf[4];
  snprintf(numBuf, sizeof(numBuf), "%d", countVal);
  u8g2.setFont(u8g2_font_logisoso24_tn);
  int nw = u8g2.getStrWidth(numBuf);
  int nx = cx - nw / 2;
  int ny = 52;

  u8g2.setDrawColor(0);
  u8g2.drawBox(nx - 3, 25, nw + 6, 30);
  u8g2.setDrawColor(1);
  u8g2.drawStr(nx, ny, numBuf);

  u8g2.setMaxClipWindow();

  if (finalThree) {
    drawCornerStrobes(elapsedMs, 5 + (int)(tickPulse * 7.0f));
  }
}

void drawAct3MidnightSlam(uint32_t elapsedMs, uint32_t segElapsed) {

  if (segElapsed < 120) {
    u8g2.drawBox(0, 0, 128, 64);
    return;
  }

  bool invertOn = ((elapsedMs / 160) & 1) == 0;
  u8g2.setFont(u8g2_font_6x12_tr);
  const char* banner = "* HAPPY NEW YEAR! *";
  int bw = u8g2.getStrWidth(banner) + 10;
  int bx = (128 - bw) / 2;
  if (invertOn) {
    u8g2.drawRBox(bx, 1, bw, 13, 3);
    u8g2.setDrawColor(0);
    u8g2.drawStr(bx + 5, 11, banner);
    u8g2.setDrawColor(1);
  } else {
    u8g2.drawRFrame(bx, 1, bw, 13, 3);
    u8g2.drawStr(bx + 5, 11, banner);
  }

  int shx = 0, shy = 0;
  if (segElapsed < 500) {
    float decay = 1.0f - (float)(segElapsed - 120) / 380.0f;
    if (decay < 0.0f) decay = 0.0f;
    int amp = (int)roundf(decay * 3.0f);
    if (amp > 0) {
      shx = (int)((elapsedMs / 29) % (amp * 2 + 1)) - amp;
      shy = (int)((elapsedMs / 37) % (amp * 2 + 1)) - amp;
    }
  }

  u8g2.setClipWindow(0, 16, 128, 64);
  const int rcx = 64 + shx;
  const int rcy = 40 + shy;
  float rayLen = 20.0f + ((float)(segElapsed - 120) * 0.045f);
  if (rayLen > 70.0f) rayLen = 70.0f;
  for (int i = 0; i < 12; i++) {
    float ang = (float)i * (6.2831853f / 12.0f) + (float)segElapsed * 0.0005f;
    int x0 = rcx + (int)roundf(cosf(ang) * 14.0f);
    int y0 = rcy + (int)roundf(sinf(ang) * 10.0f);
    int x1 = rcx + (int)roundf(cosf(ang) * rayLen);
    int y1 = rcy + (int)roundf(sinf(ang) * rayLen * 0.6f);
    u8g2.drawLine(x0, y0, x1, y1);
  }

  u8g2.setFont(u8g2_font_logisoso24_tn);
  int yw = u8g2.getStrWidth(NEW_YEAR);
  int yx = 64 - yw / 2 + shx;
  int yy = 52 + shy;
  u8g2.setDrawColor(0);
  u8g2.drawBox(yx - 4, yy - 26, yw + 8, 29);
  u8g2.setDrawColor(1);
  u8g2.drawStr(yx, yy, NEW_YEAR);

  u8g2.setMaxClipWindow();
}

void drawAct4Fireworks(uint32_t elapsedMs, float dt) {
  if (!fireworksSeeded) {
    initFireworks(elapsedMs);
  }

  u8g2.setMaxClipWindow();
  updateFireworks(elapsedMs, dt);

  u8g2.setFont(u8g2_font_helvB10_tr);
  int yw = u8g2.getStrWidth(NEW_YEAR);
  int yx = (128 - yw) / 2;
  u8g2.setDrawColor(0);
  u8g2.drawBox(yx - 3, 31, yw + 6, 14);
  u8g2.setDrawColor(1);
  u8g2.drawStr(yx, 43, NEW_YEAR);

  drawCitySkyline(elapsedMs);
}

void drawChampagneFlute(int baseX, int baseY, float tiltRad, uint32_t elapsedMs, bool rightSide) {

  float s = sinf(tiltRad) * (rightSide ? -1.0f : 1.0f);
  float c = cosf(tiltRad);

  auto rotX = [&](float lx, float ly) -> int {
    return baseX + (int)roundf(lx * c - ly * s);
  };
  auto rotY = [&](float lx, float ly) -> int {
    return baseY + (int)roundf(lx * s + ly * c);
  };

  u8g2.drawLine(rotX(-4, 0), rotY(-4, 0), rotX(4, 0), rotY(4, 0));
  u8g2.drawLine(rotX(0, 0), rotY(0, 0), rotX(0, -10), rotY(0, -10));

  u8g2.drawLine(rotX(-4, -26), rotY(-4, -26), rotX(-2, -10), rotY(-2, -10));
  u8g2.drawLine(rotX(4, -26),  rotY(4, -26),  rotX(2, -10),  rotY(2, -10));
  u8g2.drawLine(rotX(-2, -10), rotY(-2, -10), rotX(2, -10),  rotY(2, -10));
  u8g2.drawLine(rotX(-4, -26), rotY(-4, -26), rotX(4, -26),  rotY(4, -26));

  u8g2.drawLine(rotX(-3, -18), rotY(-3, -18), rotX(3, -18), rotY(3, -18));
  for (int b = 0; b < 3; b++) {
    float bp = fmodf((float)elapsedMs * 0.0014f + (float)b * 0.33f + (rightSide ? 0.5f : 0.0f), 1.0f);
    float by = -12.0f - bp * 12.0f;
    float bx = sinf(bp * 8.0f + b) * 1.5f;
    u8g2.drawPixel(rotX(bx, by), rotY(bx, by));
  }
}

void drawAct5ChampagneFinale(uint32_t elapsedMs, uint32_t segElapsed) {

  u8g2.setFont(u8g2_font_6x12_tr);
  drawCenteredText("* HAPPY 2027! *", 11);
  drawStar4(10, 7, (uint8_t)(elapsedMs / 160));
  drawStar4(117, 7, (uint8_t)(elapsedMs / 160 + 2));

  float t = (float)segElapsed * 0.001f;
  for (int i = 0; i < 24; i++) {
    float spd = 14.0f + (float)(i % 5) * 4.5f;
    float y = fmodf(t * spd + (float)(i * 19), 64.0f);
    int x = ((i * 23 + 7) % 124) + (int)roundf(sinf(t * 2.8f + i * 1.3f) * 3.5f);
    if (x < 1) x = 1;
    if (x > 125) x = 125;
    if (((elapsedMs / 140 + i) & 1) == 0) {
      u8g2.drawBox(x, (int)y, 2, 1);
    } else {
      u8g2.drawBox(x, (int)y, 1, 2);
    }
  }

  float tilt = 0.0f;
  if (segElapsed < 900) {
    tilt = ((float)segElapsed / 900.0f) * 0.24f;
  } else if (segElapsed < 1500) {
    float p = (float)(segElapsed - 900) / 600.0f;
    tilt = 0.24f - sinf(p * 3.1415926f) * 0.10f;
  } else {
    tilt = 0.14f + sinf((float)(segElapsed - 1500) * 0.004f) * 0.06f;
  }

  drawChampagneFlute(18, 56, tilt, elapsedMs, false);
  drawChampagneFlute(110, 56, tilt, elapsedMs, true);

  if (segElapsed >= 850 && segElapsed < 1700) {
    drawStar4(64, 21, (uint8_t)(elapsedMs / 80));
    drawStar4(40, 24, (uint8_t)(elapsedMs / 100 + 1));
    drawStar4(88, 24, (uint8_t)(elapsedMs / 100 + 3));
  }

  u8g2.setFont(u8g2_font_helvB08_tr);
  drawCenteredText("HAPPY", 32);
  drawCenteredText("NEW YEAR", 43);
  u8g2.setFont(u8g2_font_helvB10_tr);
  drawCenteredText("2027!", 56);
}

void resetSequence() {
  startMs = millis();
  lastFrameMs = startMs;
  fireworksSeeded = false;
  clearParticles();
  rngState = 0x2027BEEFUL;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);

  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
  u8g2.setContrast(255);

  resetSequence();
  Serial.println("NYE 2026 -> 2027 (30s 5-act spectacular) started.");
}

void loop() {
  static bool lastBtn = HIGH;
  bool btn = digitalRead(PIN_BOOT);
  if (lastBtn == HIGH && btn == LOW) {
    resetSequence();
    Serial.println("BOOT pressed -> restarted NYE 2027 at 0:00.0.");
    delay(40);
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

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();

  if (elapsed < 5000) {
    drawAct1GlitchShatter(elapsed);
  } else if (elapsed < 15000) {
    drawAct2Countdown(elapsed, elapsed - 5000);
  } else if (elapsed < 17200) {
    drawAct3MidnightSlam(elapsed, elapsed - 15000);
  } else if (elapsed < 24500) {
    drawAct4Fireworks(elapsed, dt);
  } else {
    drawAct5ChampagneFinale(elapsed, elapsed - 24500);
  }

  u8g2.setDrawColor(1);
  u8g2.setMaxClipWindow();
  u8g2.sendBuffer();
  delay(20);
}
