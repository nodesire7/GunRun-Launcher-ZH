// SPDX-License-Identifier: GPL-3.0-only
// Simplified Chinese build of GunRun's recomp::i18n::Tr and text::Canvas::Chars.
// See lib/neogecomp/recomp-common/{text,i18n}.h (Tommy McLeroy).
#include <stdint.h>
#include <stddef.h>

struct Catalog {
    unsigned count;
    unsigned glyphs;
    unsigned short index[65536];
    struct Pair { unsigned english, translated; } entries[1];
};
extern "C" __attribute__((section(".zh"))) Catalog zh = {};
struct Canvas { uint32_t *pixels; int width, height; };
struct Color { uint8_t r,g,b,a; };

extern "C" const char *menuText(const char *s) {
    if (!s || !*s) return s;
    const auto *base = reinterpret_cast<const char *>(&zh);
    unsigned lo = 0, hi = zh.count;
    while (lo < hi) {
        const unsigned mid = (lo + hi) / 2;
        const auto &entry = zh.entries[mid];
        const auto *a = reinterpret_cast<const unsigned char *>(s);
        const auto *b = reinterpret_cast<const unsigned char *>(base + entry.english);
        while (*a && *a == *b) { ++a; ++b; }
        if (*a == *b) return base + entry.translated;
        if (*a < *b) hi = mid;
        else lo = mid + 1;
    }
    return s;
}

// The menu measures 6x10 cells and wraps at codepoint boundaries. Han characters
// occupy two cells, with a zero-width space as the second cell for layout.
extern "C" void menuChars(const Canvas *out, float x, float y, float dot,
                          const char *text, size_t n, Color ink) {
    if (!out || !out->pixels || !text || dot < 1) return;
    const unsigned scale = (unsigned)dot;
    const unsigned raster = scale > 4 ? 4 : scale;
    const int stride = 12 * raster;
    const unsigned skip = raster == 1 ? 0 : raster == 2 ? 120 : raster == 3 ? 600 : 1680;
    const auto *atlas = reinterpret_cast<const uint8_t *>(&zh) + zh.glyphs;
    const auto *s = reinterpret_cast<const uint8_t *>(text);
    int left = (int)x, top = (int)y - (int)scale;
    for (size_t i = 0; i < n; ) {
        unsigned cp = s[i++];
        if (cp >= 128) {
            int k = cp >= 240 ? 3 : cp >= 224 ? 2 : 1;
            cp &= 127 >> (k + 1);
            while (k-- && i < n && (s[i] & 192) == 128)
                cp = cp * 64 + (s[i++] & 63);
        }
        if (cp == 0x200b) continue;
        unsigned glyph = cp < 65536 ? zh.index[cp] : 0;
        if (!glyph) glyph = zh.index['?'];
        const uint8_t *p = atlas + (glyph - 1) * 3600 + skip;
        const int advance = (cp >= 0x3000 ? 12 : 6) * scale;
        for (int row = 0; row < int(10 * scale); ++row) {
            if (top + row < 0 || top + row >= out->height) continue;
            auto *line = out->pixels + (size_t)(top + row) * out->width;
            const auto *src = p + (row * raster / scale) * stride;
            for (int col = 0; col < advance; ++col) {
                if (left + col < 0 || left + col >= out->width) continue;
                const unsigned a = src[col * raster / scale] * ink.a / 255;
                if (!a) continue;
                const uint32_t old = line[left + col];
                const unsigned r = ((old & 255) * (255 - a) + ink.r * a) / 255;
                const unsigned g = (((old >> 8) & 255) * (255 - a) + ink.g * a) / 255;
                const unsigned b = (((old >> 16) & 255) * (255 - a) + ink.b * a) / 255;
                line[left + col] = 0xff000000u | (b << 16) | (g << 8) | r;
            }
        }
        left += advance;
    }
}
