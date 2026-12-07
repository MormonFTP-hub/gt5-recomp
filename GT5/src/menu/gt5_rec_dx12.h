// gt5_rec_dx12.h - [rec] the video recorder: the finished picture (Direct3D 12) while a recording runs, one
// folder per recording, handed on by a thread of its own. The picture is the one the window gets, at the window
// picture's own size, with the colour look and without the port's menu and notices, as the screenshot key's is
// (gt5_shot_dx12.cpp). Used by gt5_menu_dx12.cpp only; nothing here knows the menu.
//
// Where the pictures go: into the install's own FFmpeg, which writes <folder>\<folder name>.mp4 as the recording
// runs (the "video" way); or, with no FFmpeg found or GT5_REC_CODEC=png, <folder>\frame_NNNNNN.png for
// GT5\scripts\encode_replays.ps1 (the "pictures" way, v0.1.202's only one). Either way every tick of the frame
// rate has a picture, so the video runs in real time.
#pragma once
#include <d3d12.h>

namespace gt5rec {

struct Stats {
    unsigned frames;      // pictures handed on (to the video, or as files), repeats included
    unsigned dropped;     // ticks of the frame rate that got the previous picture again (the game drew slower,
                          // or the writing fell behind)
    unsigned failed;      // pictures it could not write
    double seconds;       // from the start to the stop
    unsigned width, height;
    bool video;           // the recording goes to a video file (false: PNG pictures)
};

// A recording runs: the key asks, and the renderer's next picture takes it up (gt5_menu_dx12.cpp). All of these
// are the window's thread, except stats() and folder().
bool start(const wchar_t* root, unsigned fps);   // <root>\<date>_<time> is made; false: it could not be
void stop();                                    // no more pictures are taken; the thread finishes the rest
void shutdown();                                // stop(), then the thread is waited for (the game ends)

bool running();                                 // a recording is under way
// Records the copy of back_buffer (in `state`, and left in it) into a read-back buffer of its own, on l, when
// the next tick of the frame rate is due. False: nothing was recorded (not time yet, every buffer still in the
// thread's hands, a format this does not know, no memory, the disk nearly full).
bool record(ID3D12Device* dev, ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, D3D12_RESOURCE_STATES state);
// After the list with record() was executed and `fence` was told to reach `value` behind it: the picture is
// queued for its thread, which waits for the GPU, reads the buffer and hands the picture on.
void submitted(ID3D12Fence* fence, UINT64 value);
// The record() could not be sent after all: its buffer is given back to the pool.
void cancel();

Stats stats();                                  // what has been handed on so far; 0s before any
const wchar_t* folder();                        // the recording's folder ("" when none was made)

}  // namespace gt5rec
