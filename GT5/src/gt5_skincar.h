// gt5_skincar.h - what a PC gets of the sharper pictures (gt5_skincar.cpp), as a plain function a test can ask alone.
#pragma once
#include <string.h>

namespace skincar {

struct Choice {
    int make = 0;            // new pictures are drawn at this many times the size, 0: none at all
    unsigned room = 0;       // MB of the card for all of them
    bool rest = false;       // nothing is drawn while a race is being driven
};

// setting: GT5_SHARP_CARS ("" by itself, "0" off, "2", "4"). low: the picture settings are at Low. mb, shared: the card (rsx_card_known).
inline Choice choose(const char* setting, bool low, unsigned mb, bool shared, unsigned threads)
{
    Choice c;
    const bool two = !strcmp(setting, "2"), four = !strcmp(setting, "4");
    if (!strcmp(setting, "0") || (!two && !four && low)) return c;
    c.rest = threads != 0 && threads <= 4;
    if (shared) { c.make = 2; c.room = 128; }
    else if (mb >= 5500) { c.make = c.rest ? 2 : 4; c.room = mb / 8 < 1536 ? mb / 8 : 1536; }
    else { c.make = 2; c.room = mb >= 3500 ? 256 : mb >= 1900 ? 96 : 48; }
    if (two) c.make = 2;
    if (four) { c.make = 4; if (c.room < 256) c.room = 256; }
    return c;
}

} // namespace skincar
