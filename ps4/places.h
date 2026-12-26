// The three tabs: Games, Media (Spotify, Netflix, Dcord...) and Homebrew. Where a title belongs is found out from
// its param.sfo, and can be changed by hand (Options > Move to another tab).
#pragma once
#include <map>
#include "discord.h"
#define PLACES "/user/data/ifps5_places.txt" // "CUSA00000=1" a line, later lines win; no number: found out again

enum { GAMES, MEDIA, HOMEBREW, TABS };
static const char *tabName(int t) {
    return t == GAMES ? tr("Games", "Игры") : t == MEDIA ? tr("Media", "Медиа") : tr("Homebrew", "Homebrew");
}
// Made by Sony or sold in its store: PS4 titles, and the PS1, PS2 and PSP ones that are packed for the PS4.
static bool soldId(const std::string &id) {
    for (const char *p : {"CUSA", "SLUS", "SLES", "SLED", "SCUS", "SCES", "SCED", "SLPS", "SLPM", "SLKA", "SCPS", "SCAJ", "SIPS", "PAPX",
                          "ULUS", "ULES", "ULJM", "ULJS", "UCUS", "UCES", "UCJS", "NPUB", "NPEB", "NPUG", "NPEG", "NPUH", "NPEH", "NPUZ", "NPEZ"})
        if (!id.compare(0, 4, p)) return true;
    return false;
}
// "gd" and "gp" are a game and its update; a third letter makes it an app (gde, and once updated gpe or gpn:
// Crunchyroll and Spotify), except O, a PS2 classic.
static bool appCategory(const std::string &c) { return c.size() == 3 && c[0] == 'g' && (c[1] == 'd' || c[1] == 'p') && c[2] != 'O'; }
static int foundPlace(const std::string &id, const std::string &category, const std::string &content) {
    if (id == DCORD_ID) return MEDIA;
    if (soldId(id)) return appCategory(category) ? MEDIA : GAMES;
    if (!id.compare(0, 4, "NPXS") && content.compare(0, 2, "IV")) return MEDIA; // the console's own apps
    return HOMEBREW;
}
static int foundPlace(const ui::Game &g) {
    const std::string sfo = g.meta + "/param.sfo";
    return foundPlace(g.id, sfoGet(sfo, "CATEGORY"), sfoGet(sfo, "CONTENT_ID"));
}
static std::map<std::string, int> loadPlaces() { // the ones chosen by hand
    std::map<std::string, int> out;
    FILE *f = fopen(PLACES, "r");
    char line[64];
    while (f && fgets(line, sizeof(line), f))
        if (strlen(line) >= 10 && line[9] == '=') {
            const std::string id(line, 9);
            const int t = line[10] - '0';
            if (t >= 0 && t < TABS) out[id] = t;
            else out.erase(id);
        }
    if (f) fclose(f);
    return out;
}
static bool savePlace(const std::string &id, int tab) { // tab < 0: found out again
    FILE *f = fopen(PLACES, "a");
    if (!f) return false;
    const bool ok = (tab < 0 ? fprintf(f, "%s=\n", id.c_str()) : fprintf(f, "%s=%d\n", id.c_str(), tab)) > 0;
    return fclose(f) == 0 && ok;
}
