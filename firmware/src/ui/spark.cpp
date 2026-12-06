#include "spark.h"

#include <M5Unified.h>
#include <math.h>

#include "../theme.h"
#include "burst_frames.h"

namespace ui {

namespace {

// 🎄 Seasonal Santa hat on the spark. Set to false to go back to the plain
// logo. It's drawn on every frame, so it shows wherever the spark does.
constexpr bool SANTA_HAT = true;

// Hat placement, in sprite pixels. The hat is laid out in its own frame
// (origin = middle of the brim, y up = negative), then scaled, tilted
// clockwise so the tip and pompom flop to the right, and moved to (CX, CY).
// CY is near the top of the sprite, so the crown pokes ~14 px above it;
// Spark::push() draws that part straight onto the display.
constexpr float HAT_TILT_DEG = 18.0f;
constexpr float HAT_SCALE    = 1.25f;
constexpr float HAT_CX       = 33.0f;
constexpr float HAT_CY       = 18.0f;

struct Pt { int16_t x, y; };

Pt hat_pt(float x, float y, int oy) {
    static const float c = cosf(HAT_TILT_DEG * (float)M_PI / 180.0f);
    static const float s = sinf(HAT_TILT_DEG * (float)M_PI / 180.0f);
    x *= HAT_SCALE;
    y *= HAT_SCALE;
    return { (int16_t)lroundf(HAT_CX + x * c - y * s),
             (int16_t)(lroundf(HAT_CY + x * s + y * c) + oy) };
}

// Draws the hat on any M5GFX surface (the sprite or the display). `oy` shifts
// it vertically so the same shape lines up in both coordinate systems.
void draw_santa_hat(lgfx::LovyanGFX& g, int oy, uint32_t outline) {
    const uint32_t red   = g.color888(0xC8, 0x1E, 0x28);
    const uint32_t red_d = g.color888(0x8C, 0x12, 0x1A);
    const uint32_t white = g.color888(0xF5, 0xF5, 0xF0);
    auto tri = [&](Pt a, Pt b, Pt c, uint32_t col) {
        g.fillTriangle(a.x, a.y, b.x, b.y, c.x, c.y, col);
    };
    auto quad = [&](Pt a, Pt b, Pt c, Pt d, uint32_t col) {
        tri(a, b, c, col);
        tri(a, c, d, col);
    };

    const Pt base_l = hat_pt(-14,  -3, oy), base_r = hat_pt(14, -3, oy);
    const Pt shoulder = hat_pt(-7, -19, oy), crown = hat_pt(1, -27, oy);
    const Pt tip = hat_pt(19, -12, oy), bend = hat_pt(8, -12, oy);

    // Cone, lit side, then the drooping tip in shade.
    tri(base_l, shoulder, base_r, red);
    tri(shoulder, crown, base_r, red);
    tri(crown, tip, bend, red_d);
    tri(crown, bend, base_r, red_d);

    // Fur brim: a 1-px outline in the background colour, then white.
    quad(hat_pt(-18, -6, oy), hat_pt(18, -6, oy), hat_pt(18, 3, oy), hat_pt(-18, 3, oy), outline);
    quad(hat_pt(-17, -5, oy), hat_pt(17, -5, oy), hat_pt(17, 2, oy), hat_pt(-17, 2, oy), white);

    // Pompom on the tip.
    const Pt pom = hat_pt(19, -11, oy);
    const int r = (int)lroundf(4 * HAT_SCALE);
    g.fillCircle(pom.x, pom.y, r + 1, outline);
    g.fillCircle(pom.x, pom.y, r, white);
}

uint32_t g_last_bg = 0;

}  // namespace

void Spark::create(M5Canvas& sprite) {
    sprite.setColorDepth(16);
    sprite.createSprite(SIZE, SIZE);
}

void Spark::draw_frame(M5Canvas& sprite, int frame_index, uint32_t bg_rgb888) {
    const auto bg = M5.Display.color888(
        (bg_rgb888 >> 16) & 0xff,
        (bg_rgb888 >> 8) & 0xff,
        bg_rgb888 & 0xff);
    const auto fg = M5.Display.color888(
        (burst::COLOR_RGB >> 16) & 0xff,
        (burst::COLOR_RGB >> 8) & 0xff,
        burst::COLOR_RGB & 0xff);

    sprite.fillSprite(bg);

    if (frame_index < 0) frame_index = 0;
    if (frame_index >= burst::N_FRAMES) frame_index %= burst::N_FRAMES;
    const auto& frame = burst::FRAMES[frame_index];

    for (uint16_t i = 0; i + 3 <= frame.length; i += 3) {
        uint8_t y = frame.data[i];
        uint8_t x = frame.data[i + 1];
        uint8_t w = frame.data[i + 2];
        sprite.drawFastHLine(x, y, w, fg);
    }

    g_last_bg = bg;
    if (SANTA_HAT) draw_santa_hat(sprite, 0, bg);
}

void Spark::push(M5Canvas& sprite, int x, int y) {
    sprite.pushSprite(x, y);
    if (!SANTA_HAT) return;

    // The crown sticks out above the sprite: draw that slice directly on the
    // display, clipped to the rows above the sprite and never over the
    // status bar. Pixels around the hat are left as they are.
    int top = y - HAT_HEADROOM;
    if (top < theme::CONTENT_TOP) top = theme::CONTENT_TOP;
    if (top >= y) return;
    M5.Display.setClipRect(x, top, SIZE, y - top);
    draw_santa_hat(M5.Display, y, g_last_bg);
    M5.Display.clearClipRect();
}

}  // namespace ui
