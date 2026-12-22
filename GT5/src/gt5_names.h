// gt5_names.h -- names of this program's own functions, for the log.
#pragma once
#include <stdint.h>
// The name of the function each address lies in (offsets from where the program was loaded), without what the compiler
// adds to it; "" where there is none. Windows: from gt5.map, which the linker writes beside gt5.exe; Linux: from the
// program itself. Reads one or the other through once (some 20 MB). Returns how many it found.
int gt5_names(const uint64_t* at, int n, char (*out)[64]);
