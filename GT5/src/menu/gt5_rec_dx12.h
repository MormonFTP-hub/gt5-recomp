// gt5_rec_dx12.h - [rec] the video recorder: the finished picture (Direct3D 12) as a sequence of PNG
// frames while a recording runs, one folder per recording, written by a thread of its own. The picture
// is the one the window gets, at the window picture's own size, with the colour look and without the port's
// menu and notices, as the screenshot key's is (gt5_shot_dx12.cpp). Used by gt5_menu_dx12.cpp only;
// nothing here knows the menu. The frames are made into a video file afterwards with
// GT5\scripts\encode_replays.ps1 (the install's own FFmpeg).
#pragma once
#include <d3d12.h>

namespace gt5rec {

struct Stats {
    unsigned frames;      // pictures written to the folder
    unsigned dropped;     // pictures the recorder could not keep (the writing fell behind)
    unsigned failed;      // pictures it could not write (the folder stopped taking them)
    double seconds;       // from the start to the stop
    unsigned width, height;
};

// A recording runs: the key or the menu's row asks, and the renderer's next picture takes it up
// (gt5_menu_dx12.cpp). All of these are the window's thread, except stats() and folder().
bool start(const wchar_t* root, unsigned fps);   // <root>\<date>_<time> is made; false: it could not be
void stop();                                    // no more pictures are taken; the last ones are waited for
void shutdown();                                // stop(), then everything is given back (the game ends)

bool running();                                 // a recording is under way
// Records the copy of back_buffer (in `state`, and left in it) into a read-back buffer of its own, on l,
// when the frame rate says it is time for the next picture. False: nothing was recorded (not time yet,
// a picture is still being written, a format this does not know, no memory); the ones kept from behind
// are counted as dropped.
bool record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, D3D12_RESOURCE_STATES state);
// After the list with record() was executed and `fence` was told to reach `value` behind it: the picture
// is queued for its thread, which waits for the GPU, reads the buffer and writes <folder>\frame_NNNNNN.png.
void submitted(ID3D12Fence* fence, UINT64 value);
// The record() could not be sent after all: its buffer is given back to the pool.
void cancel();

Stats stats();                                  // what a stop() (or shutdown()) wrote; 0s before any
const wchar_t* folder();                        // the recording's folder ("" when none was made)

}  // namespace gt5rec