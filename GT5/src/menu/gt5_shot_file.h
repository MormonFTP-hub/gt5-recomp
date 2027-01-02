// gt5_shot_file.h - [shot] a screenshot's file: its name, the PNG, the framed copy and the word in the corner. Used by both
// renderers' screenshots (gt5_shot_dx12.cpp, gt5_shot_vk.cpp), on their own threads; the names are Photo Mode's too.
#pragma once
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <string>

namespace gt5shot {

std::string utf8(const std::filesystem::path& p);
std::tm now();                       // this PC's date and time

// <folder>/GT5_<date>_<time><suffix>.png for `when`, then ..._2.png and so on: one that isn't there yet. The folder is made if needed.
bool free_name(const std::filesystem::path& folder, const std::tm& when, const char* suffix, std::filesystem::path* out);

// The picture is there (rows of blue, green, red bytes) or could not be had (bgr NULL): writes <folder>/GT5_<date>_<time>.png
// (nothing is overwritten), a framed copy beside it when one is asked for, says so in the log, and calls done with the file's
// name (UTF-8), or with NULL when it could not be written.
void finish(const uint8_t* bgr, unsigned w, unsigned h, const std::filesystem::path& folder, void (*done)(const char* name));

}  // namespace gt5shot
