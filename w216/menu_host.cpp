// what the menu's pages ask the rest of the game for, as its own tests have it (GT5/linux/test_menu_stubs.h)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <string>
#include <vector>
#include "gt5_menu.h"
#include "gt5_settings.h"
#define YES(n) extern "C" int n(void) { return 1; }
#define NO(n)  extern "C" int n(void) { return 0; }
#include "test_menu_stubs.h"
