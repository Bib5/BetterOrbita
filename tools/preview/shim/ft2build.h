// The part of FreeType that ps4/ui.h uses, on top of stb_truetype: only for the preview on a computer.
#pragma once
#include <math.h>
#include <stdlib.h>
#include <vector>
#include "stb_truetype.h"
#define FT_FREETYPE_H "ft2build.h"
#define FT_LOAD_RENDER 4
#define FT_LOAD_NO_HINTING 2
struct FT_Bitmap { int width, rows, pitch; unsigned char *buffer; };
struct FT_Vector { long x, y; };
struct FT_GlyphSlotRec { int bitmap_left, bitmap_top; FT_Bitmap bitmap; FT_Vector advance; };
typedef FT_GlyphSlotRec *FT_GlyphSlot;
struct FT_FaceRec { FT_GlyphSlot glyph; stbtt_fontinfo font; float scale; std::vector<unsigned char> file, pixels; FT_GlyphSlotRec slot; };
typedef FT_FaceRec *FT_Face;
static int FT_Set_Pixel_Sizes(FT_Face f, int, int size) { f->scale = stbtt_ScaleForMappingEmToPixels(&f->font, size); return 0; }
static int FT_Get_Char_Index(FT_Face f, unsigned long ch) { return stbtt_FindGlyphIndex(&f->font, (int)ch); }
static int FT_Load_Char(FT_Face f, unsigned long ch, int) {
    int g = stbtt_FindGlyphIndex(&f->font, (int)ch), advance, left, x0, y0, x1, y1;
    stbtt_GetGlyphHMetrics(&f->font, g, &advance, &left);
    stbtt_GetGlyphBitmapBox(&f->font, g, f->scale, f->scale, &x0, &y0, &x1, &y1);
    FT_GlyphSlot s = f->glyph = &f->slot;
    int w = x1 - x0, h = y1 - y0;
    f->pixels.assign((size_t)(w * h) + 1, 0);
    if (w > 0 && h > 0) stbtt_MakeGlyphBitmap(&f->font, f->pixels.data(), w, h, w, f->scale, f->scale, g);
    *s = {x0, -y0, {w, h, w, f->pixels.data()}, {lroundf(advance * f->scale) * 64, 0}};
    return 0;
}
