// How Orbita looks: Settings > Customize. Every choice is kept as "key=number", a line each.
#pragma once
#include "extra.h"
#define LOOK_FILE "/user/data/ifps5_look.txt"
#define OWN_PICTURE "/data/orbita/wallpaper" // and .png or .jpg after it

namespace look {
enum { BACKGROUND, COLOUR, LIGHT, OUTLINE, ORDER, FIRST_TAB, COUNT };
enum { PICTURES, PLAIN, OWN }; // of BACKGROUND
static int now[COUNT];         // 0: as Orbita comes
struct Choice { const char *key, *en, *ru, *values[7][2]; };
static const Choice all[COUNT] = {
    {"background", "Background", "Фон", {{"Game pictures", "Картинки игр"}, {"One colour", "Один цвет"}, {"My picture", "Моя картинка"}}},
    {"colour", "Colour", "Цвет", {{"Blue", "Синий"}, {"Purple", "Фиолетовый"}, {"Red", "Красный"}, {"Orange", "Оранжевый"}, {"Green", "Зелёный"}, {"Grey", "Серый"}}},
    {"light", "Brightness", "Яркость", {{"Normal", "Обычная"}, {"Bright", "Яркий фон"}, {"Dark", "Тёмный фон"}}},
    {"outline", "Outline", "Рамка", {{"White", "Белая"}, {"In your colour", "Вашего цвета"}}},
    {"order", "Order", "Порядок", {{"Last played first", "Сначала недавние"}, {"A to Z", "По алфавиту"}}},
    {"first_tab", "Opens with", "Открывается", {{"Games", "Игры"}, {"Media", "Медиа"}, {"Homebrew", "Homebrew"}}}};
static int values(int k) {
    int n = 0;
    while (n < 7 && all[k].values[n][0]) n++;
    return n;
}
static std::string ownPicture() {
    for (const char *end : {".png", ".jpg"})
        if (access((std::string(OWN_PICTURE) + end).c_str(), F_OK) == 0) return std::string(OWN_PICTURE) + end;
    return "";
}
static std::string line(int k) { // "Background: Game pictures"
    const char *const *v = all[k].values[now[k]];
    return std::string(tr(all[k].en, all[k].ru)) + ": " + tr(v[0], v[1]);
}
static void apply() {
    static const uint32_t top[] = {0x16356f, 0x3a2470, 0x6a1c2c, 0x70401a, 0x17523c, 0x2c3038}, low[] = {0x0a1130, 0x150c30, 0x26080f, 0x26120a, 0x07211a, 0x0c0d11},
                          lit[] = {0x5a9bff, 0xa87bff, 0xff5a66, 0xff9a3d, 0x4fd68a, 0xc2c8d4};
    ui::shades = {top[now[COLOUR]], low[now[COLOUR]], now[OUTLINE] ? lit[now[COLOUR]] : 0, now[LIGHT]};
}
static void load() {
    char line[64];
    FILE *f = fopen(LOOK_FILE, "r");
    while (f && fgets(line, sizeof(line), f))
        for (int k = 0; k < COUNT; k++) {
            const size_t n = strlen(all[k].key);
            const int v = !strncmp(line, all[k].key, n) && line[n] == '=' ? atoi(line + n + 1) : -1;
            if (v >= 0 && v < values(k)) now[k] = v;
        }
    if (f) fclose(f);
    apply();
}
static bool choose(int k, int step) { // the next or the one before; false when it could not be kept
    now[k] = (now[k] + step + values(k)) % values(k);
    apply();
    FILE *f = fopen(LOOK_FILE, "w");
    for (int i = 0; f && i < COUNT; i++) fprintf(f, "%s=%d\n", all[i].key, now[i]);
    return f && fclose(f) == 0;
}
// Which picture lies behind a title: its own, the user's, or none.
static std::string picture(const ui::Game &g) { return now[BACKGROUND] == PLAIN ? "colour" : now[BACKGROUND] == OWN ? "own" : g.id; }
static std::string folder(const ui::Game &g) { return now[BACKGROUND] == PLAIN ? "" : now[BACKGROUND] == OWN ? OWN_PICTURE : g.meta; }
static void arrange(std::vector<ui::Game> &games) {
    if (now[ORDER]) std::sort(games.begin(), games.end(), [](const ui::Game &a, const ui::Game &b) { return strcasecmp(a.name.c_str(), b.name.c_str()) < 0; });
    else sortRecent(games);
}
}
