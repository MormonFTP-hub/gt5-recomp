// gt5_shot_file.cpp - [shot] a screenshot's file (see gt5_shot_file.h).
#include "gt5_menu_win.h"
#include "gt5_shot_file.h"
#include "gt5_photo.h"   // [photo] the framed copy
#include "gt5_png.h"

#include <cstdio>

namespace gt5shot {

std::string utf8(const std::filesystem::path& p)
{
#ifdef _WIN32
    const std::wstring& w = p.native();      // (u8string() throws for a name that is no proper UTF-16)
    const int n = w.empty() ? 0 : WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string out((size_t)(n > 0 ? n : 0), '\0');
    if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), out.data(), n, nullptr, nullptr);
    return out;
#else
    return p.native();
#endif
}

std::tm now()
{
    const time_t t = time(nullptr);
    std::tm v = {};
#ifdef _WIN32
    localtime_s(&v, &t);
#else
    localtime_r(&t, &v);
#endif
    return v;
}

bool free_name(const std::filesystem::path& folder, const std::tm& when, const char* suffix, std::filesystem::path* out)
{
    std::error_code ec;
    std::filesystem::create_directories(folder, ec);
    if (!std::filesystem::is_directory(folder, ec)) return false;
    char stem[64];
    strftime(stem, sizeof stem, "GT5_%Y-%m-%d_%H-%M-%S", &when);
    for (int n = 1; n < 1000; n++) {
        char name[96];
        if (n == 1) snprintf(name, sizeof name, "%s%s.png", stem, suffix);
        else        snprintf(name, sizeof name, "%s%s_%d.png", stem, suffix, n);
        const auto p = folder / name;
        if (!std::filesystem::exists(p, ec)) { *out = p; return true; }
    }
    return false;
}

static void finish_or_throw(const uint8_t* bgr, unsigned w, unsigned h, const std::filesystem::path& folder, void (*done)(const char* name))
{
    std::filesystem::path file;
    // rows of blue, green, red bytes (no alpha: what the window's picture has there means nothing)
    const bool ok = bgr && free_name(folder, now(), "", &file) && gt5png::write8(file, w, h, [=](unsigned y, uint8_t* rgb) {
        const uint8_t* p = bgr + (size_t)y * w * 3;
        for (size_t i = 0; i < (size_t)w * 3; i += 3) { rgb[i] = p[i + 2]; rgb[i + 1] = p[i + 1]; rgb[i + 2] = p[i]; }
    });
    if (ok) {
        fprintf(stderr, "[shot] %s (%ux%u)\n", utf8(file).c_str(), w, h);
        gt5m::photo_shot_framed(file, bgr, w, h);   // [photo] a crop, border or caption chosen: a copy with it
    } else fprintf(stderr, "[shot] the picture could not be written to %s\n", utf8(folder).c_str());
    if (done) {
        const std::string name = ok ? utf8(file.filename()) : std::string();
        done(ok ? name.c_str() : nullptr);
    }
}

void finish(const uint8_t* bgr, unsigned w, unsigned h, const std::filesystem::path& folder, void (*done)(const char* name))
{
    try { finish_or_throw(bgr, w, h, folder, done); }
    catch (const std::exception& e) {            // on a thread of its own: past here the game would end
        fprintf(stderr, "[shot] the picture could not be written: %s\n", e.what());
        if (done) done(nullptr);
    }
}

}  // namespace gt5shot
