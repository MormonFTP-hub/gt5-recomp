// gt5_openroof.cpp - open roofs: convertibles the game races with their roof on, though its garage has them open.
//
// GT5_OPEN_ROOFS=<numbers of car models> (the launcher's Mods page). A race reads car/race/<number>, the car with its roof on; the garage
// shows car/hq/<number>, open and too big for a race. scripts/open_roof.py makes one race file out of the two. That takes a minute or
// two a car, about 250 MB and those two files, so it is done beside the game, once (gt5_convert.h); the car has it from the next start.
//
// gt5_modfiles.cpp asks here at the game's first file of the car database, as for cars of the player's own, and hands the finished file to
// the game in place of its own. A mod with a file of its own for that car stays in charge. The number is a body: whoever drives it, the
// opponents too, has it open. The view from the driver's seat is another file and keeps its roof. It is how a car looks and nothing else,
// so it is no mod for LAN play and parties. Nothing of GT5\openroofs is to be shared: it is made of the player's own copy of the game.
#include <stdio.h>
#include <stdlib.h>

#include "gt5_openroof.h"

extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h

namespace {

const char kDir[] = "openroofs", kScript[] = "scripts/open_roof.py";
std::vector<openroof::Job> s_jobs;

bool env_on(const char* n) { const char* v = getenv(n); return v && atoi(v) != 0; }

const std::vector<std::string>& cars()
{
    static const std::vector<std::string> all = [] {
        std::vector<std::string> other, on;
        std::error_code ec;                                       // what a conversion cut short left of the game's files, also of a car no longer chosen
        for (std::filesystem::directory_iterator i(kDir, ec), end; !ec && i != end; i.increment(ec)) { std::error_code e; std::filesystem::remove_all(i->path() / "game", e); }
        if (!env_on("GT5_COLLECT")) on = openroof::chosen(getenv("GT5_OPEN_ROOFS"), &other);     // that pass only reads the game's files
        for (const std::string& s : other) fprintf(stderr, "[openroof] %s: no car with an open roof has this number\n", s.c_str());
        if (!on.empty() && !gt5_ppu_hook_in_build("modfile_alias", nullptr, nullptr)) {
            fprintf(stderr, "[openroof] no open roofs: this build can't hand the game other files\n");
            on.clear();
        }
        return on;
    }();
    return all;
}

void make_all(const std::vector<openroof::Job>& all)
{
    size_t good = 0;
    for (const openroof::Job& j : all) good += openroof::make(kDir, j, gt5convert::python_path(), kScript);
    if (good && good < all.size()) gt5_menu_notice(2, "Open roofs are ready for the next start, but not all. The reason is in GT5\\openroofs", "部分敞篷已完成，下次启动生效。其余的原因在 GT5\\openroofs 中", 8000);
    else if (good) gt5_menu_notice(2, "The open roofs are ready. The cars have them from the next start", "敞篷已完成。下次启动游戏时生效", 6000);
    else gt5_menu_notice(2, "An open roof could not be made. The reason is in GT5\\openroofs", "无法制作敞篷。原因在 GT5\\openroofs 中", 6000);
}

}  // namespace

bool gt5_openroof_on() { return !cars().empty(); }

// Once, before the game has any of these files. release: which one the game is. theirs: the finished files, by the path the game asks for.
void gt5_openroof_make(const std::string& release, const openroof::Load& load, const openroof::Taken& taken, std::map<std::string, std::filesystem::path>* theirs)
{
    std::vector<uint8_t> script;
    if (!gt5convert::read_file(kScript, &script)) { fprintf(stderr, "[openroof] no open roofs: GT5\\%s is missing\n", kScript); return; }
    const size_t before = theirs->size();
    s_jobs = openroof::sort_out(kDir, cars(), gt5convert::stamp_of(script, release), env_on("GT5_LISTS"), load, taken, theirs);     // GT5_LISTS: the launcher wants the lists, this start is over at once
    fprintf(stderr, "[openroof] %zu car(s) with their roof open, %zu to be made\n", theirs->size() - before, s_jobs.size());
}

// The finished files are where the game finds them: now the others are made, after the player's own cars (gt5_owncar_ready).
void gt5_openroof_ready()
{
    if (!s_jobs.empty()) gt5convert::add([jobs = std::move(s_jobs)] { make_all(jobs); });
}
