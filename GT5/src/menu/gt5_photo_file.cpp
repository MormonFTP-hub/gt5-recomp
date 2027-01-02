// gt5_photo_file.cpp - [photo] [plook] a framed copy of a picture (see gt5_photo_file.h). UTF-8.
//
// The framed copy is made on the CPU, row by row as the file is written: the crop is a part of the picture's rows, the border a fill
// around them. Only the caption's box is drawn beforehand, over what lies under it. Windows draws the text itself (GDI, the "Segoe UI"
// font, which brings other scripts' fonts along by itself); elsewhere the menu's own fonts are used, with the reader of font files that
// Dear ImGui brings along.
#include "gt5_menu_win.h"
#include "gt5_photo_file.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <vector>

#ifndef GT5_MENU_IS_SDL
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#else
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#define STBTT_assert(x) ((void)0)
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "imstb_truetype.h"
#ifndef _WIN32
#include <locale.h>
#endif
#endif

namespace gt5photofile {

namespace {

// The shape of a crop, width over height (0 = none).
double crop_aspect(int crop)
{
    switch (crop) {
    case CROP_4_5: return 4.0 / 5.0;
    case CROP_1_1: return 1.0;
    case CROP_3_2: return 3.0 / 2.0;
    case CROP_16_9: return 16.0 / 9.0;
    case CROP_21_9: return 21.0 / 9.0;
    case CROP_9_16: return 9.0 / 16.0;
    default: return 0.0;
    }
}

struct Box { int left, top, right, bottom; };

// A rectangle of the framed picture with the caption in it: rows of red, green, blue.
struct Patch { int x = 0, y = 0; unsigned w = 0, h = 0; std::vector<uint8_t> rgb; };

#ifndef GT5_MENU_IS_SDL
std::wstring wide(const char* s, UINT cp)
{
    const int n = MultiByteToWideChar(cp, cp == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0, s, -1, nullptr, 0);
    if (n <= 1) return std::wstring();
    std::wstring w((size_t)n - 1, L'\0');
    MultiByteToWideChar(cp, 0, s, -1, &w[0], n);
    return w;
}
std::string utf8(const std::wstring& w)
{
    const int n = w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s((size_t)(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
// settings.bat is UTF-8 (the launcher and the menu write it so); a line typed in another code page by hand is read in Windows' own, as
// the screenshot folder's name is.
std::string clean(const char* s) { const std::wstring w = wide(s, CP_UTF8); return utf8(w.empty() ? wide(s, CP_ACP) : w); }

// The date (and time) a picture was taken, in the player's own way of writing dates.
std::string date_text(const std::tm& when)
{
    SYSTEMTIME t = {};
    t.wYear = (WORD)(when.tm_year + 1900); t.wMonth = (WORD)(when.tm_mon + 1); t.wDay = (WORD)when.tm_mday; t.wDayOfWeek = (WORD)when.tm_wday;
    t.wHour = (WORD)when.tm_hour; t.wMinute = (WORD)when.tm_min; t.wSecond = (WORD)when.tm_sec;
    wchar_t d[96] = L"", tm[48] = L"";
    if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &t, L"d MMMM yyyy", d, 96, nullptr)) swprintf(d, 96, L"%04u-%02u-%02u", t.wYear, t.wMonth, t.wDay);
    if (!GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &t, nullptr, tm, 48)) swprintf(tm, 48, L"%02u:%02u", t.wHour, t.wMinute);
    return utf8(std::wstring(d) + L"  " + tm);
}

// One line of text in a box of the patch (b: in its own pixels), by GDI. shadow: a dark copy `step` down and right first (text over the
// picture itself).
void draw_text(Patch* p, const std::string& text, int height_px, Box b, bool right, const uint8_t* rgb, int step, bool heavy)
{
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = (LONG)p->w;
    bi.bmiHeader.biHeight = -(LONG)p->h;        // top-down, as the rows are
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (!dc || !bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        if (dc) DeleteDC(dc);
        return;
    }
    const size_t n = (size_t)p->w * p->h;
    uint8_t* q = (uint8_t*)bits; uint8_t* d = p->rgb.data();
    for (size_t i = 0; i < n; i++) { q[i * 4] = d[i * 3 + 2]; q[i * 4 + 1] = d[i * 3 + 1]; q[i * 4 + 2] = d[i * 3]; q[i * 4 + 3] = 0; }
    HGDIOBJ old_bmp = SelectObject(dc, bmp);
    HFONT font = CreateFontW(-height_px, 0, 0, 0, heavy ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HGDIOBJ old_font = font ? SelectObject(dc, font) : nullptr;
    SetBkMode(dc, TRANSPARENT);
    const UINT fmt = (right ? DT_RIGHT : DT_LEFT) | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS;
    const std::wstring w = wide(text.c_str(), CP_UTF8);
    RECT box = { b.left, b.top, b.right, b.bottom };
    if (step) {
        RECT sb = box;
        OffsetRect(&sb, step, step);
        SetTextColor(dc, RGB(0, 0, 0));
        DrawTextW(dc, w.c_str(), (int)w.size(), &sb, fmt);
    }
    SetTextColor(dc, RGB(rgb[0], rgb[1], rgb[2]));
    DrawTextW(dc, w.c_str(), (int)w.size(), &box, fmt);
    GdiFlush();
    for (size_t i = 0; i < n; i++) { d[i * 3] = q[i * 4 + 2]; d[i * 3 + 1] = q[i * 4 + 1]; d[i * 3 + 2] = q[i * 4]; }
    if (old_font) SelectObject(dc, old_font);
    if (font) DeleteObject(font);
    SelectObject(dc, old_bmp);
    DeleteObject(bmp);
    DeleteDC(dc);
}
#else
std::string clean(const char* s) { return s; }

std::string date_text(const std::tm& when)
{
    char b[128] = "";
#ifndef _WIN32
    const locale_t own = newlocale(LC_TIME_MASK, "", (locale_t)0);
    if (own) { strftime_l(b, sizeof b, "%d %B %Y  %H:%M", &when, own); freelocale(own); }
#endif
    if (!b[0]) strftime(b, sizeof b, "%d %B %Y  %H:%M", &when);
    return b[0] == '0' ? b + 1 : b;
}

// The menu's fonts, opened as letters need them.
struct Fonts {
    struct One { bool tried = false, ok = false; void* data = nullptr; size_t size = 0; stbtt_fontinfo f = {}; float scale = 0.0f; } one[4];
    int which[4]; float px;
    Fonts(bool heavy, int height_px) : which{ heavy ? 4 : 0, 0, 2, 3 }, px((float)height_px) {}
    ~Fonts() { for (One& o : one) if (o.data) gt5mw::font_close(o.data, o.size); }
    bool open(int i)
    {
        One& o = one[i];
        int face = 0;
        if (o.tried) return o.ok;
        o.tried = true;
        if (!gt5mw::font_open(which[i], &o.data, &o.size, &face)) { o.data = nullptr; return false; }
        const int at = stbtt_GetFontOffsetForIndex((const unsigned char*)o.data, face);
        o.ok = at >= 0 && stbtt_InitFont(&o.f, (const unsigned char*)o.data, at);
        if (o.ok) o.scale = stbtt_ScaleForMappingEmToPixels(&o.f, px);
        return o.ok;
    }
    int of(int letter, int* glyph)               // the first font that has the letter; else the first there is
    {
        int any = -1;
        for (int i = 0; i < 4; i++) {
            if (!open(i)) continue;
            if (any < 0) any = i;
            if ((*glyph = stbtt_FindGlyphIndex(&one[i].f, letter)) != 0) return i;
        }
        *glyph = 0;
        return any;
    }
};

std::vector<int> letters(const std::string& s)
{
    std::vector<int> v;
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i++];
        int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0, u = more == 3 ? c & 7 : more == 2 ? c & 15 : more ? c & 31 : c;
        while (more-- > 0 && i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) u = u << 6 | ((unsigned char)s[i++] & 63);
        v.push_back(u);
    }
    return v;
}

void draw_text(Patch* p, const std::string& text, int height_px, Box b, bool right, const uint8_t* rgb, int step, bool heavy)
{
    Fonts fonts(heavy, height_px);
    struct Put { int font, glyph; float x; };
    std::vector<int> say = letters(text);
    std::vector<Put> line;
    float width = 0.0f;
    const auto lay = [&] {
        line.clear(); width = 0.0f;
        for (size_t i = 0; i < say.size(); i++) {
            int g = 0, adv = 0, lsb = 0;
            const int f = fonts.of(say[i], &g);
            if (f < 0) return;
            const auto& o = fonts.one[f];
            if (!line.empty() && line.back().font == f) width += o.scale * (float)stbtt_GetGlyphKernAdvance(&o.f, line.back().glyph, g);
            stbtt_GetGlyphHMetrics(&o.f, g, &adv, &lsb);
            line.push_back({ f, g, width });
            width += o.scale * (float)adv;
        }
    };
    lay();
    for (bool cut = false; width > (float)(b.right - b.left) && say.size() > 1; cut = true, lay()) {   // too long: as much as fits, and dots
        if (cut) say.pop_back();
        say.back() = 0x2026;
    }
    if (line.empty()) return;
    int up = 0, down = 0, gap = 0;
    const auto& first = fonts.one[line[0].font];
    stbtt_GetFontVMetrics(&first.f, &up, &down, &gap);
    const float x0 = right ? (float)b.right - width : (float)b.left;
    const float base = (float)(b.top + b.bottom) * 0.5f + (float)(up + down) * first.scale * 0.5f;
    for (int pass = step ? 0 : 1; pass < 2; pass++)
        for (const Put& l : line) {
            const auto& o = fonts.one[l.font];
            const float x = x0 + l.x + (pass ? 0.0f : (float)step), y = (float)(int)(base + 0.5f) + (pass ? 0.0f : (float)step);
            int ix0, iy0, ix1, iy1;
            const float sub = x - (float)(int)x;
            stbtt_GetGlyphBitmapBoxSubpixel(&o.f, l.glyph, o.scale, o.scale, sub, 0.0f, &ix0, &iy0, &ix1, &iy1);
            const int w = ix1 - ix0, h = iy1 - iy0;
            if (w <= 0 || h <= 0) continue;
            std::vector<uint8_t> a((size_t)w * (size_t)h);
            stbtt_MakeGlyphBitmapSubpixel(&o.f, a.data(), w, h, w, o.scale, o.scale, sub, 0.0f, l.glyph);
            for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
                const int px = (int)x + ix0 + i, py = (int)y + iy0 + j, v = a[(size_t)j * (size_t)w + (size_t)i];
                if (!v || px < 0 || py < 0 || px >= (int)p->w || py >= (int)p->h) continue;
                uint8_t* d = &p->rgb[((size_t)py * p->w + (size_t)px) * 3];
                for (int c = 0; c < 3; c++) d[c] = (uint8_t)((d[c] * (255 - v) + (pass ? rgb[c] : 0) * v + 127) / 255);
            }
        }
}
#endif

}  // namespace

bool look_from_settings(const char* crop, const char* border, const char* caption, Look* out)
{
    static const struct { const char* v; int c; } kCrops[] = {
        { "4:5", CROP_4_5 }, { "1:1", CROP_1_1 }, { "3:2", CROP_3_2 }, { "16:9", CROP_16_9 }, { "21:9", CROP_21_9 }, { "9:16", CROP_9_16 },
    };
    static const struct { const char* v; int b; } kBorders[] = { { "white", BORDER_WHITE }, { "black", BORDER_BLACK }, { "gallery", BORDER_GALLERY } };
    *out = Look();
    for (const auto& c : kCrops) if (crop && !strcmp(crop, c.v)) out->crop = c.c;
    for (const auto& b : kBorders) if (border && !_stricmp(border, b.v)) out->border = b.b;
    while (caption && *caption == ' ') caption++;
    if (caption && !_stricmp(caption, "date")) out->caption_date = true;
    else if (caption && *caption) out->caption = clean(caption);
    return out->any();
}

void crop_rect(int crop, unsigned w, unsigned h, unsigned* x, unsigned* y, unsigned* cw, unsigned* ch)
{
    *x = *y = 0; *cw = w; *ch = h;
    const double a = crop_aspect(crop);
    if (a <= 0.0 || !w || !h) return;
    unsigned nw = w, nh = h;
    if ((double)w / h > a) nw = (unsigned)(h * a + 0.5);
    else nh = (unsigned)(w / a + 0.5);
    nw = std::min(std::max(nw, 1u), w); nh = std::min(std::max(nh, 1u), h);
    *x = (w - nw) / 2; *y = (h - nh) / 2; *cw = nw; *ch = nh;
}

std::string caption_text(const Look& look, const std::tm& when)
{
    if (look.caption_date) return date_text(when);
    std::string t = look.caption;
    for (size_t at; (at = t.find("{date}")) != std::string::npos;) t.replace(at, 6, date_text(when));
    return t;
}

bool frame(const Look& look, const Picture& pic, const std::tm& when, Picture* out)
{
    if (!pic.w || !pic.h || !pic.row || !out) return false;
    unsigned cx, cy, cw, ch;
    crop_rect(look.crop, pic.w, pic.h, &cx, &cy, &cw, &ch);
    const std::string text = caption_text(look, when);
    const unsigned long_side = cw > ch ? cw : ch, short_side = cw < ch ? cw : ch;
    // The border around the picture, and where the caption goes: in the border's bottom (made taller for it), or on the picture itself
    // in its bottom right corner when there is no border.
    unsigned side = 0, top = 0, bottom = 0;
    int text_px = (int)(short_side * 0.028 + 0.5);
    if (text_px < 12) text_px = 12;
    uint8_t fill = 0, ink = 255;
    switch (look.border) {
    case BORDER_WHITE:
    case BORDER_BLACK:
        side = top = bottom = (unsigned)(long_side * 0.025 + 0.5);
        if (!text.empty()) bottom = side + (unsigned)(text_px * 1.9);
        fill = look.border == BORDER_WHITE ? 255 : 0;
        ink = look.border == BORDER_WHITE ? 60 : 225;
        break;
    case BORDER_GALLERY:   // a print on a white mat: wide margins, the caption small and dark in the deeper bottom
        side = top = (unsigned)(long_side * 0.05 + 0.5);
        bottom = side * 3;
        fill = 246; ink = 70;
        break;
    default:
        break;
    }
    const unsigned W = cw + 2 * side, H = ch + top + bottom;
    const auto under = [=, &pic](unsigned y, uint8_t* rgb) {
        memset(rgb, fill, (size_t)W * 3);
        if (y < top || y >= top + ch) return;
        std::vector<uint8_t> row((size_t)pic.w * 3);
        pic.row(y - top + cy, row.data());
        memcpy(rgb + (size_t)side * 3, &row[(size_t)cx * 3], (size_t)cw * 3);
    };
    const auto patch = std::make_shared<Patch>();
    if (!text.empty()) {
        Box b;
        const int l = (int)side, r = (int)(side + cw), foot = (int)(top + ch);
        bool heavy = false, right = true;
        int step = 0;
        if (look.border == BORDER_NONE) {
            b = { l + text_px, foot - (int)(text_px * 2.2) - text_px / 2, r - text_px, foot - text_px / 2 };
            ink = 245; heavy = true;
            step = text_px / 14 > 1 ? text_px / 14 : 1;
        } else if (look.border == BORDER_GALLERY) { b = { l, foot, r, (int)H }; text_px = (int)(text_px * 1.05); right = false; }
        else b = { l, foot, r, (int)H - (int)side / 2 };
        patch->x = std::max(0, b.left); patch->y = std::max(0, b.top);
        const int x1 = std::min((int)W, b.right + step), y1 = std::min((int)H, b.bottom + step);
        if (x1 > patch->x && y1 > patch->y) {
            patch->w = (unsigned)(x1 - patch->x); patch->h = (unsigned)(y1 - patch->y);
            patch->rgb.resize((size_t)patch->w * patch->h * 3);
            std::vector<uint8_t> row((size_t)W * 3);
            for (unsigned y = 0; y < patch->h; y++) {
                under((unsigned)patch->y + y, row.data());
                memcpy(&patch->rgb[(size_t)y * patch->w * 3], &row[(size_t)patch->x * 3], (size_t)patch->w * 3);
            }
            const uint8_t rgb[3] = { ink, ink, ink };
            draw_text(patch.get(), text, text_px, { b.left - patch->x, b.top - patch->y, b.right - patch->x, b.bottom - patch->y }, right, rgb, step, heavy);
        }
    }
    out->w = W; out->h = H;
    out->row = [under, patch](unsigned y, uint8_t* rgb) {
        under(y, rgb);
        const unsigned k = y - (unsigned)patch->y;
        if (k < patch->h) memcpy(rgb + (size_t)patch->x * 3, &patch->rgb[(size_t)k * patch->w * 3], (size_t)patch->w * 3);
    };
    return true;
}

bool write_framed(const std::filesystem::path& original, const Look& look, const Picture& pic, const std::tm& when, std::filesystem::path* out)
{
    Picture f;
    if (!look.any() || !frame(look, pic, when, &f)) return false;
    std::error_code ec;
    std::filesystem::path file;
    for (int n = 1; n < 100; n++) {
        char tail[32];
        snprintf(tail, sizeof tail, n == 1 ? "_framed.png" : "_framed_%d.png", n);
        file = original.parent_path() / original.stem();
        file += tail;
        if (!std::filesystem::exists(file, ec)) break;
        file.clear();
    }
    if (file.empty() || !gt5png::write8(file, f.w, f.h, f.row)) return false;
    if (out) *out = file;
    return true;
}

}  // namespace gt5photofile
