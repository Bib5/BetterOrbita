// Covers and backgrounds of games that do not exist, drawn from shapes, for Orbita's film and pictures: no art of real games.
// c++ -std=c++17 -O2 -I<orbita>/tools/preview covers.cpp -o covers && ./covers <folder for the games> <file for the names>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

struct Rgb { float r, g, b; };
static Rgb hex(unsigned v) { return {float(v >> 16), float(v >> 8 & 255), float(v & 255)}; }
struct Canvas {
    int w, h;
    std::vector<Rgb> a;
    Canvas(int w, int h, unsigned top, unsigned bottom) : w(w), h(h), a(w * h) { put([&](float, float y) { return y / h; }, bottom, hex(top)); }
    template <class M> void put(M much, unsigned colour, Rgb under = {-1, 0, 0}) {
        const Rgb c = hex(colour);
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                Rgb &p = a[y * w + x];
                if (under.r >= 0) p = under;
                const float k = std::fmin(1.f, std::fmax(0.f, much(x, y)));
                p = {p.r + (c.r - p.r) * k, p.g + (c.g - p.g) * k, p.b + (c.b - p.b) * k};
            }
    }
    void disc(float cx, float cy, float r, unsigned c, float alpha = 1) { put([&](float x, float y) { return std::fmin(1.f, std::fmax(0.f, r - std::hypot(x - cx, y - cy) + .5f)) * alpha; }, c); }
    void glow(float cx, float cy, float r, unsigned c, float alpha) { put([&](float x, float y) { const float k = std::fmax(0.f, 1 - std::hypot(x - cx, y - cy) / r); return k * k * alpha; }, c); }
    void ring(float cx, float cy, float r, float t, unsigned c, float squash = 1, float tilt = 0) {
        put([&](float x, float y) { const float dx = x - cx, dy = y - cy, u = dx * cosf(tilt) + dy * sinf(tilt), v = (dy * cosf(tilt) - dx * sinf(tilt)) / squash; return t / 2 - fabsf(std::hypot(u, v) - r) + .5f; }, c);
    }
    template <class L> void under(L line, unsigned c) { put([&](float x, float y) { return y - line(x) + .5f; }, c); }
    void bar(float x0, float y0, float x1, float y1, unsigned c) { put([&](float x, float y) { return .5f - std::fmax(std::fmax(x0 - x, x - x1), std::fmax(y0 - y, y - y1)); }, c); }
};
static void harbor(Canvas &c, float s, float x, float y) {
    c.glow(x, y, 460 * s, 0xffb36b, .8f), c.disc(x, y, 90 * s, 0xffe2b0);
    const unsigned sea[] = {0x35406e, 0x272f58, 0x191e3d};
    for (int i = 0; i < 3; i++) c.under([=](float u) { return y + (110 + 70 * i) * s + 16 * s * sinf(u / (70 * s) + i * 2); }, sea[i]);
}
static void comet(Canvas &c, float s, float x, float y) {
    unsigned seed = 4;
    auto next = [&] { return (seed = seed * 1664525 + 1013904223) / 4294967296.f; };
    for (int i = 0; i < 90; i++) { const float u = next() * c.w, v = next() * c.h; c.disc(u, v, 1 + 1.6f * s, 0xcfd6ff, .7f); }
    for (int i = 0; i < 26; i++) c.disc(x + i * 13 * s, y - i * 8 * s, (66 - 2.3f * i) * s, 0x7de2ff, .1f);
    c.disc(x, y, 58 * s, 0xf4fbff);
}
static void circuit(Canvas &c, float s, float x, float y) {
    for (int i = -3; i < 4; i++) c.bar(x + (i * 74 - 6) * s, y - 210 * s, x + (i * 74 + 6) * s, y + 210 * s, 0x1f7a5c), c.disc(x + i * 74 * s, y + (-210 + 60 * ((i * 2 + 14) % 7)) * s, 22 * s, 0x8bffcf);
    c.ring(x, y, 120 * s, 22 * s, 0xe9fff6);
}
static void orchard(Canvas &c, float s, float x, float y) {
    c.under([=](float u) { return y + 120 * s + 30 * s * cosf(u / (180 * s)); }, 0x2f6b3a);
    const struct { int i; unsigned colour; } trees[] = {{-1, 0xe4574f}, {1, 0xf2b544}, {0, 0xd9463f}};
    for (auto &t : trees) c.bar(x + (t.i * 150 - 9) * s, y, x + (t.i * 150 + 9) * s, y + 160 * s, 0x5b3b26), c.disc(x + t.i * 150 * s, y - 20 * s, 88 * s, t.colour);
}
static void rings(Canvas &c, float s, float x, float y) { c.glow(x, y, 420 * s, 0xb18cff, .5f), c.disc(x, y, 104 * s, 0xe3cfff), c.ring(x, y, 190 * s, 20 * s, 0xffd38a, .32f, -.35f); }
static void dunes(Canvas &c, float s, float x, float y) {
    c.disc(x + 80 * s, y - 110 * s, 64 * s, 0xfff1cf);
    const unsigned sand[] = {0xd98a4e, 0xb9683b, 0x8a4529};
    for (int i = 0; i < 3; i++) c.under([=](float u) { return y + (10 + 85 * i) * s + 60 * s * sinf(u / (230 * s) + 1.7f * i); }, sand[i]);
}
static void peaks(Canvas &c, float s, float x, float y) {
    for (int i = 0; i < 3; i++) c.put([=](float u, float v) { const float d = fabsf(v - (y - (190 - 50 * i) * s - 40 * s * sinf(u / (150 * s) + i))) / (46 * s); return d < 1 ? (1 - d) * .5f : 0.f; }, i == 1 ? 0x8f7bff : 0x6ff2c4);
    const struct { float at, high, wide; unsigned colour; } hills[] = {{-190, 150, 1.0f, 0x7f9bc4}, {170, 190, .9f, 0x9db5d6}, {-10, 260, .85f, 0xeef4fb}};
    for (auto &h : hills) c.under([=](float u) { return y + 190 * s - (h.high * s - fabsf(u - x - h.at * s) * h.wide); }, h.colour);
}
static void lanterns(Canvas &c, float s, float x, float y) {
    const struct { float u, v, r; } lamps[] = {{-150, 40, 54}, {0, -70, 78}, {150, 60, 62}, {-60, 150, 34}, {80, 170, 28}};
    for (auto &l : lamps) c.glow(x + l.u * s, y + l.v * s, l.r * 3.4f * s, 0xffb04a, .55f);
    for (auto &l : lamps) c.disc(x + l.u * s, y + l.v * s, l.r * s, 0xffd48a), c.bar(x + (l.u - l.r * .5f) * s, y + (l.v - l.r * 1.08f) * s, x + (l.u + l.r * .5f) * s, y + (l.v - l.r * .86f) * s, 0x7a3326), c.bar(x + (l.u - l.r * .5f) * s, y + (l.v + l.r * .86f) * s, x + (l.u + l.r * .5f) * s, y + (l.v + l.r * 1.08f) * s, 0x7a3326);
}
static void deep(Canvas &c, float s, float x, float y) {
    c.glow(x, y - 160 * s, 460 * s, 0x8ff0ff, .5f);
    for (int i = 0; i < 4; i++) c.ring(x, y + 40 * s, (60 + 52 * i) * s, (16 - 3 * i) * s, i % 2 ? 0x2fa7c9 : 0xc8fbff, .5f);
    for (int i = 0; i < 9; i++) c.disc(x + 210 * s * sinf(i * 2.4f), y + (170 - 48 * i) * s, (18 - i * 1.3f) * s, 0xd9fbff, .7f);
}
static void cinema(Canvas &c, float s, float x, float y) { c.bar(x - 170 * s, y - 110 * s, x + 170 * s, y + 110 * s, 0xf7ead0), c.disc(x - 78 * s, y, 62 * s, 0x2a1d2e), c.disc(x + 78 * s, y, 62 * s, 0x2a1d2e), c.disc(x - 78 * s, y, 20 * s, 0xf7ead0), c.disc(x + 78 * s, y, 20 * s, 0xf7ead0); }
static void radio(Canvas &c, float s, float x, float y) {
    const float tall[] = {60, 130, 200, 120, 230, 150, 80};
    for (int i = 0; i < 7; i++) c.bar(x + (i * 56 - 186) * s, y - tall[i] / 2 * s, x + (i * 56 - 150) * s, y + tall[i] / 2 * s, 0xfff4e0);
}
static void pixels(Canvas &c, float s, float x, float y) {
    const unsigned dye[] = {0xff7a59, 0xffc145, 0x2ecc8f, 0x4d8dff, 0xb18cff, 0xf2f3f5};
    for (int i = 0; i < 16; i++) c.bar(x + (i % 4 * 82 - 160) * s, y + (i / 4 * 82 - 160) * s, x + (i % 4 * 82 - 86) * s, y + (i / 4 * 82 - 86) * s, dye[(i * 5 + i / 4) % 6]);
}
static void keeper(Canvas &c, float s, float x, float y) { c.bar(x - 150 * s, y - 150 * s, x + 150 * s, y + 150 * s, 0xdfe7f2), c.bar(x - 80 * s, y - 150 * s, x + 80 * s, y - 40 * s, 0x5b6f8f), c.bar(x - 100 * s, y + 10 * s, x + 100 * s, y + 150 * s, 0xffffff), c.bar(x + 20 * s, y - 135 * s, x + 56 * s, y - 55 * s, 0xdfe7f2); }
int main(int, char **argv) {
    const struct { const char *title, *name; unsigned top, bottom; void (*draw)(Canvas &, float, float, float); } games[] = {
        {"CUSA90001", "Harbor Lights", 0x2b2f63, 0xf08a5d, harbor}, {"CUSA90002", "Paper Comet", 0x10133a, 0x2d2f74, comet}, {"CUSA90003", "Circuit Garden", 0x06231d, 0x0f4636, circuit},
        {"CUSA90004", "Red Orchard", 0x9fd6e8, 0xf3efd2, orchard}, {"CUSA90005", "Nine Rings", 0x1b1035, 0x472a7a, rings}, {"CUSA90006", "Glass Dunes", 0xf6b26b, 0xc9583f, dunes},
        {"CUSA90007", "Snow Signal", 0x0b1836, 0x2b4a7a, peaks}, {"CUSA90008", "Paper Lanterns", 0x1a1030, 0x5a2338, lanterns}, {"CUSA90009", "Deep Current", 0x0b4a6b, 0x04182c, deep},
        {"CUSA91001", "Tiny Cinema", 0x8c2f45, 0x3a1430, cinema}, {"CUSA91002", "Radio Nine", 0xff9a5a, 0xd1495b, radio},
        {"HOME00001", "Pixel Paint", 0x23263a, 0x12131f, pixels}, {"HOME00002", "Save Keeper", 0x2f6f8f, 0x173449, keeper}};
    FILE *names = fopen(argv[2], "w");
    for (auto &g : games) {
        const std::string folder = std::string(argv[1]) + "/" + g.title;
        std::filesystem::create_directories(folder), fprintf(names, "%s %s\n", g.title, g.name);
        const struct { const char *file; int w, h; float s, x, y; } sizes[] = {{"icon0.png", 512, 512, 1, 256, 246}, {"pic1.png", 1920, 1080, 1.7f, 1290, 430}};
        for (auto &z : sizes) {
            Canvas c(z.w, z.h, g.top, g.bottom);
            g.draw(c, z.s, z.x, z.y);
            std::vector<unsigned char> out;
            for (auto &p : c.a) out.insert(out.end(), {(unsigned char)p.r, (unsigned char)p.g, (unsigned char)p.b});
            stbi_write_png((folder + "/" + z.file).c_str(), z.w, z.h, 3, out.data(), z.w * 3);
        }
    }
    fclose(names);
}
