// Shared by the previews: games from a folder of <title id>/{icon0.png,pic1.png,param.sfo}
#pragma once
#include <dirent.h>
#include <stdio.h>
#include <algorithm>
static uint32_t *picture(const std::string &path, int w, int h) { // averaged, like a television would
    int iw, ih, c;
    unsigned char *p = stbi_load(path.c_str(), &iw, &ih, &c, 3);
    if (!p) return 0;
    uint32_t *out = (uint32_t *)malloc((size_t)w * h * 4);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int x0 = x * iw / w, x1 = std::max(x0 + 1, (x + 1) * iw / w), y0 = y * ih / h, y1 = std::max(y0 + 1, (y + 1) * ih / h), n = 0;
            unsigned s[3] = {0, 0, 0};
            for (int j = y0; j < y1; j++)
                for (int i = x0; i < x1; i++, n++)
                    for (int k = 0; k < 3; k++) s[k] += p[(j * iw + i) * 3 + k];
            out[y * w + x] = s[0] / n << 16 | s[1] / n << 8 | s[2] / n;
        }
    stbi_image_free(p);
    return out;
}
static std::string title(const std::string &sfo) {
    FILE *f = fopen(sfo.c_str(), "rb");
    if (!f) return "";
    std::vector<char> b(65536, 0);
    size_t n = fread(b.data(), 1, b.size() - 1, f);
    fclose(f);
    auto u = [&](size_t o) { uint32_t v = 0; if (o + 4 <= n) memcpy(&v, &b[o], 4); return v; };
    for (uint32_t i = 0; i < u(16) && i < 64; i++) {
        size_t k = u(8) + (u(20 + i * 16) & 0xffff), v = u(12) + u(20 + i * 16 + 12);
        if (k < n && v < n && !strcmp(&b[k], "TITLE")) return &b[v];
    }
    return "";
}
static std::vector<ui::Game> loadPreview(const std::string &dir) {
    std::vector<ui::Game> out;
    DIR *d = opendir(dir.c_str());
    while (dirent *e = d ? readdir(d) : 0) {
        std::string id = e->d_name, at = dir + "/" + id;
        if (id.size() != 9) continue;
        uint32_t *icon = picture(at + "/icon0.png", ui::ICON, ui::ICON);
        if (icon) out.push_back({id, title(at + "/param.sfo").empty() ? id : title(at + "/param.sfo"), at, icon});
    }
    if (d) closedir(d);
    std::sort(out.begin(), out.end(), [](const ui::Game &a, const ui::Game &b) { return a.id < b.id; });
    return out;
}
static FT_Face face(const std::string &path) {
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) { fprintf(stderr, "no font %s\n", path.c_str()); exit(1); }
    FT_Face x = new FT_FaceRec();
    int c;
    while ((c = fgetc(f)) != EOF) x->file.push_back((unsigned char)c);
    fclose(f);
    stbtt_InitFont(&x->font, x->file.data(), stbtt_GetFontOffsetForIndex(x->file.data(), 0));
    return x;
}
static void save(const char *path, const uint32_t *fb) {
    std::vector<unsigned char> o((size_t)ui::W * ui::H * 3);
    for (size_t i = 0; i < (size_t)ui::W * ui::H; i++) o[i * 3] = fb[i] >> 16, o[i * 3 + 1] = fb[i] >> 8, o[i * 3 + 2] = fb[i];
    stbi_write_png(path, ui::W, ui::H, 3, o.data(), ui::W * 3);
}
