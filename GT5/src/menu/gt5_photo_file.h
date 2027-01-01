// gt5_photo_file.h - [photo] [plook] a framed copy of any picture (a crop to another shape, a border, a caption), always as a file of
// its own beside the original, which is never changed: for Photo Mode's photo and the screenshot key's picture (gt5_photo.cpp).
// Nothing here knows the menu or the GPU, so a small test program can write pictures with it.
#pragma once
#include <stdint.h>
#include <ctime>
#include <filesystem>
#include <string>
#include "gt5_png.h"

namespace gt5photofile {

enum Crop { CROP_NONE = 0, CROP_4_5, CROP_1_1, CROP_3_2, CROP_16_9, CROP_21_9, CROP_9_16 };
enum Border { BORDER_NONE = 0, BORDER_WHITE, BORDER_BLACK, BORDER_GALLERY };

struct Look {
    int crop = CROP_NONE;
    int border = BORDER_NONE;
    bool caption_date = false;   // the date and time the picture was taken
    std::string caption;         // the player's own text (UTF-8); {date} in it becomes the date
    bool any() const { return crop != CROP_NONE || border != BORDER_NONE || caption_date || !caption.empty(); }
};

// GT5_PHOTO_CROP ("", 4:5, 1:1, 3:2, 16:9, 21:9, 9:16), GT5_PHOTO_BORDER ("", white, black, gallery) and
// GT5_PHOTO_CAPTION ("" none, "date": the date and time the picture was taken, anything else: that text (UTF-8),
// with {date} in it replaced by the date) as a look. True: something is chosen, so a framed copy is written.
bool look_from_settings(const char* crop, const char* border, const char* caption, Look* out);

// The part of a w x h picture a crop keeps: the largest rectangle of that shape, in the middle.
void crop_rect(int crop, unsigned w, unsigned h, unsigned* x, unsigned* y, unsigned* cw, unsigned* ch);

// The caption's text (UTF-8) for a picture taken at `when` ("" when there is none).
std::string caption_text(const Look& look, const std::tm& when);

// A picture as its rows: red, green, blue bytes, asked for from several threads at once.
struct Picture { unsigned w = 0, h = 0; gt5png::Row8 row; };

// The framed picture, made as its rows are asked for: they read pic's, which has to stay that long.
bool frame(const Look& look, const Picture& pic, const std::tm& when, Picture* out);

// The framed copy as a file: <original's name>_framed.png beside it, never over an existing one. `when`: the time the picture was
// taken. True: written, its path in *out.
bool write_framed(const std::filesystem::path& original, const Look& look, const Picture& pic, const std::tm& when, std::filesystem::path* out);

}  // namespace gt5photofile
