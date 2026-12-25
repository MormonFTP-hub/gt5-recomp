// what the menu's pages ask the rest of the game for, as its own tests have it (GT5/linux/test_menu_stubs.h)
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
#include "gt5_menu.h"
#include "gt5_settings.h"
#define YES(n) extern "C" int n(void) { return 1; }
#define NO(n)  extern "C" int n(void) { return 0; }
#define ps3_display_aspect stub_display_aspect      // the real ones are linked in
#define ps3_display_picture_shape stub_display_picture_shape
#define ps3_display_wide stub_display_wide
#include "test_menu_stubs.h"
