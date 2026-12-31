// gt5_disccopy.h -- the mark that says "everything is on the hard disk" (gt5_disccopy.cpp; test_disccopy.cpp).
#pragma once
#include <stdio.h>
#include <filesystem>
#include <system_error>

// In the data folder of each game below `games` (hdd0\game\<title>\USRDIR): the mark, and the folder PDIPFS that the first copy
// would have made (mods with streamed files look for it). How many marks were made.
inline unsigned gt5_disccopy_mark(const std::filesystem::path& games)
{
    unsigned made = 0;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(games, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e;
        const std::filesystem::path usr = it->path() / "USRDIR", mark = usr / "installed00.dat";
        if (!std::filesystem::is_directory(usr, e)) continue;
        std::filesystem::create_directory(usr / "PDIPFS", e);
        if (std::filesystem::exists(mark, e)) continue;
#ifdef _WIN32
        FILE* const f = _wfopen(mark.c_str(), L"wb");
#else
        FILE* const f = fopen(mark.c_str(), "wb");
#endif
        if (!f) continue;
        fputs("INSTALLED", f);
        fclose(f);
        made++;
    }
    return made;
}
