// gt5_photo.h - [photo] Photo Mode in the free camera (gt5_photo.cpp) and [campath] the free camera's camera path
// (gt5_camera_path.cpp): what the menu's files call. Menu side only (the camera path on Windows alone: gt5_menu_sdl.cpp
// answers for it on Linux); the free camera itself is GT5/src/gt5_freecam.cpp.
#pragma once
#include <stdint.h>
#include <filesystem>
#include "gt5_photo_gpu.h"

namespace gt5m {

// ---- Photo Mode (gt5_photo.cpp) ----------------------------------------------------------------------------
// A key while the free camera is on and the menu is closed (gt5_menu.cpp's window code): true = Photo Mode took it.
bool photo_key(unsigned vk, bool repeat);
// The screenshot key (F8): true = the photo panel is open and takes the photo instead.
bool photo_take_key();
// The controller, as the menu's feed has it (only while the free camera may have it: menu closed).
void photo_pad(bool usable, unsigned buttons);
// The panel is up: the frame is built for it (gt5_menu.cpp build_frame), and drawn by ui_build_photo().
bool photo_panel_shown();
void ui_build_photo();
// The renderer's side (gt5_menu_dx12.cpp, gt5_menu_vk.cpp, once per picture sent to the window): Photo Mode wants this frame;
// what to do with this picture (w x h: the back buffer); a save that couldn't be recorded after all.
bool photo_wanted();
void photo_plan(unsigned w, unsigned h, gt5photogpu::Frame* out);
void photo_save_failed();
void photo_lost();              // or the picture couldn't be added to the photo, or the photo shown: what it was made of is gone, or no room now
void photo_ready(bool can);     // before photo_plan: may a photo be read back with this picture? Not while the one before is
void photo_written(const float* rgba, unsigned w, unsigned h, size_t pitch);   // gt5photogpu::Done: the photo, or one part of a larger one
enum PhotoCan { PHOTO_CAN, PHOTO_NO_FRAMEGEN, PHOTO_NO_DRIVER };
void photo_renderer(PhotoCan can);   // the renderer takes photos, or why not: Direct3D 12 with frame generation; the driver lacks something
// [shot] An F8 screenshot was written (on a thread of its own): with a crop, a border or a caption chosen,
// a framed copy beside it (rows of blue, green, red bytes).
void photo_shot_framed(const std::filesystem::path& file, const uint8_t* bgr, unsigned w, unsigned h);

// ---- the camera path (gt5_camera_path.cpp) -------------------------------------------------------------------
bool campath_key(unsigned vk, bool repeat, bool shift);   // as photo_key
void campath_frame();                                     // once a frame (gt5_menu.cpp build_frame)

// ---- from the menu's files, for these two ---------------------------------------------------------------------
const char* menu_text(const char* en, const char* zh);   // gt5_menu_ui.cpp: T(), the menu's language
void rec_switch(bool on);                                // gt5_menu.cpp: the video recorder (F10) on or off
bool rec_is_on();
const char* rec_key();          // of the recorder, "" without one

}  // namespace gt5m
