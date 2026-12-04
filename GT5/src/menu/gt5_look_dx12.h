// gt5_look_dx12.h - [look] the colour look: one pass over the finished picture (Direct3D 12), before the
// in-game menu is laid over it. Off unless the player asks for a look (GT5_LOOK and the four GT5_LOOK_*
// numbers, gt5_menu.cpp). Used by gt5_menu_dx12.cpp only; nothing here knows the menu.
#pragma once
#include <d3d12.h>

namespace gt5look {

// What the pixel shader gets: eight floats, in this order.
struct Params {
    float bright;      // added at the end, 0 = nothing
    float contrast;    // around mid grey, 1 = nothing
    float sat;         // 0 = black and white, 1 = nothing
    float gamma;       // exponent on the result, 1 = nothing
    float gain[3];     // red, green, blue: 1 = nothing (warmth is red up, blue down)
    float pad;
};

bool init(ID3D12Device* dev);    // false: no look in this run
void shutdown();                 // the caller has let the GPU finish

// The picture in back_buffer (in the PRESENT state) is replaced by the same picture with the look, drawn
// through rtv (a view of it in view_format). True: done, back_buffer is left in the RENDER_TARGET state and
// the list's descriptor heap, root signature, pipeline, viewport and target are the look's. False: nothing
// was recorded and back_buffer is still in the PRESENT state.
bool record(ID3D12GraphicsCommandList* l, ID3D12Resource* back_buffer, D3D12_CPU_DESCRIPTOR_HANDLE rtv,
            DXGI_FORMAT view_format, const Params& p);

// The player's settings as the shader's numbers: GT5_LOOK ("", vivid, warm, cool, soft, mono), then on top
// of it Colour (percent, 100 = as it is, 0..200), Contrast (percent, 50..150), Brightness and Warmth
// (-20..20, 0 = as it is). True: the picture changes, so the pass is worth running.
bool from_settings(const char* look, double colour_pct, double contrast_pct, double bright, double warmth, Params* out);

// The same arithmetic as the pixel shader, on one colour (0..1 each): the test's reference.
void model(const Params& p, const float in[3], float out[3]);

}  // namespace gt5look
