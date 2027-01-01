// gt5_photo_gpu.h - [photo] what Photo Mode (gt5_photo.cpp) asks of a renderer with a finished picture, for both of them
// (gt5_photo_dx12.cpp, gt5_photo_vk.cpp).
#pragma once
#include <stddef.h>

namespace gt5photogpu {

struct Frame {
    bool accumulate = false;   // this picture is one of the photo's: added in with `weight` (1 / how many so far). A renderer that has
                               // lost the ones before (weight < 1) leaves it out and says so: the average starts again (photo_lost)
    float weight = 1.0f;
    bool preview = false;      // the average so far replaces the picture on the screen
    bool save = false;         // the average is read back
    bool keep = false;         // what this picture shows in the end is kept ...
    bool hold = false;         // ... and shown in the place of this one
    float crop[4] = {0, 0, 0, 0};   // the preview's crop guide in pixels (left, top, right, bottom); all 0: none
};

// The finished photo: rows of red, green, blue, alpha floats in light (not the screen's curve), `pitch` floats from one row to the
// next. Called on a thread of its own; the rows are gone when it returns. (nullptr, 0, 0, 0): it could not be read.
typedef void (*Done)(const float* rgba, unsigned w, unsigned h, size_t pitch);

}  // namespace gt5photogpu
