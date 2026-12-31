// gt5_owncar.cpp - cars of the player's own: a folder in GT5\mods with a car.txt is a car of the game, beside the game's.
//
// gt5_owncar.h has the rules for the car database, gt5_owncar_save.h those for the save; this is what they need from the PC and the
// game: which folders are cars, the numbers they had (GT5\owncars\known.txt), and the moment. gt5_modfiles.cpp is the way in: at the
// first file of the car database (or of the dealership) that the game loads, it asks gt5_owncar_make() for the changed files, and
// from then on the game gets those in place of its own; a file of an own car that isn't there (its model, its pictures) is the
// donor's (gt5_owncar_path); the pages' texts get the makers and descriptions (gt5_owncar_texts). The save goes through save_look().
//
// What else a car's folder can have: thumb.png and badge.png (gt5_owncar_pic.h), files\<path as in the game's volume> made for the
// game already, and body.glb, a model that scripts\car_model.py makes into the game's files. That takes a while and some of the game's
// own files, so it is done beside the game, once for each change: the car has its donor's body until the next start.
// GT5\owncars\<id>: the finished model, made.txt (what it was made from) or why.txt (why it could not be). Nothing in it is to be shared.
//
// With no car.txt there and no car known from before, gt5_owncar_on() is 0 and the game runs as without this file. The same in LAN
// play and with shared ghosts (the others don't have the car), and where this build can't hand the game other files or the system has
// no SQLite (the save could not be kept free of numbers the game doesn't have).
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif !defined(__ANDROID__)
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

#include "gt5_modjson.h"
#include "gt5_owncar.h"
#include "gt5_owncar_pic.h"
#include "gt5_owncar_save.h"

extern "C" int gt5_ppu_hook_in_build(const char* name, unsigned* addr, int* how);   // gt5_carstats.cpp
extern "C" void gt5_modfiles_sound(unsigned id);                                    // gt5_modfiles.cpp
extern "C" void gt5_menu_notice(int id, const char* en, const char* zh, unsigned ms);   // runtime/settings/gt5_menu.h
typedef struct { char name[13]; unsigned char* data; size_t n; } ps3_savedata_file;     // runtime libs/system/savedata_swap.h
typedef int (*ps3_savedata_look_fn)(const char* dir_name, const char* folder, int saving, ps3_savedata_file* out, int room);
extern "C" void ps3_savedata_look(ps3_savedata_look_fn fn);

namespace {

using owncar::Bytes;
using owncar::Car;

const char kDir[] = "owncars", kKnown[] = "known.txt";
const size_t kPart = 2u << 20;                                    // a save's file of the game is never longer

std::once_flag s_once;
bool s_on;
std::vector<Car> s_cars;                                          // fixed once made
std::map<std::string, std::filesystem::path> s_folder;            // id -> the mod's folder
owncar::Register s_known;
std::map<std::string, std::map<std::string, std::string>> s_texts;       // page -> key -> text
std::atomic<bool> s_made;

bool read_file(const std::filesystem::path& p, Bytes* o)
{
#ifdef _WIN32
    FILE* const f = _wfopen(p.c_str(), L"rb");
#else
    FILE* const f = fopen(p.c_str(), "rb");
#endif
    if (!f) return false;
    o->clear();
    uint8_t b[16384];
    for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) o->insert(o->end(), b, b + n);
    const bool ok = !ferror(f);
    fclose(f);
    return ok;
}
std::string text_of(const std::filesystem::path& p) { Bytes b; return read_file(p, &b) ? std::string(b.begin(), b.end()) : ""; }

bool env_on(const char* n) { const char* v = getenv(n); return v && atoi(v) != 0; }

// The folders that are cars and are on, and the cars known from before.
void look_for_cars()
{
    if (env_on("GT5_COLLECT")) return;                            // the pass that only reads the game's files
    std::error_code ec;
    // What a conversion cut short left of the game's own files. The game runs once, so nobody is at them now.
    for (std::filesystem::directory_iterator i(kDir, ec), end; !ec && i != end; i.increment(ec)) { std::error_code e; if (i->is_directory(e) && !e) std::filesystem::remove_all(i->path() / "game", e); }
    ec.clear();
    size_t off = 0;
    for (const auto& f : gt5mod::mod_folders()) {
        if (!std::filesystem::is_regular_file(f / "car.txt", ec)) continue;
        const std::string folder = gt5mod::name_of(f);
        gt5mod::JVal doc;
        std::string name = folder, env;
        const bool json = std::filesystem::is_regular_file(f / "mod.json", ec) && gt5mod::read_json(f / "mod.json", &doc);
        if (json) if (const gt5mod::JVal* n = doc.get("name")) if (n->kind == gt5mod::JVal::Str && !n->s.empty()) name = n->s;
        bool on = gt5mod::mod_on(name, doc, &env);
        if (!json) { const char* e = getenv(env.c_str()); on = !(e && *e && atoi(e) == 0); }       // only car.txt: it is there, so it is on
        if (!on) { fprintf(stderr, "[owncar] %s off (%s)\n", name.c_str(), env.c_str()); off++; continue; }
        Car c;
        c.spec = owncar::read_spec(text_of(f / "car.txt"), folder);
        for (const std::string& u : c.spec.unknown) fprintf(stderr, "[owncar] %s: car.txt: \"%s\" means nothing here\n", folder.c_str(), u.c_str());
        if (c.spec.donor.empty()) { fprintf(stderr, "[owncar] %s: car.txt names no donor (donor = the label of a car of the game): left out\n", folder.c_str()); continue; }
        if (!s_folder.emplace(c.spec.id, f).second) { fprintf(stderr, "[owncar] %s: another folder has the id %s already: left out\n", folder.c_str(), c.spec.id.c_str()); continue; }
        s_cars.push_back(std::move(c));
    }
    s_known = owncar::read_register(text_of(std::filesystem::path(kDir) / kKnown));
    if (s_cars.empty() && s_known.empty()) return;
    const char* why = nullptr;
    if (env_on("GT5_LAN")) why = "LAN play and online parties: the others don't have the car";
    else if (env_on("GT5_GHOSTS")) why = "ghost sharing is on: the others don't have the car";
    else if (!gt5_ppu_hook_in_build("modfile_alias", nullptr, nullptr)) why = "this build can't hand the game other files";
    else if (!owncar::Sql::get()) why = "this system has no SQLite";
    if (why) { if (!s_cars.empty()) fprintf(stderr, "[owncar] no cars of your own in this run: %s\n", why); s_cars.clear(); return; }
    s_on = true;
}

bool write_whole(const std::filesystem::path& p, const void* d, size_t n)     // there in one piece or not at all
{
    std::error_code ec;
    std::filesystem::path t = p;
    t += ".new";
    std::filesystem::create_directories(p.parent_path(), ec);
    ec.clear();
#ifdef _WIN32
    FILE* const f = _wfopen(t.c_str(), L"wb");
#else
    FILE* const f = fopen(t.c_str(), "wb");
#endif
    const bool ok = f && fwrite(d, 1, n, f) == n;
    if (f && fclose(f) == 0 && ok) std::filesystem::rename(t, p, ec);
    return ok && !ec;
}
void write_known()
{
    const auto p = std::filesystem::path(kDir) / kKnown;
    const std::string text = owncar::write_register(s_known);
    if (text_of(p) != text && !write_whole(p, text.data(), text.size())) fprintf(stderr, "[owncar] owncars\\known.txt could not be written\n");
}

// ---- pictures, finished files, a model ---------------------------------------------------------------------------------------------
typedef std::function<bool(const std::string&, std::vector<uint8_t>*)> Load;
struct Model { std::string id, code, donor, stamp, wheels; std::vector<std::string> example; };     // a body.glb to be made into the game's files
std::vector<Model> s_models;
const char kBase[] = "00180001";                                  // the game's car whose files the converter builds on (scripts/car_model.py)

bool picture_of(const std::string& folder, const std::filesystem::path& p, owncar::Picture* o)
{
    Bytes b;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(p, ec)) return false;
    const char* why = "can't be read";
    if (read_file(p, &b) && owncar::read_png(b, o, &why)) return true;
    fprintf(stderr, "[owncar] %s: %s %s: it is left out\n", folder.c_str(), gt5mod::name_of(p).c_str(), why);
    return false;
}

std::string stamp_of(const Bytes& b, const std::string& more)
{
    uint64_t h = 0xcbf29ce484222325ULL;
    for (uint8_t c : b) h = (h ^ c) * 0x100000001b3ULL;
    char t[64];
    snprintf(t, sizeof t, "%016llx %zu ", (unsigned long long)h, b.size());
    return t + more;
}

// What a car's model files are made from: its body.glb, or the example's script and sizes. false: it has none; empty: it can't be read.
bool body_of(const Car& c, Bytes* glb)
{
    std::error_code ec;
    const auto f = s_folder[c.spec.id] / "body.glb";
    const bool body = std::filesystem::is_regular_file(f, ec);
    glb->clear();
    if (!body && c.spec.example.empty()) return false;
    if (!read_file(body ? f : std::filesystem::path("scripts/car_example.py"), glb)) glb->clear();
    else if (!body) for (const std::string& t : c.spec.example) glb->insert(glb->end(), t.c_str(), t.c_str() + t.size() + 1);
    return true;
}
// The lengths its body has, when its files are made from that one (scripts/car_model.py wrote them).
void body_lengths(Car* c)
{
    const auto own = std::filesystem::path(kDir) / c->spec.id;
    const std::string made = text_of(own / "made.txt"), text = made.empty() ? "" : text_of(own / "body.txt");
    Bytes glb;
    if (text.empty() || !body_of(*c, &glb) || glb.empty() || made.compare(0, stamp_of(glb, "").size(), stamp_of(glb, "")) != 0) return;
    for (size_t b = 0, e; b < text.size(); b = e + 1) {
        e = std::min(text.find('\n', b), text.size());
        const size_t q = text.find('=', b);
        if (q < e) c->body.emplace_back(owncar::trim(text.substr(b, q - b)), owncar::trim(text.substr(q + 1, e - q - 1)));
    }
}

// Everything of a car's folder that isn't car.txt.
void pictures_and_files(const std::string& release, const Load& load, const owncar::Built& made, std::map<std::string, Bytes>* files, std::map<std::string, std::filesystem::path>* theirs)
{
    std::error_code ec;
    std::set<std::string> badges;
    for (const Car& c : s_cars) {
        if (c.quiet) continue;
        const auto f = s_folder[c.spec.id];
        const std::string folder = gt5mod::name_of(f);
        owncar::Picture p;
        const auto own = std::filesystem::path(kDir) / c.spec.id;
        const bool body = std::filesystem::is_regular_file(f / "body.glb", ec), drawn = !body && !c.spec.example.empty();
        if (picture_of(folder, f / "thumb.png", &p) || ((body || drawn) && picture_of(folder, own / "thumb.png", &p))) {     // the second one: drawn from body.glb
            const Bytes b = owncar::game_picture(owncar::fitted(p, 192, 108), true);
            (*files)["car/thumbnail_m/" + c.label] = b;
            for (int i = 0; i <= c.colours && i < 100; i++) { char n[8]; snprintf(n, sizeof n, "_%02d", i); (*files)["car/thumbnail_m/" + c.label + n] = b; }
        }
        for (const auto& m : made.makers) {
            if (m.code != c.tuner || badges.count(m.code) || !picture_of(folder, f / "badge.png", &p)) continue;
            badges.insert(m.code);
            const struct { const char* size; int w, h; } all[] = {{"s", 100, 56}, {"m", 192, 108}, {"l", 384, 216}};
            for (const auto& a : all) (*files)[std::string("piece/tunner_logo_") + a.size + "/" + m.code + ".img"] = owncar::game_picture(owncar::fitted(p, a.w, a.h), false);
        }
        // files\ : as the game reads them; one made for the donor is this car's
        const auto root = f / "files";
        size_t n = 0;
        for (std::filesystem::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code e;
            if (!it->is_regular_file(e)) continue;
            std::string rel = owncar::low(gt5mod::name_of(it->path()));
            for (auto up = it->path().parent_path(); up != root && up != up.parent_path(); up = up.parent_path()) rel = owncar::low(gt5mod::name_of(up)) + "/" + rel;
            const char* why = nullptr;
            unsigned char head[4] = {};
            Bytes none;
#ifdef _WIN32
            FILE* const fp = _wfopen(it->path().c_str(), L"rb");
#else
            FILE* const fp = fopen(it->path().c_str(), "rb");
#endif
            const bool some = fp && fread(head, 1, 4, fp) == 4;
            if (fp) fclose(fp);
            const std::string key = owncar::owns_path(rel, c);
            if (!some) why = "it is empty, or it can't be read";
            else if (head[0] == 0xC5 && head[1] == 0xEE && head[2] == 0xF7 && head[3] == 0xFF) why = "packed: it has to be the unpacked file";
            else if (key.compare(0, 7, "specdb/") == 0 || files->count(key) || theirs->count(key)) why = "car.txt or another file does this already";
            for (char ch : key) if ((unsigned char)ch < 0x21 || (unsigned char)ch > 0x7E) why = "not a path of the game's";
            if (why) { fprintf(stderr, "[owncar] %s: files/%s left out: %s\n", folder.c_str(), rel.c_str(), why); continue; }
            (*theirs)[key] = it->path();
            n++;
        }
        ec.clear();
        if (n) fprintf(stderr, "[owncar] %s: %zu file(s) of its own\n", folder.c_str(), n);
        // body.glb; the example's is drawn by a script
        Bytes glb;
        if (!body_of(c, &glb)) continue;
        const std::string race = "car/race/" + c.model, hq = "car/hq/" + c.model;
        if (theirs->count(race) || theirs->count(hq)) { fprintf(stderr, "[owncar] %s: it has finished model files, so body.glb isn't used\n", folder.c_str()); continue; }
        Bytes script;
        if (!read_file("scripts/car_model.py", &script)) { fprintf(stderr, "[owncar] %s: this install can't make a body.glb into a car\n", folder.c_str()); continue; }
        if (glb.empty()) { fprintf(stderr, "[owncar] %s: body.glb can't be read\n", folder.c_str()); continue; }
        std::string wheels;                                       // "2.500,1.420,-" in metres
        for (int i = 0; i < 3 && (c.axles[0] || c.axles[1] || c.axles[2]); i++) {
            char t[16] = "-";
            if (c.axles[i]) snprintf(t, sizeof t, "%u.%03u", c.axles[i] / 1000, c.axles[i] % 1000);
            wheels += (i ? "," : "") + std::string(t);
        }
        const std::string stamp = stamp_of(glb, c.model + " " + c.donor_model + " " + release + " " + stamp_of(script, "") + wheels);
        if (text_of(own / "made.txt") == stamp && std::filesystem::is_regular_file(own / race, ec) && std::filesystem::is_regular_file(own / hq, ec)) {
            (*theirs)[race] = own / race;
            (*theirs)[hq] = own / hq;
            continue;
        }
        const std::string before = text_of(own / "why.txt");      // the reason, and in the last line what it was made from
        const size_t last = before.rfind('\n');
        if (last != std::string::npos && before.substr(last + 1) == stamp) { fprintf(stderr, "[owncar] %s: body.glb: %s\n", folder.c_str(), before.substr(0, last).c_str()); continue; }
        if (env_on("GT5_LISTS")) continue;                        // the launcher only wants the lists: this start is over at once
        bool all = true;                                          // what the converter needs of the game's: the file it builds on, and the donor's wheels
        for (const std::string& p2 : {std::string("car/race/") + kBase, std::string("car/hq/") + kBase, "car/race/" + c.donor_model}) {
            Bytes b;
            all = all && load(p2, &b) && write_whole(own / "game" / p2, b.data(), b.size());
        }
        if (!all) { fprintf(stderr, "[owncar] %s: body.glb: the game's own files for it could not be read\n", folder.c_str()); continue; }
        s_models.push_back({c.spec.id, c.model, c.donor_model, stamp, wheels, drawn ? c.spec.example : std::vector<std::string>()});
    }
    for (const auto& m : made.makers) {
        if (badges.count(m.code)) continue;
        const owncar::Picture p = owncar::plain_badge(m.name);
        const struct { const char* size; int w, h; } all[] = {{"s", 100, 56}, {"m", 192, 108}, {"l", 384, 216}};
        for (const auto& a : all) (*files)[std::string("piece/tunner_logo_") + a.size + "/" + m.code + ".img"] = owncar::game_picture(owncar::fitted(p, a.w, a.h), false);
    }
}

// The install's own Python, without a window and after everything else on the PC; what it says goes to said. Its exit code; -1: it didn't start,
// kLate: it was ended after ten minutes, kBroke: it broke off. It ends with the game (Linux: after the ten minutes).
const int kLate = 124, kBroke = 125;
int python(const std::vector<std::filesystem::path>& args, const std::filesystem::path& said)
{
#ifdef _WIN32
    std::wstring line;
    for (const auto& a : args) {                                  // no folder's name has a quote in it, and none of these ends in a backslash
        line += (line.empty() ? L"\"" : L" \"") + a.wstring() + L"\"";
    }
    SECURITY_ATTRIBUTES sa = {sizeof sa, nullptr, TRUE};
    const HANDLE out = CreateFileW(said.c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS, 0, nullptr);
    if (out == INVALID_HANDLE_VALUE) return -1;
    STARTUPINFOEXW si = {};
    si.StartupInfo.cb = sizeof si;
    si.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    si.StartupInfo.hStdOutput = si.StartupInfo.hStdError = out;
    SIZE_T n = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &n);
    std::vector<uint8_t> room(n);
    si.lpAttributeList = (LPPROC_THREAD_ATTRIBUTE_LIST)room.data();
    HANDLE only = out;                                            // and no other handle of the game's
    PROCESS_INFORMATION pi = {};
    DWORD code = (DWORD)-1;
    if (InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &n)) {
        if (UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &only, sizeof only, nullptr, nullptr) &&
            CreateProcessW(nullptr, line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW | CREATE_SUSPENDED | IDLE_PRIORITY_CLASS | EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi)) {
            const HANDLE job = CreateJobObjectW(nullptr, nullptr);          // closed with the game, and everything in it ends
            JOBOBJECT_EXTENDED_LIMIT_INFORMATION li = {};
            li.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
            if (job && SetInformationJobObject(job, JobObjectExtendedLimitInformation, &li, sizeof li)) AssignProcessToJobObject(job, pi.hProcess);
            ResumeThread(pi.hThread);
            if (WaitForSingleObject(pi.hProcess, 600000) == WAIT_OBJECT_0) {
                GetExitCodeProcess(pi.hProcess, &code);
                if (code > 255) code = kBroke;
            } else {
                TerminateProcess(pi.hProcess, kLate);
                code = kLate;
            }
            if (job) CloseHandle(job);
            CloseHandle(pi.hProcess);
            CloseHandle(pi.hThread);
        }
        DeleteProcThreadAttributeList(si.lpAttributeList);
    }
    CloseHandle(out);
    return (int)code;
#elif defined(__ANDROID__)
    (void)args; (void)said;
    return -1;
#else
    std::vector<std::string> text{"timeout", "600", "nice", "-n", "19"};
    for (const auto& a : args) text.push_back(a.string());
    std::vector<char*> v;
    for (std::string& t : text) v.push_back(t.data());
    v.push_back(nullptr);
    posix_spawn_file_actions_t to;
    posix_spawn_file_actions_init(&to);
    posix_spawn_file_actions_addopen(&to, 1, said.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_adddup2(&to, 1, 2);
    pid_t pid = 0;
    int st = 0;
    const bool ok = posix_spawnp(&pid, "timeout", &to, nullptr, v.data(), environ) == 0 && waitpid(pid, &st, 0) == pid;
    posix_spawn_file_actions_destroy(&to);
    return !ok || (WIFEXITED(st) && WEXITSTATUS(st) >= 126 && WEXITSTATUS(st) <= 127) ? -1 : !WIFEXITED(st) || WEXITSTATUS(st) > 127 ? kBroke : WEXITSTATUS(st);
#endif
}

// One after the other, on a thread of its own, while the player plays.
void make_models(std::vector<Model> all)
{
    size_t good = 0, bad = 0;
    for (const Model& m : all) {
        const auto own = std::filesystem::path(kDir) / m.id, said = own / "said.txt";
        std::error_code ec;
#ifdef _WIN32
        const std::filesystem::path py = "../venv/Scripts/python.exe";
#else
        const std::filesystem::path venv = "../venv/bin/python3", py = std::filesystem::exists(venv, ec) ? venv : std::filesystem::path("python3");
#endif
        std::filesystem::remove(own / "made.txt", ec);
        const auto from = m.example.empty() ? s_folder.at(m.id) : own / "body", race = own / "game" / "car" / "race";
        if (!m.example.empty()) {
            std::filesystem::create_directories(from, ec);
            python({py, "-B", "-E", "-X", "utf8", "scripts/car_example.py", from / "body.glb", "--axles", m.example[0], "--wheel", m.example[1], "--width", m.example[2], "--height", m.example[3]}, said);
        }
        std::vector<std::filesystem::path> build{py, "-B", "-E", "-X", "utf8", "scripts/car_model.py", "build", from, "--code", m.code, "--donor", m.donor, "--files", own / "game", "--out", own};
        std::vector<std::filesystem::path> draw{py, "-B", "-E", "-X", "utf8", "scripts/car_picture.py", from / "body.glb", own / "thumb.png", race / m.donor, race / kBase};
        if (!m.wheels.empty()) { build.insert(build.end(), {"--wheels", m.wheels}); draw.push_back(m.wheels); }
        const int r = python(build, said);
        std::string words = text_of(said);
        while (!words.empty() && (unsigned char)words.back() <= ' ') words.pop_back();
        const size_t nl = words.rfind('\n');
        if (r > 0 && nl != std::string::npos) fprintf(stderr, "[owncar] %s: %s\n", m.id.c_str(), words.substr(nl > 300 ? nl - 300 : 0, nl > 300 ? 300 : nl).c_str());     // the kind of error, for a report
        if (nl != std::string::npos) words.erase(0, nl + 1);
        if (r < 0) words = "Python could not be started";
        if (r == kLate) words = "It took longer than ten minutes. A model with fewer triangles and pictures is made faster.";
        if (r == kBroke) words = "The model could not be converted.";
        if (r == 0 && python(draw, said) != 0)
            fprintf(stderr, "[owncar] %s: no picture from its body.glb: %s\n", m.id.c_str(), text_of(said).c_str());
        std::filesystem::remove(said, ec);
        std::filesystem::remove_all(own / "game", ec);            // the game's own files stay in the game
        fprintf(stderr, "[owncar] %s: body.glb: %s\n", m.id.c_str(), words.c_str());
        if (r == 0) { std::filesystem::remove(own / "why.txt", ec); if (write_whole(own / "made.txt", m.stamp.data(), m.stamp.size())) good++; }
        else { bad++; const std::string why = words + "\n" + m.stamp; if (r > 0) write_whole(own / "why.txt", why.data(), why.size()); }
    }
    if (good) gt5_menu_notice(2, "Your car's model is ready. The car has it from the next start", "你的汽车模型已完成。下次启动游戏时生效", 6000);
    else if (bad) gt5_menu_notice(2, "A car's body.glb can't be used. The reason is in GT5\\owncars", "汽车的 body.glb 无法使用。原因在 GT5\\owncars 中", 6000);
}

// The save (ps3_savedata_look): the disk never has an own car's number.
int save_look(const char* dir_name, const char* folder, int saving, ps3_savedata_file* out, int room)
{
    if (!s_made.load(std::memory_order_acquire) || room < 2) return 0;
    const std::filesystem::path at(folder);
    Bytes f, more;
    std::error_code ec;
    if (!std::filesystem::is_regular_file(at / "GT5.0", ec) || !read_file(at / "GT5.0", &f) || f.size() < 64) return 0;
    const uint64_t whole = 32ull + owncar::be32(&f[8]) + owncar::be32(&f[12]);
    const bool two = f.size() == kPart && whole > f.size();
    if (two) { if (!read_file(at / "GT5.1", &more)) return 0; f.insert(f.end(), more.begin(), more.end()); }
    static std::atomic<unsigned> no;
    std::filesystem::create_directories(kDir, ec);
    owncar::Saver s(s_cars, (std::filesystem::path(kDir) / ("save" + std::to_string(no++ % 100) + ".tmp")).string());
    bool changed = false;
    bool ok = false;
    for (int k = 0; k < 6; k++) {                                 // a virus scanner holds a new file for a moment
        if (k) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        ok = saving ? s.to_disk(f, &changed) : s.to_game(f, &changed);
        if (ok || !s.again) break;
    }
    if (!ok) fprintf(stderr, "[owncar] %s: %s: it is %s as it was\n", dir_name, s.why.c_str(), saving ? "saved" : "loaded");
    if (!ok || !changed) return 0;
    if ((two && f.size() <= kPart) || f.size() > 2 * kPart) { fprintf(stderr, "[owncar] %s: its size doesn't fit: it is %s as it was\n", dir_name, saving ? "saved" : "loaded"); return 0; }
    const size_t parts = f.size() > kPart ? 2 : 1;
    for (size_t i = 0; i < parts; i++) {
        const size_t from = i * kPart, n = i + 1 < parts ? kPart : f.size() - from;
        out[i].data = (unsigned char*)malloc(n);
        if (!out[i].data) { for (size_t k = 0; k < i; k++) free(out[k].data); return 0; }
        memcpy(out[i].data, &f[from], n);
        out[i].n = n;
        strcpy(out[i].name, i ? "GT5.1" : "GT5.0");
    }
    fprintf(stderr, saving ? "[owncar] %s: %d own car(s) saved as the donors they come from, %d other place(s)%s\n"
                           : "[owncar] %s: %d own car(s) of the garage and %d other place(s) are there again%s\n",
            dir_name, s.did.cars, s.did.places, s.did.waiting ? "; more wait for their mod" : "");
    return (int)parts;
}

}  // namespace

// Cars of the player's own, or some known from before: the game's files may have to change.
// 1: a car of the player's own, by its number. Laps in it are no times for others.
extern "C" int gt5_owncar_is(uint64_t car) { return car >= owncar::kFirst && car < owncar::kPast && !owncar::taken_by_mods((uint32_t)car); }

bool gt5_owncar_on()
{
    std::call_once(s_once, look_for_cars);
    return s_on;
}

// Once, before the game has any of these files. dir: "specdb/<folder>/", as the game writes it. load: a file as the game has it now.
// The changed files, by their path in small letters; none: the game stays as it is.
// theirs: more of them, that lie on the disk already.
std::map<std::string, std::vector<uint8_t>> gt5_owncar_make(const std::string& dir, const std::function<bool(const std::string&, std::vector<uint8_t>*)>& load, std::map<std::string, std::filesystem::path>* theirs)
{
    owncar::Rows cars;
    Bytes b;
    if (!load(dir + "GENERIC_CAR.dbt", &b) || !cars.read(b)) { fprintf(stderr, "[owncar] no cars of your own: the game's list of cars can't be read\n"); return {}; }
    const size_t of_theirs = s_known.size();
    owncar::add_quiet(s_cars, s_known);
    owncar::give_numbers(s_cars, s_known, [&](uint32_t n) { return cars.get(n) != nullptr; });
    for (Car& c : s_cars) if (!c.quiet) body_lengths(&c);
    owncar::Built made = owncar::build(s_cars, dir, load);
    if (made.files.empty()) {
        if (!made.why.empty()) fprintf(stderr, "[owncar] no cars of your own: %s\n", made.why.c_str());
        s_cars.clear();
        return {};
    }
    size_t on = 0;
    for (const Car& c : s_cars) {
        if (c.quiet) continue;
        on++;
        fprintf(stderr, "[owncar] %s: \"%s\", number %u, from %s (%u)%s\n", c.spec.id.c_str(), c.spec.name.c_str(), c.code, c.spec.donor.c_str(), c.donor_code, c.spec.dealer ? "" : ", not for sale");
        for (const std::string& w : c.said) fprintf(stderr, "[owncar] %s: %s\n", c.spec.id.c_str(), w.c_str());
        if (!c.spec.text.empty()) s_texts["CarDescription"][c.label] = c.spec.text;
    }
    for (const auto& m : made.makers) s_texts["TunerName"][m.code] = s_texts["TunerNameI18n"][m.code] = m.name;
    if (on || of_theirs != s_known.size()) write_known();
    pictures_and_files(dir, load, made, &made.files, theirs);
    return std::move(made.files);
}

// The changed files are where the game finds them.
void gt5_owncar_ready()
{
    size_t on = 0;
    for (const Car& c : s_cars) { on += !c.quiet; if (c.sound != c.donor_sound) gt5_modfiles_sound(c.sound); }       // which of that engine's sounds are there
    s_made.store(true, std::memory_order_release);
    ps3_savedata_look(save_look);
    if (!s_models.empty()) std::thread(make_models, std::move(s_models)).detach();
    fprintf(stderr, "[owncar] %zu car(s) of your own in the game, %zu known from before\n", on, s_cars.size() - on);
}

// A path the game asks for, as it writes it: the donor's in its place, "" when it is no own car's.
std::string gt5_owncar_path(const std::string& path) { return owncar::donors_path(path, s_cars); }

// A page's texts (.rt2) with the own cars' in them; empty: as they are.
std::vector<uint8_t> gt5_owncar_texts(const unsigned char* d, uint64_t size) { return s_texts.empty() ? Bytes() : owncar::more_texts(d, (size_t)size, s_texts); }
